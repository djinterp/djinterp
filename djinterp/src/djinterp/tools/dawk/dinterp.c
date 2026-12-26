/*******************************************************************************
* djinterp [tools]                                                     dinterp.c
*
*   Definitions for the non-inline declarations in dinterp.h.
*     Two flags carry the lazy field discipline. `fields_valid` says the record
* has been divided; `record_valid` says $0 agrees with the fields. Reading a
* field or NF forces the first, writing a field clears the second, and writing
* $0 clears the first. Everything awk specifies about fields follows from
* keeping those two honest. What a program assigns to a field, or to $0, keeps
* its type there: `record_tag` holds $0's, and a field's own cell its own.
*     Evaluation writes into a caller-supplied cell rather than returning one,
* so ownership never leaves the caller. Temporaries come from a free list to
* keep the allocator out of the inner loop.
*     Input and output have each a second road, for a host: a text read where
* a file would be, and a sink where standard output would be, and another
* where standard error would be. Each meets the first at one place,
* d_internal_read_byte and d_internal_put, so that a text splits and a sink
* receives exactly as a file and the standard outputs would.
*     A host may also stop a run: every D_AWK_POLL_EVERY statements it is
* asked whether to go on, so that a front end's Stop button or a time limit is
* felt inside a loop that never ends.
*     RS of more than one character is an extended regular expression. A
* match may go on past what has been read, so an input keeps the bytes a read
* took past its record (dj_internal_ahead), and every byte reader takes them
* first, whatever RS is by then.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dinterp.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dinterp.h"  // corresponding header
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dhost.h"  // dj_awk_host_function
#include "../../../../inc/djinterp/tools/dawk/dsource.h"  // dj_awk_source
// std
#include <limits.h>   // INT_MAX
#include <math.h>     // sin, cos, atan2, exp, log, sqrt, floor, fmod, trunc
#include <stdarg.h>   // va_list, va_start, va_copy, va_end
#include <stdio.h>    // FILE, fopen, fgetc, printf, snprintf, vsnprintf
#include <stdlib.h>   // malloc, free, rand, srand
#include <string.h>   // memcpy, memcmp, memset, strchr, strcmp, strlen
#include <time.h>     // time
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dlex.h"    // d_awk_unescape
#include "../../../../inc/djinterp/c/util/dregex.h"      // d_regex_search
#include "../../../../inc/djinterp/tools/dawk/dvalue.h"  // dj_awk_value
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t,
                                                       // UINTPTR_MAX, SIZE_MAX


//==============================================================================
// 1.  INTERNAL TYPES AND CONSTANTS
//==============================================================================

// 1.1    Control flow
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_flow
//   enum: the pending non-local transfer, if any.  Every statement checks it
//   after each child, which is cheaper than unwinding with setjmp and keeps
//   the interpreter reentrant.
enum dj_internal_flow
{
    D_INTERNAL_FLOW_NONE = 0,
    D_INTERNAL_FLOW_BREAK,
    D_INTERNAL_FLOW_CONTINUE,
    D_INTERNAL_FLOW_NEXT,
    D_INTERNAL_FLOW_RETURN,
    D_INTERNAL_FLOW_EXIT,
    D_INTERNAL_FLOW_ERROR
};

// 1.2    Frames
//------------------------------------------------------------------------------
// 1.2.1
// dj_internal_frame
//   struct: one call's parameters and locals.  A parameter bound to an array
//   holds a borrowed pointer, since arrays pass by reference; a scalar holds
//   a cell the frame owns.
struct dj_internal_frame
{
    char* const*          names;
    size_t                count;
    struct dj_awk_value** cells;
    struct dj_awk_array** arrays;
    bool*                 owns_array;
};

// 1.3    Streams
//------------------------------------------------------------------------------
// 1.3.1
// dj_internal_stream_kind
//   enum: what a named stream is.  The direction is part of the identity: a
//   program may hold "f" open for reading and for writing at once, and close()
//   shuts both.
enum dj_internal_stream_kind
{
    D_INTERNAL_STREAM_IN_FILE = 0,
    D_INTERNAL_STREAM_IN_PIPE,
    D_INTERNAL_STREAM_OUT_FILE,
    D_INTERNAL_STREAM_OUT_APPEND,
    D_INTERNAL_STREAM_OUT_PIPE
};

// 1.3.2
// dj_internal_ahead
//   struct: bytes an input gave past the end of a record, which its next
//   read takes first.  A regular-expression RS reads on until a match ends
//   short of what it has, since a match at the end may go on: what follows
//   the match waits here.  `bytes[0 .. context)` is a byte already read, kept
//   so that `^` matches only where the input began; `at` is the first byte
//   unread, `length` the end; `begun` says the input gave a byte before.
struct dj_internal_ahead
{
    char*  bytes;
    size_t context;
    size_t at;
    size_t length;
    size_t capacity;
    bool   begun;
};

// 1.3.3
// dj_internal_stream
//   struct: one stream the program opened by name.  `eof` is remembered so a
//   getline past the end keeps reporting zero rather than reopening; `ahead`
//   holds what a read took past its record.
struct dj_internal_stream
{
    char*                        name;
    FILE*                        handle;
    enum dj_internal_stream_kind kind;
    bool                         eof;
    struct dj_internal_ahead     ahead;
};

// 1.3.4
// dj_internal_text
//   struct: a text a host handed in as input.  `argv` is the ARGV entry it
//   was given, which must still hold `name` when the walk reaches it.
struct dj_internal_text
{
    char*       name;
    const char* bytes;
    size_t      length;
    size_t      argv;
};

// 1.4    Interpreter
//------------------------------------------------------------------------------
// 1.4.1
// dj_internal_host
//   struct: one host function an extension added.  The descriptor is the
//   extension's and outlives the interpreter; only the table is ours.
struct dj_internal_host
{
    const struct dj_awk_host_function* function;
    void*                             user;
};

// 1.4.2
// dj_awk_interp
//   struct: program, globals, record state and the temporary free list.
struct dj_awk_interp
{
    struct dj_awk_program* program;
    struct dj_awk_array*   globals;
    struct dj_awk_array**  owned;
    size_t                 owned_count;
    size_t                 owned_capacity;

    // record state; `record_tag` is what $0 is read as: STRNUM for input,
    // whose look decides, and the tag of what was assigned otherwise, with
    // the number for NUMBER
    char*                 record;
    size_t                record_length;
    size_t                record_capacity;
    enum dj_awk_value_tag record_tag;
    double                record_number;
    bool                  fields_valid;
    bool                  record_valid;
    char*                 split_fs;
    size_t                split_fs_capacity;
    char*                 rebuild_ofs;
    size_t                rebuild_ofs_capacity;
    struct dj_awk_value** fields;
    size_t                field_count;
    size_t                field_capacity;

    // input
    char**                inputs;
    size_t                input_count;
    size_t                argv_at;
    FILE*                 stream;
    bool                  stream_owned;
    bool                  used_stdin;
    bool                  opened_any;
    char*                 read_buffer;
    size_t                read_capacity;

    // what the main input gave past its last record; and RS compiled, when
    // it is a regular expression, with the text it was compiled from
    struct dj_internal_ahead ahead;
    struct dj_regex*         rs_regex;
    char*                    rs_pattern;

    // host record source; NULL keeps POSIX RS splitting
    struct dj_awk_source*  source;

    // texts handed in as operands, and the one the main input is reading:
    // `text` is NULL while a stream, or nothing, is current
    struct dj_internal_text*       texts;
    size_t                         text_count;
    size_t                         text_capacity;
    const struct dj_internal_text* text;
    size_t                         text_at;

    // where unredirected output goes; a NULL write is standard output
    struct dj_awk_sink    output;

    // where "/dev/stderr" goes; a NULL write is standard error
    struct dj_awk_sink    error_output;

    // asked every D_AWK_POLL_EVERY statements whether the run goes on;
    // NULL asks nothing
    dj_awk_fn_poll        poll;
    void*                 poll_user;
    size_t                poll_count;

    // host functions, each with the user pointer its extension gave
    struct dj_internal_host* hosts;
    size_t                   host_count;
    size_t                   host_capacity;

    // call limits: a count, and the stack actually consumed
    size_t                call_depth_limit;
    size_t                stack_budget;
    uintptr_t             stack_base;

    // streams the program opened by name
    struct dj_internal_stream* streams;
    size_t                     stream_count;
    size_t                     stream_capacity;

    // frames
    struct dj_internal_frame* frames;
    size_t                    frame_count;
    size_t                    frame_capacity;

    // temporaries
    struct dj_awk_value** pool;
    size_t                pool_count;
    size_t                pool_capacity;

    enum dj_internal_flow flow;
    struct dj_awk_value*  retval;
    int                   exit_status;
    bool                  exiting;
    double                seed;            // srand's last, a whole number
    unsigned              prev_seed;
    char                  error[256];
};

// 1.5    Places
//------------------------------------------------------------------------------
// 1.5.1
// dj_internal_place
//   struct: an lvalue resolved once.  A compound assignment, an increment, and
//   sub and gsub read their target and then write it; reading and writing
//   through one resolution evaluates a subscript or a field number once, as
//   `x[++n] += 1` needs.  `cell` is the variable or the element; it is NULL
//   for NF and for a field, which `field` then numbers, 0 being the record.
struct dj_internal_place
{
    struct dj_awk_value* cell;
    bool                 is_nf;
    size_t               field;
};

// 1.6    Constants
//------------------------------------------------------------------------------
// 1.6.1
// D_INTERNAL_RS_REGEX
//   constant: 1 where an RS of more than one character is a regular
//   expression, as gawk, mawk and the one true awk take it; 0 under
//   D_AWK_STRICT_POSIX, which keeps POSIX's first character. Tested at run
//   time, so that d_internal_read_one is the same, and compiles, in both
//   builds.
#ifndef D_AWK_STRICT_POSIX
    #define D_INTERNAL_RS_REGEX 1
#else
    #define D_INTERNAL_RS_REGEX 0
#endif  // D_AWK_STRICT_POSIX

// 1.6.2
// D_INTERNAL_SUBSTR_WHOLE
//   constant: 1 where substr takes the whole part of its start and of its
//   length, and a start below 1 as 1, as gawk, the one true awk and
//   busybox's awk do, and mawk from 0 up; 0 under D_AWK_STRICT_POSIX, whose
//   wording counts the characters from the start as given. Tested at run
//   time, as above.
#ifndef D_AWK_STRICT_POSIX
    #define D_INTERNAL_SUBSTR_WHOLE 1
#else
    #define D_INTERNAL_SUBSTR_WHOLE 0
#endif  // D_AWK_STRICT_POSIX

// forward declarations
/**
 * @brief Evaluates an expression.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the expression.
 * @param[out]    _out   receives its value, for the caller to release.
 * @return true when evaluated; false on a runtime error, the interpreter's flow
 *         set to D_INTERNAL_FLOW_ERROR.
 */
static
bool
d_internal_eval(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
);

/**
 * @brief Executes a statement.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the statement.
 * @return true when it ran, or ended its loop, function or rule as it was meant
 *         to; false on a runtime error, the interpreter's flow set to
 *         D_INTERNAL_FLOW_ERROR.
 */
static
bool
d_internal_exec(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node
);

/**
 * @brief Reads one record from a stream, honouring RS: a character, paragraphs
 *        when it is empty, and a regular expression when it is longer, as gawk,
 *        mawk and the one true awk take it; D_AWK_STRICT_POSIX keeps POSIX's
 *        first character.
 *
 * @param[in,out] _in          the interpreter, which owns the shared read
 *                             buffer.
 * @param[in,out] _stream      the stream to read, or NULL for the text the main
 *                             input is reading.
 * @param[in,out] _ahead       the stream's bytes read ahead; NULL for a text.
 * @param[out]    _out_length  receives the record length.
 * @return true if a record was read; false at end of stream.
 */
static
bool
d_internal_read_one(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    size_t*                   _out_length
);

/**
 * @brief Reads one record by an RS of one character, or by paragraphs when it
 *        is empty.
 *
 * @param[in,out] _in          the interpreter, which owns the shared read
 *                             buffer.
 * @param[in,out] _stream      the stream to read, or NULL for the text the main
 *                             input is reading.
 * @param[in,out] _ahead       the stream's bytes read ahead; NULL for a text.
 * @param[in]     _rs          RS's text: its first character, or none for
 *                             paragraphs.
 * @param[out]    _out_length  receives the record length.
 * @return true if a record was read; false at end of stream.
 */
static
bool
d_internal_read_chars(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    const char*               _rs,
    size_t*                   _out_length
);

/**
 * @brief Empties an input's bytes read ahead, for an input that ends or
 *        changes.
 *
 * @param[in,out] _ahead  the bytes read ahead.
 */
static
void
d_internal_ahead_reset(
    struct dj_internal_ahead* _ahead
);

/**
 * @brief The bytes read ahead of the input stream open on a handle, for
 *        getline.
 *
 * @param[in] _in      the interpreter.
 * @param[in] _handle  the handle d_internal_stream_open gave.
 * @return Its bytes read ahead, or NULL for a handle no input stream has.
 */
static
struct dj_internal_ahead*
d_internal_stream_ahead(
    struct dj_awk_interp* _in,
    FILE*                 _handle
);

/**
 * @brief Reads the next record from the main input, advancing between operands.
 *
 * @note A plain getline shares this with the main loop, so the two never read
 *       the same record twice.
 *
 * @param[in,out] _in          the interpreter.
 * @param[out]    _out_length  receives the record length.
 * @return true if a record was read; false when every input is exhausted.
 */
static
bool
d_internal_next_main_record(
    struct dj_awk_interp* _in,
    size_t*               _out_length
);

/**
 * @brief Evaluates any of the six getline forms.
 *
 * @note Which counters move depends on the form, and the pattern is not
 *       arbitrary: a form that reads the MAIN input advances NR and FNR, a form
 *       that reads a command advances NR only, and a form that reads a named
 *       file advances neither.  Setting $0 always recomputes NF, since the
 *       fields are lazy.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the getline node.
 * @param[out]    _out   receives 1, 0 at end of input, or -1 on error.
 * @return true if the form was evaluated; false on a fatal error.
 */
static
bool
d_internal_getline(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
);

/**
 * @brief Finds a named stream, opening it on first use.
 *
 * @note A `>` redirection truncates only when the stream is first opened; every
 *       later write to the same name appends, which is what makes `{ print >
 *       "out" }` accumulate rather than keep one line.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _name  the file or command name.
 * @param[in]     _kind  the direction and flavour wanted.
 * @return The handle, or NULL on failure.
 */
static
FILE*
d_internal_stream_open(
    struct dj_awk_interp*        _in,
    const char*                  _name,
    enum dj_internal_stream_kind _kind
);

/**
 * @brief Closes every stream open under a name.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _name  the name to close.
 * @return The status of the last close, or -1 when nothing was open.
 */
static
int
d_internal_stream_close(
    struct dj_awk_interp* _in,
    const char*           _name
);

/**
 * @brief Flushes the output open under a name, or, for no name, standard
 *        output, standard error and every output open, as POSIX's fflush has
 *        it.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _name  the name to flush, or NULL for all.
 * @return 0 when what was named was flushed, or -1 when a flush failed or
 *         nothing is open for output under the name.
 */
static
int
d_internal_stream_flush(
    struct dj_awk_interp* _in,
    const char*           _name
);

/**
 * @brief Records a runtime diagnostic and raises the error flow.
 *
 * @param[in,out] _in       the interpreter.
 * @param[in]     _message  the text of the diagnostic.
 * @return Always false, so callers can `return d_internal_fail(...)`.
 */
static
bool
d_internal_fail(
    struct dj_awk_interp* _in,
    const char*           _message
)
{
    // keep the first diagnostic rather than the last
    if (_in->error[0] == '\0')
    {
        snprintf(_in->error,
                 sizeof(_in->error),
                 "dawk: %s",
                 _message);
    }

    _in->flow = D_INTERNAL_FLOW_ERROR;

    return false;
}

/**
 * @brief Records a runtime diagnostic that names what it is about - the file
 *        that would not open, the function that does not exist - since a
 *        message that names neither leaves the reader to guess which of several
 *        it was.
 *
 * @param[in,out] _in       the interpreter.
 * @param[in]     _message  the message.
 * @param[in]     _subject  what it is about: the file, the function.
 * @return false, always, for the caller to return.
 */
static
bool
d_internal_fail_about(
    struct dj_awk_interp* _in,
    const char*           _message,
    const char*           _subject
)
{
    // room for what follows the "dawk: " d_internal_fail puts first; a
    // subject too long for it is cut short, as every diagnostic here is
    char message[sizeof(_in->error) - sizeof("dawk: ") + 1u] = {0};

    (void)snprintf(message,
                   sizeof(message),
                   "%s: %s",
                   _message,
                   _subject);

    return d_internal_fail(_in,
                           message);
}


//==============================================================================
// 2.  TEMPORARIES AND VARIABLES
//==============================================================================

/**
 * @brief Takes a scratch cell from the free list, or makes one.
 *
 * @param[in,out] _in  the interpreter.
 * @return The cell, or NULL on failure.
 */
static
struct dj_awk_value*
d_internal_acquire(
    struct dj_awk_interp* _in
)
{
    // a cell already on the list is reused rather than reallocated
    if (_in->pool_count > 0)
    {
        struct dj_awk_value* cell = _in->pool[--_in->pool_count];

        d_awk_value_set_uninit(cell);

        return cell;
    }

    return d_awk_value_new();
}

/**
 * @brief Returns a scratch cell to the free list.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in,out] _cell  the cell to return; may be NULL.
 */
static
void
d_internal_release(
    struct dj_awk_interp* _in,
    struct dj_awk_value*  _cell
)
{
    // a cell that cannot be held is simply freed
    if (!_cell)
    {
        return;
    }

    // grow the list when it is full
    if (_in->pool_count == _in->pool_capacity)
    {
        const size_t capacity = (_in->pool_capacity == 0)
                              ? 32u
                              : (_in->pool_capacity * 2u);

        struct dj_awk_value** grown = realloc(_in->pool,
                                              capacity * sizeof(*grown));

        // free the cell rather than losing track of it
        if (!grown)
        {
            d_awk_value_free(_cell);

            return;
        }

        _in->pool          = grown;
        _in->pool_capacity = capacity;
    }

    d_awk_value_set_uninit(_cell);
    _in->pool[_in->pool_count++] = _cell;

    return;
}

/**
 * @brief Finds a parameter or local of the innermost call, if any.
 *
 * @param[in]  _in      the interpreter.
 * @param[in]  _name    the variable name.
 * @param[out] _out_at  receives the index within the frame; may be NULL.
 * @return The frame holding it, or NULL when the name is not local.
 */
static
struct dj_internal_frame*
d_internal_local(
    struct dj_awk_interp* _in,
    const char*           _name,
    size_t*               _out_at
)
{
    // only the innermost frame is visible; awk has no nested scopes
    if (_in->frame_count == 0)
    {
        return NULL;
    }

    struct dj_internal_frame* frame = &_in->frames[_in->frame_count - 1u];

    for (size_t at = 0; at < frame->count; ++at)
    {
        if (strcmp(frame->names[at],
                   _name) == 0)
        {
            // report the slot when the caller asked for it
            if (_out_at)
            {
                *_out_at = at;
            }

            return frame;
        }
    }

    return NULL;
}

/**
 * @brief Resolves a scalar variable to its cell, creating a global if needed.
 *
 * @param[in] _in    the interpreter.
 * @param[in] _name  the variable name.
 * @return The cell, or NULL on failure.
 */
static
struct dj_awk_value*
d_internal_cell(
    struct dj_awk_interp* _in,
    const char*           _name
)
{
    size_t                          at    = 0;
    struct dj_internal_frame* const frame = d_internal_local(_in,
                                                             _name,
                                                             &at);

    // a local shadows a global of the same name
    if (frame)
    {
        // a slot first used as a scalar acquires a cell here
        if (!frame->cells[at])
        {
            frame->cells[at] = d_awk_value_new();
        }

        return frame->cells[at];
    }

    return d_awk_array_lookup(_in->globals,
                              _name,
                              strlen(_name));
}

/**
 * @brief Resolves a variable to its array, creating one if needed.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _name  the variable name.
 * @return The array, or NULL on failure.
 */
static
struct dj_awk_array*
d_internal_array(
    struct dj_awk_interp* _in,
    const char*           _name
)
{
    size_t                          at    = 0;
    struct dj_internal_frame* const frame = d_internal_local(_in,
                                                             _name,
                                                             &at);

    // a local slot may already hold a borrowed or an owned array
    if (frame)
    {
        // a slot first used as an array acquires one, owned by the frame
        if (!frame->arrays[at])
        {
            frame->arrays[at]     = d_awk_array_new();
            frame->owns_array[at] = true;
        }

        return frame->arrays[at];
    }

    struct dj_awk_value* const cell = d_awk_array_lookup(_in->globals,
                                                         _name,
                                                         strlen(_name));

    // abandon the lookup when the global could not be created
    if (!cell)
    {
        return NULL;
    }

    // a global first used as an array acquires one, owned by the interpreter
    if (d_awk_value_tag_of(cell) != D_AWK_VAL_ARRAY)
    {
        struct dj_awk_array* const array = d_awk_array_new();

        // abandon the lookup when the array could not be held
        if (!array)
        {
            return NULL;
        }

        // grow the ownership list when it is full
        if (_in->owned_count == _in->owned_capacity)
        {
            const size_t capacity = (_in->owned_capacity == 0)
                                  ? 8u
                                  : (_in->owned_capacity * 2u);

            struct dj_awk_array** grown = realloc(_in->owned,
                                                  capacity * sizeof(*grown));

            // free the array rather than losing track of it
            if (!grown)
            {
                d_awk_array_free(array);

                return NULL;
            }

            _in->owned          = grown;
            _in->owned_capacity = capacity;
        }

        _in->owned[_in->owned_count++] = array;
        (void)d_awk_value_set_array(cell,
                                    array);
    }

    return d_awk_value_array_of(cell);
}

/**
 * @brief Returns the text of a special variable.
 *
 * @param[in] _in        the interpreter.
 * @param[in] _name      the variable name.
 * @param[in] _fallback  the value to use when the variable has no cell, which
 *                       is when memory ran out.
 * @return The text, owned by the variable's cell.
 *
 * CAUTION: An empty special is a value. FS="" splits a record into characters
 * and RS="" selects paragraph mode; falling back to the default whenever the
 * text is empty makes both unreachable.  Each special starts at its default
 * (d_awk_interp_new), so one that is empty, or uninitialised, was assigned so:
 * ORS = nothing_set ends no line, as in every awk.
 */
static
const char*
d_internal_special(
    struct dj_awk_interp* _in,
    const char*           _name,
    const char*           _fallback
)
{
    struct dj_awk_value* const cell = d_internal_cell(_in,
                                                      _name);

    // a special whose cell could not be held reads as its documented default
    if (!cell)
    {
        return _fallback;
    }

    return d_awk_value_text(cell,
                            NULL,
                            NULL);
}

/**
 * @brief Returns a value's text, a number's written as CONVFMT has it.
 *
 * @note Every builtin that takes a text, and every pattern and name made by
 *       an expression, reads its value through this: POSIX converts a number
 *       by CONVFMT wherever it is not printed.
 *
 * @param[in]     _in          the interpreter.
 * @param[in,out] _cell        the value, which keeps the text.
 * @param[out]    _out_length  receives the text's length; may be NULL.
 * @return The text, owned by the cell.
 */
static
const char*
d_internal_as_text(
    struct dj_awk_interp* _in,
    struct dj_awk_value*  _cell,
    size_t*               _out_length
)
{
    return d_awk_value_text(_cell,
                            d_internal_special(_in,
                                               "CONVFMT",
                                               "%.6g"),
                            _out_length);
}


//==============================================================================
// 3.  RECORDS AND FIELDS
//==============================================================================
// the two validity flags are the whole of the lazy discipline.  Reading a
// field or NF forces a split; writing a field invalidates $0; writing $0
// invalidates the fields.  Nothing else may touch them.

/**
 * @brief Replaces $0 and invalidates the fields.
 *
 * @param[in,out] _in      the interpreter.
 * @param[in]     _text    the record bytes.
 * @param[in]     _length  the number of bytes.
 * @return true if the record was stored; false otherwise.
 *
 * Long as the record's buffer, its terminator and its lazy splitting each need
 * a step.
 */
static
bool
d_internal_set_record(
    struct dj_awk_interp* _in,
    const char*           _text,
    size_t                _length
)
{
    // grow the buffer when the record and its terminator do not fit
    if (_in->record_capacity < (_length + 1u))
    {
        char* grown = realloc(_in->record,
                              _length + 1u);

        // report the failure rather than truncating the record
        if (!grown)
        {
            return d_internal_fail(_in,
                                   "out of memory");
        }

        _in->record          = grown;
        _in->record_capacity = _length + 1u;
    }

    // a zero-length record still needs a terminated buffer
    if (_length > 0)
    {
        memcpy(_in->record,
               _text,
               _length);
    }

    _in->record[_length] = '\0';
    _in->record_length   = _length;
    _in->record_tag      = D_AWK_VAL_STRNUM;
    _in->record_valid    = true;
    _in->fields_valid    = false;

    // A record is divided by the FS in force when it ARRIVED, not by whatever
    // FS holds when the division is finally demanded.  Lazy splitting makes
    // that distinction observable, so the separator is captured here:
    //   FS=":"; $0="a:b:c"; FS="-"; print $1   ->   a
    // Reading FS at split time would print the whole record instead.
    const char* const separator = d_internal_special(_in,
                                                     "FS",
                                                     " ");
    const size_t      span      = strlen(separator);

    // in paragraph mode a newline separates fields whatever FS is, as POSIX
    // says of RS="": FS=":" divides "a:b\nc" into three.  The default FS
    // already divides at newlines and an empty one at every byte, so only a
    // single other byte and a pattern are widened, into a pattern that also
    // matches a newline: "[c]|\n", or "\c|\n" for the two bytes a bracket
    // expression cannot hold alone, and "(FS)|\n".
    const bool widen = ( (d_internal_special(_in,
                                             "RS",
                                             "\n")[0] == '\0')  &&
                         (span > 0u)                            &&
                         ( (span > 1u) ||
                           (separator[0] != ' ') ) );

    // grow the snapshot when the separator, widened, and its terminator do
    // not fit
    if (_in->split_fs_capacity < (span + 6u))
    {
        char* grown = realloc(_in->split_fs,
                              span + 6u);

        // a snapshot that cannot be held falls back to the live FS
        if (!grown)
        {
            return true;
        }

        _in->split_fs          = grown;
        _in->split_fs_capacity = span + 6u;
    }

    // the separator is kept as it is outside paragraph mode
    if (!widen)
    {
        memcpy(_in->split_fs,
               separator,
               span + 1u);
    }
    else if (span > 1u)
    {
        (void)snprintf(_in->split_fs,
                       span + 6u,
                       "(%s)|\n",
                       separator);
    }
    else if ( (separator[0] == '\\') ||
              (separator[0] == '^') )
    {
        (void)snprintf(_in->split_fs,
                       span + 6u,
                       "\\%c|\n",
                       separator[0]);
    }
    else
    {
        (void)snprintf(_in->split_fs,
                       span + 6u,
                       "[%c]|\n",
                       separator[0]);
    }

    return true;
}

/**
 * @brief Appends one field to the field vector.
 *
 * @param[in,out] _in      the interpreter.
 * @param[in]     _text    the field bytes.
 * @param[in]     _length  the number of bytes.
 * @return true if the field was appended; false otherwise.
 */
static
bool
d_internal_push_field(
    struct dj_awk_interp* _in,
    const char*           _text,
    size_t                _length
)
{
    // grow the vector when it is full
    if (_in->field_count == _in->field_capacity)
    {
        const size_t capacity = (_in->field_capacity == 0)
                              ? 16u
                              : (_in->field_capacity * 2u);

        struct dj_awk_value** grown = realloc(_in->fields,
                                              capacity * sizeof(*grown));

        // report the failure rather than dropping the field
        if (!grown)
        {
            return d_internal_fail(_in,
                                   "out of memory");
        }

        // a freshly grown slot holds no cell until one is needed
        for (size_t at = _in->field_capacity; at < capacity; ++at)
        {
            grown[at] = NULL;
        }

        _in->fields         = grown;
        _in->field_capacity = capacity;
    }

    // a slot reuses its cell across records rather than reallocating
    if (!_in->fields[_in->field_count])
    {
        _in->fields[_in->field_count] = d_awk_value_new();

        // report the failure rather than leaving an empty slot
        if (!_in->fields[_in->field_count])
        {
            return d_internal_fail(_in,
                                   "out of memory");
        }
    }

    // a field is input-derived, so the numeric string rule applies
    if (!d_awk_value_set_input(_in->fields[_in->field_count],
                               _text,
                               _length))
    {
        return d_internal_fail(_in,
                               "out of memory");
    }

    _in->field_count++;

    return true;
}

/**
 * @brief Divides text by a separator, appending each piece through a callback.
 *
 * @note The three POSIX rules are all here.  A separator of a single blank
 *       splits on runs of blanks and tabs and discards leading and trailing
 *       ones; any other single character splits on that byte literally;
 *       anything longer is an extended regular expression.
 *
 * @param[in,out] _in         the interpreter.
 * @param[in]     _text       the bytes to divide.
 * @param[in]     _length     the number of bytes.
 * @param[in]     _separator  the separator text.
 * @param[in]     _append     receives each piece.
 * @param[in,out] _user       passed through to the callback.
 * @return true if the text was divided; false otherwise.
 *
 * Long as each kind of separator - blanks, one character, empty, a regular
 * expression - splits in a way of its own.
 */
static
bool
d_internal_split_into(
    struct dj_awk_interp* _in,
    const char*           _text,
    size_t                _length,
    const char*           _separator,
    bool (*_append)(struct dj_awk_interp*, void*, const char*, size_t),
    void*                 _user
)
{
    const size_t span = strlen(_separator);

    // the default separator splits on runs of blanks and trims the ends
    if ( (span == 1u)           &&
         (_separator[0] == ' ') )
    {
        size_t at = 0;

        while (at < _length)
        {
            // skip the run of blanks before the next field
            while ( (at < _length)          &&
                    ( (_text[at] == ' ')   ||
                      (_text[at] == '\t')  ||
                      (_text[at] == '\n') ) )
            {
                at++;
            }

            // a trailing run of blanks yields no field
            if (at >= _length)
            {
                break;
            }

            const size_t start = at;

            while ( (at < _length)       &&
                    (_text[at] != ' ')   &&
                    (_text[at] != '\t')  &&
                    (_text[at] != '\n') )
            {
                at++;
            }

            // abandon the split when the piece could not be appended
            if (!_append(_in,
                         _user,
                         &_text[start],
                         at - start))
            {
                return false;
            }
        }

        return true;
    }

    // an empty record yields no fields whatever the separator
    if (_length == 0)
    {
        return true;
    }

    // an empty separator splits into individual characters.  POSIX leaves
    // this undefined; gawk and one-true-awk both do it, and T.split tests it
    // four ways.  Without it the regex path below would find only empty
    // matches, which separate nothing, and yield the whole string as one field.
    if (span == 0)
    {
        for (size_t at = 0; at < _length; ++at)
        {
            // abandon the split when a character could not be appended
            if (!_append(_in,
                         _user,
                         &_text[at],
                         1u))
            {
                return false;
            }
        }

        return true;
    }

    // a single character other than blank separates literally
    if (span == 1u)
    {
        size_t start = 0;

        for (size_t at = 0; at <= _length; ++at)
        {
            // the end of the text closes the final field
            if ( (at == _length)              ||
                 (_text[at] == _separator[0]) )
            {
                // abandon the split when the piece could not be appended
                if (!_append(_in,
                             _user,
                             &_text[start],
                             at - start))
                {
                    return false;
                }

                start = at + 1u;
            }
        }

        return true;
    }

    enum dj_regex_status status = D_REGEX_OK;
    struct dj_regex*     regex  = d_regex_compile(_separator,
                                                  &status);

    // a separator that will not compile is a runtime error, naming it
    if (!regex)
    {
        return d_internal_fail_about(_in,
                                     d_regex_status_text(status),
                                     _separator);
    }

    size_t start = 0;
    size_t from  = 0;

    // each match of the separator closes the field before it
    while (from <= _length)
    {
        struct dj_regex_match match = { 0, 0 };

        // no further separator leaves the remainder as the last field
        if (!d_regex_search(regex,
                            _text,
                            _length,
                            from,
                            &match))
        {
            break;
        }

        // an empty match separates nothing, as in every awk: the search goes
        // on a byte past it, so that "[,;]*" separates at each run of them
        if (match.length == 0)
        {
            from = match.start + 1u;

            continue;
        }

        // abandon the split when the piece could not be appended
        if (!_append(_in,
                     _user,
                     &_text[start],
                     match.start - start))
        {
            d_regex_free(regex);

            return false;
        }

        start = match.start + match.length;
        from  = start;
    }

    const bool ok = _append(_in,
                            _user,
                            &_text[start],
                            _length - start);

    d_regex_free(regex);

    return ok;
}

/**
 * @brief Appends one piece to the interpreter's field vector.
 *
 * @param[in,out] _in      the interpreter.
 * @param[in]     _user    unused.
 * @param[in]     _text    the piece bytes.
 * @param[in]     _length  the number of bytes.
 * @return true if the field was appended; false otherwise.
 */
static
bool
d_internal_field_sink(
    struct dj_awk_interp* _in,
    void*                 _user,
    const char*           _text,
    size_t                _length
)
{
    (void)_user;

    return d_internal_push_field(_in,
                                 _text,
                                 _length);
}

/**
 * @brief Divides the record into fields if that has not already happened.
 *
 * @param[in,out] _in  the interpreter.
 * @return true if the fields are available; false otherwise.
 */
static
bool
d_internal_ensure_fields(
    struct dj_awk_interp* _in
)
{
    // the split is performed once per record, on first demand
    if (_in->fields_valid)
    {
        return true;
    }

    _in->field_count  = 0;
    _in->fields_valid = true;

    // the separator captured when the record arrived, not the live one
    const char* const separator = _in->split_fs
                                ? _in->split_fs
                                : d_internal_special(_in,
                                                     "FS",
                                                     " ");

    return d_internal_split_into(_in,
                                 _in->record,
                                 _in->record_length,
                                 separator,
                                 d_internal_field_sink,
                                 NULL);
}

/**
 * @brief Rebuilds $0 from the fields if a field has been written since.
 *
 * @param[in,out] _in  the interpreter.
 * @return true if $0 is current; false otherwise.
 */
static
bool
d_internal_ensure_record(
    struct dj_awk_interp* _in
)
{
    // the rebuild happens once, on first demand after a field assignment
    if (_in->record_valid)
    {
        return true;
    }

    // the OFS of the last field assignment, not whatever OFS holds now
    const char* const ofs    = (_in->rebuild_ofs)
                             ? _in->rebuild_ofs
                             : d_internal_special(_in,
                                                  "OFS",
                                                  " ");
    const size_t      span   = strlen(ofs);
    size_t            needed = 0;

    for (size_t at = 0; at < _in->field_count; ++at)
    {
        size_t length = 0;

        (void)d_awk_value_text(_in->fields[at],
                               NULL,
                               &length);
        needed += length + ((at > 0) ? span : 0u);
    }

    char* buffer = malloc(needed + 1u);

    // report the failure rather than leaving a stale record
    if (!buffer)
    {
        return d_internal_fail(_in,
                               "out of memory");
    }

    size_t used = 0;

    for (size_t at = 0; at < _in->field_count; ++at)
    {
        // the separator joins fields rather than leading them
        if (at > 0)
        {
            memcpy(&buffer[used],
                   ofs,
                   span);
            used += span;
        }

        size_t            length = 0;
        const char* const text   = d_awk_value_text(_in->fields[at],
                                                    NULL,
                                                    &length);

        memcpy(&buffer[used],
               text,
               length);
        used += length;
    }

    buffer[used] = '\0';

    const bool ok = d_internal_set_record(_in,
                                          buffer,
                                          used);

    free(buffer);

    // the rebuild must not itself invalidate the fields it came from; and a
    // record a program put together is its string, not input
    _in->fields_valid = true;
    _in->record_tag   = D_AWK_VAL_STRING;

    return ok;
}

/**
 * @brief Returns NF, forcing a split if needed.
 *
 * @param[in] _in  the interpreter.
 * @return The number of fields.
 */
static
size_t
d_internal_field_count(
    struct dj_awk_interp* _in
)
{
    (void)d_internal_ensure_fields(_in);

    return _in->field_count;
}

/**
 * @brief Marks $0 as no longer agreeing with the fields, keeping the OFS in
 *        force now for the rebuild.
 *
 * @note POSIX has $0 recomputed when a field is assigned, with the OFS of that
 *       moment; the rebuild is lazy, so the separator is captured here, as FS
 *       is when a record arrives:  OFS = ":"; $3 = "x"; OFS = "-"; print  ->
 *       a:b:x.  Each assignment captures it again, since each one conceptually
 *       rebuilds the whole record.
 *
 * @param[in,out] _in  the interpreter.
 */
static
void
d_internal_invalidate_record(
    struct dj_awk_interp* _in
)
{
    const char* const ofs  = d_internal_special(_in,
                                                "OFS",
                                                " ");
    const size_t      span = strlen(ofs);

    _in->record_valid = false;

    // grow the snapshot when the separator and its terminator do not fit
    if (_in->rebuild_ofs_capacity < (span + 1u))
    {
        char* const grown = realloc(_in->rebuild_ofs,
                                    span + 1u);

        // a snapshot that cannot be held leaves the rebuild the live OFS
        if (!grown)
        {
            free(_in->rebuild_ofs);
            _in->rebuild_ofs          = NULL;
            _in->rebuild_ofs_capacity = 0;

            return;
        }

        _in->rebuild_ofs          = grown;
        _in->rebuild_ofs_capacity = span + 1u;
    }

    memcpy(_in->rebuild_ofs,
           ofs,
           span + 1u);

    return;
}

/**
 * @brief Assigns one field, extending the record with empty fields if needed.
 *
 * @note Assigning to $0 replaces the record and forces a fresh split; assigning
 *       to a field beyond NF creates the intervening empty fields, which is why
 *       merely *referencing* such a field must not come through here.
 *       Either keeps the value's type, as a variable does: after $1 = "3.0",
 *       $1 is a string and not 3, and after $1 = 1 / 3 it is that number,
 *       though $0 has its text. What $0 is then split into is input again.
 *
 * @param[in,out] _in     the interpreter.
 * @param[in]     _index  the field number; zero means the whole record.
 * @param[in]     _value  the value to assign.
 * @return true if the assignment succeeded; false otherwise.
 */
static
bool
d_internal_set_field(
    struct dj_awk_interp* _in,
    size_t                _index,
    struct dj_awk_value*  _value
)
{
    size_t            length = 0;
    const char* const text   = d_awk_value_text(_value,
                                                d_internal_special(_in,
                                                                   "CONVFMT",
                                                                   "%.6g"),
                                                &length);

    const enum dj_awk_value_tag tag    = d_awk_value_tag_of(_value);

    // assigning the whole record discards the previous division
    if (_index == 0)
    {
        const double number = (tag == D_AWK_VAL_NUMBER)
                            ? d_awk_value_number(_value)
                            : 0.0;

        // abandon the assignment when the record could not be stored
        if (!d_internal_set_record(_in,
                                   text,
                                   length))
        {
            return false;
        }

        // a host's value is read as input is, by its look
        if (tag != D_AWK_VAL_EXTERN)
        {
            _in->record_tag    = tag;
            _in->record_number = number;
        }

        return true;
    }

    // abandon the assignment when the record could not be divided
    if (!d_internal_ensure_fields(_in))
    {
        return false;
    }

    // a field past the end brings the intervening empty ones into being
    while (_in->field_count < _index)
    {
        // abandon the assignment when a filler field could not be held
        if (!d_internal_push_field(_in,
                                   "",
                                   0))
        {
            return false;
        }
    }

    struct dj_awk_value* const field = _in->fields[_index - 1u];

    // the value is copied with the text CONVFMT gives it now, which is $0's; a
    // host's value is taken as the text it has at this moment
    const bool held = (tag == D_AWK_VAL_EXTERN)
                    ? d_awk_value_set_input(field,
                                            text,
                                            length)
                    : d_awk_value_copy(field,
                                       _value);

    // abandon the assignment when the field could not be held
    if (!held)
    {
        return d_internal_fail(_in,
                               "out of memory");
    }

    d_internal_invalidate_record(_in);

    return true;
}


//==============================================================================
// 4.  EXPRESSIONS
//==============================================================================

/**
 * @brief Returns the compiled pattern for a match operand.
 *
 * @note A literal is compiled once when the tree is built.  A dynamic pattern
 *       is a string computed at run time and must be compiled here, so the
 *       caller is told whether to release the result.
 *
 * @param[in,out] _in         the interpreter.
 * @param[in]     _node       the operand.
 * @param[out]    _out_owned  receives whether the caller must free the pattern.
 * @return The pattern, or NULL on failure.
 */
static
struct dj_regex*
d_internal_regex_of(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    bool*                 _out_owned
)
{
    *_out_owned = false;

    // a literal carries its pattern, compiled when the program was parsed
    if (_node->kind == D_AWK_N_REGEX)
    {
        return _node->regex;
    }

    struct dj_awk_value* const scratch = d_internal_acquire(_in);

    // abandon the match when the scratch cell could not be held
    if (!scratch)
    {
        (void)d_internal_fail(_in,
                              "out of memory");

        return NULL;
    }

    // abandon the match when the pattern text failed to evaluate
    if (!d_internal_eval(_in,
                         _node,
                         scratch))
    {
        d_internal_release(_in,
                           scratch);

        return NULL;
    }

    size_t            length = 0;
    const char* const text   = d_internal_as_text(_in,
                                                  scratch,
                                                  &length);

    enum dj_regex_status status = D_REGEX_OK;
    struct dj_regex*     regex  = d_regex_compile(text,
                                                  &status);

    // a dynamic pattern that will not compile is a runtime error, naming it
    if (!regex)
    {
        (void)d_internal_fail_about(_in,
                                    d_regex_status_text(status),
                                    text);
    }

    d_internal_release(_in,
                       scratch);

    // abandon the match when the pattern did not compile
    if (!regex)
    {
        return NULL;
    }

    *_out_owned = true;

    return regex;
}

/**
 * @brief Evaluates a node and reports its truth.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the node to evaluate.
 * @return true if the value is true in awk's sense; false otherwise or on
 *         failure.
 */
static
bool
d_internal_truth(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node
)
{
    struct dj_awk_value* const scratch = d_internal_acquire(_in);

    // abandon the test when the scratch cell could not be held
    if (!scratch)
    {
        return d_internal_fail(_in,
                               "out of memory");
    }

    const bool ok    = d_internal_eval(_in,
                                       _node,
                                       scratch);
    const bool truth = ok ? d_awk_value_is_true(scratch) : false;

    d_internal_release(_in,
                       scratch);

    return truth;
}

/**
 * @brief Joins a node's subscript parts into a single key.
 *
 * @param[in,out] _in          the interpreter.
 * @param[in]     _node        the node whose list holds the parts.
 * @param[out]    _buffer      receives the key; owned by the caller on success.
 * @param[out]    _out_length  receives the key length.
 * @return true if the key was built; false otherwise.
 */
static
bool
d_internal_subscript(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    char**                _buffer,
    size_t*               _out_length
)
{
    const char*          parts[16]   = {0};
    size_t               lengths[16] = {0};
    struct dj_awk_value* cells[16]   = {0};
    const size_t         count       = _node->count;

    // a subscript of more parts than are held here is refused, not cut short
    if (count > 16u)
    {
        return d_internal_fail(_in,
                               "a subscript has more than 16 parts");
    }

    for (size_t at = 0; at < count; ++at)
    {
        cells[at] = d_internal_acquire(_in);

        // abandon the subscript when a part could not be evaluated
        if ( (!cells[at])                  ||
             (!d_internal_eval(_in,
                               _node->list[at],
                               cells[at])) )
        {
            for (size_t back = 0; back <= at; ++back)
            {
                d_internal_release(_in,
                                   cells[back]);
            }

            return false;
        }

        parts[at] = d_awk_value_text(cells[at],
                                     d_internal_special(_in,
                                                        "CONVFMT",
                                                        "%.6g"),
                                     &lengths[at]);
    }

    const char* const subsep = d_internal_special(_in,
                                                  "SUBSEP",
                                                  "\034");
    const size_t      needed = d_awk_subscript_join(NULL,
                                                    0,
                                                    parts,
                                                    lengths,
                                                    count,
                                                    subsep);

    *_buffer = malloc(needed + 1u);

    // report the failure rather than returning a partial key
    if (!*_buffer)
    {
        for (size_t at = 0; at < count; ++at)
        {
            d_internal_release(_in,
                               cells[at]);
        }

        return d_internal_fail(_in,
                               "out of memory");
    }

    (void)d_awk_subscript_join(*_buffer,
                               needed + 1u,
                               parts,
                               lengths,
                               count,
                               subsep);
    *_out_length = needed;

    for (size_t at = 0; at < count; ++at)
    {
        d_internal_release(_in,
                           cells[at]);
    }

    return true;
}

/**
 * @brief Evaluates the number of a field reference.
 *
 * @note A number that is negative, not a number at all, or too large for a
 *       size_t names no field, and converting one to size_t would be undefined
 *       behaviour, so all three are refused here, before the conversion.
 *
 * @param[in,out] _in      the interpreter.
 * @param[in]     _index   the expression after the `$`.
 * @param[out]    _out_at  receives the field number; 0 is the whole record.
 * @return true if the number names a field; false otherwise, with the error
 *         raised.
 */
static
bool
d_internal_field_number(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _index,
    size_t*               _out_at
)
{
    struct dj_awk_value* const index = d_internal_acquire(_in);

    // abandon the reference when the number could not be evaluated
    if ( (!index) ||
         (!d_internal_eval(_in,
                           _index,
                           index)) )
    {
        d_internal_release(_in,
                           index);

        return false;
    }

    const double number = d_awk_value_number(index);

    d_internal_release(_in,
                       index);

    // a negative field number has no meaning, and NaN compares false here
    if (!(number >= 0.0))
    {
        return d_internal_fail(_in,
                               "attempt to access a field < 0");
    }

    // a field number past what an index can hold names no field
    if (number >= (double)SIZE_MAX)
    {
        return d_internal_fail(_in,
                               "field number out of range");
    }

    *_out_at = (size_t)number;

    return true;
}

/**
 * @brief Reads a field by number.
 *
 * @note A field past NF reads as the uninitialised value and is NOT created;
 *       only an assignment brings it into being.
 *
 * @param[in,out] _in   the interpreter.
 * @param[in]     _at   the field number; 0 is the whole record.
 * @param[out]    _out  receives the field's value.
 * @return true if the field was read; false otherwise.
 */
static
bool
d_internal_field_value(
    struct dj_awk_interp* _in,
    size_t                _at,
    struct dj_awk_value*  _out
)
{
    // the whole record is rebuilt on demand rather than eagerly
    if (_at == 0)
    {
        // abandon the read when the record could not be rebuilt
        if (!d_internal_ensure_record(_in))
        {
            return false;
        }

        bool held = true;

        // the record is read as what it was given, or as input
        if (_in->record_tag == D_AWK_VAL_NUMBER)
        {
            d_awk_value_set_number(_out,
                                   _in->record_number);
        }
        else if (_in->record_tag == D_AWK_VAL_UNINIT)
        {
            d_awk_value_set_uninit(_out);
        }
        else if (_in->record_tag == D_AWK_VAL_STRING)
        {
            held = d_awk_value_set_string(_out,
                                          _in->record,
                                          _in->record_length);
        }
        else
        {
            held = d_awk_value_set_input(_out,
                                         _in->record,
                                         _in->record_length);
        }

        return held ? true
                    : d_internal_fail(_in,
                                      "out of memory");
    }

    // abandon the read when the record could not be divided
    if (!d_internal_ensure_fields(_in))
    {
        return false;
    }

    // a field past the end reads as empty and is not created
    if (_at > _in->field_count)
    {
        d_awk_value_set_uninit(_out);

        return true;
    }

    struct dj_awk_value* const field = _in->fields[_at - 1u];

    // a field assigned a number is that number: the text it keeps is $0's
    if (d_awk_value_tag_of(field) == D_AWK_VAL_NUMBER)
    {
        d_awk_value_set_number(_out,
                               d_awk_value_number(field));

        return true;
    }

    return d_awk_value_copy(_out,
                            field)
         ? true
         : d_internal_fail(_in,
                           "out of memory");
}

/**
 * @brief Assigns NF, which is computed rather than stored: shrinking it
 *        discards fields, growing it appends empty ones, and either way $0 is
 *        rebuilt from what is left.
 *
 * @param[in,out] _in     the interpreter.
 * @param[in]     _value  the value assigned.
 * @return true when assigned; false when the fields cannot grow.
 */
static
bool
d_internal_set_nf(
    struct dj_awk_interp* _in,
    struct dj_awk_value*  _value
)
{
    // abandon the assignment when the record could not be divided
    if (!d_internal_ensure_fields(_in))
    {
        return false;
    }

    const double wanted = d_awk_value_number(_value);

    // a negative count, or NaN, is no count of fields; gawk and one-true-awk
    // refuse it too, where POSIX leaves it undefined
    if (!(wanted >= 0.0))
    {
        return d_internal_fail(_in,
                               "NF set to a negative value");
    }

    // a count past what an index can hold is no count of fields either
    if (wanted >= (double)SIZE_MAX)
    {
        return d_internal_fail(_in,
                               "NF out of range");
    }

    const size_t count = (size_t)wanted;

    // shrinking discards fields
    while (_in->field_count > count)
    {
        _in->field_count--;
    }

    // growing appends empty ones
    while (_in->field_count < count)
    {
        // abandon the assignment when a field could not be held
        if (!d_internal_push_field(_in,
                                   "",
                                   0))
        {
            return false;
        }
    }

    d_internal_invalidate_record(_in);

    return true;
}

/**
 * @brief Resolves an assignment target to a place, evaluating its subscript or
 *        its field number exactly once.
 *
 * @note An element's cell belongs to its array, so a place is good only until
 *       the program next runs: whoever resolves one reads and writes it before
 *       any further evaluation, which could delete the element and free the
 *       cell.
 *
 * @param[in]  _in         the interpreter.
 * @param[in]  _target     the variable, field or subscript.
 * @param[out] _out_place  receives the place.
 * @return true if the target was resolved; false otherwise, with the error
 *         raised.
 */
static
bool
d_internal_place_of(
    struct dj_awk_interp*     _in,
    struct dj_awk_node*       _target,
    struct dj_internal_place* _out_place
)
{
    _out_place->cell  = NULL;
    _out_place->is_nf = false;
    _out_place->field = 0;

    // a field is numbered once, here
    if (_target->kind == D_AWK_N_FIELD)
    {
        return d_internal_field_number(_in,
                                       _target->a,
                                       &_out_place->field);
    }

    // NF has no cell; it is read and written through the record
    if ( (_target->kind == D_AWK_N_VAR) &&
         (strcmp(_target->text,
                 "NF") == 0) )
    {
        _out_place->is_nf = true;

        return true;
    }

    // a plain name resolves to its cell, which the container owns
    if (_target->kind == D_AWK_N_VAR)
    {
        _out_place->cell = d_internal_cell(_in,
                                           _target->text);

        return (_out_place->cell)
             ? true
             : d_internal_fail(_in,
                               "out of memory");
    }

    // nothing but a variable, a field or an element can be assigned; the
    // parser holds a program to that, and this holds a host's tree to it
    if (_target->kind != D_AWK_N_INDEX)
    {
        return d_internal_fail(_in,
                               "assignment to something that is not a "
                               "variable, field or array element");
    }

    char*  key    = NULL;
    size_t length = 0;

    // abandon the resolution when the subscript could not be built
    if (!d_internal_subscript(_in,
                              _target,
                              &key,
                              &length))
    {
        return false;
    }

    struct dj_awk_array* const array = d_internal_array(_in,
                                                        _target->a->text);

    // referencing a subscript creates the element, as awk specifies
    _out_place->cell = (array) ? d_awk_array_lookup(array,
                                                    key,
                                                    length)
                               : NULL;

    free(key);

    return (_out_place->cell)
         ? true
         : d_internal_fail(_in,
                           "out of memory");
}

/**
 * @brief Reads the value at a place.
 *
 * @param[in]  _in     the interpreter.
 * @param[in]  _place  the place.
 * @param[out] _out    receives the result.
 * @return true, always.
 */
static
bool
d_internal_place_read(
    struct dj_awk_interp*           _in,
    const struct dj_internal_place* _place,
    struct dj_awk_value*            _out
)
{
    // NF counts the fields, dividing the record if it must
    if (_place->is_nf)
    {
        d_awk_value_set_number(_out,
                               (double)d_internal_field_count(_in));

        return true;
    }

    // a variable or an element is copied out of its cell
    if (_place->cell)
    {
        return d_awk_value_copy(_out,
                                _place->cell)
             ? true
             : d_internal_fail(_in,
                               "out of memory");
    }

    return d_internal_field_value(_in,
                                  _place->field,
                                  _out);
}

/**
 * @brief Stores a value at a place.
 *
 * @param[in,out] _in     the interpreter.
 * @param[in]     _place  the place.
 * @param[in,out] _value  the value.
 * @return true when stored; false when the record or a cell cannot grow.
 *
 * The container owns the cell, so assignment copies into it; a field and NF
 * assign through the record machinery.
 */
static
bool
d_internal_place_write(
    struct dj_awk_interp*           _in,
    const struct dj_internal_place* _place,
    struct dj_awk_value*            _value
)
{
    // writing NF resizes the record
    if (_place->is_nf)
    {
        return d_internal_set_nf(_in,
                                 _value);
    }

    // a variable or an element takes a copy
    if (_place->cell)
    {
        return d_awk_value_copy(_place->cell,
                                _value)
             ? true
             : d_internal_fail(_in,
                               "out of memory");
    }

    return d_internal_set_field(_in,
                                _place->field,
                                _value);
}

/**
 * @brief Stores a value into whatever a target node denotes.
 *
 * @param[in,out] _in      the interpreter.
 * @param[in]     _target  the variable, field or subscript to assign to.
 * @param[in,out] _value   the value to store.
 * @return true if the assignment succeeded; false otherwise.
 */
static
bool
d_internal_assign_to(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _target,
    struct dj_awk_value*  _value
)
{
    struct dj_internal_place place = {0};

    // abandon the assignment when the target could not be resolved
    if (!d_internal_place_of(_in,
                             _target,
                             &place))
    {
        return false;
    }

    return d_internal_place_write(_in,
                                  &place,
                                  _value);
}


//==============================================================================
// 5.  FORMATTED OUTPUT
//==============================================================================

/**
 * @brief Ensures a growing text buffer can hold a number of bytes, doubling it
 *        so a run of appends costs amortised constant time.
 *
 * @param[in]     _in        the interpreter, for the error.
 * @param[out]    _buffer    the buffer; may be NULL, and is replaced when it
 *                           moves.
 * @param[in,out] _capacity  its capacity, updated with it.
 * @param[in]     _needed    the bytes it must hold, a terminator included.
 * @return true if the buffer holds `_needed` bytes; false otherwise, with the
 *         error raised.
 */
static
bool
d_internal_grow(
    struct dj_awk_interp* _in,
    char**                _buffer,
    size_t*               _capacity,
    size_t                _needed
)
{
    // a buffer already large enough is left where it is
    if (_needed <= *_capacity)
    {
        return true;
    }

    size_t wanted = (*_capacity == 0) ? 128u : *_capacity;

    // double until the request fits, stopping before the size wraps
    while ( (wanted < _needed) &&
            (wanted <= (SIZE_MAX / 2u)) )
    {
        wanted *= 2u;
    }

    // a request past the largest doubling is taken exactly
    if (wanted < _needed)
    {
        wanted = _needed;
    }

    char* const grown = realloc(*_buffer,
                                wanted);

    // report the failure rather than truncating the text
    if (!grown)
    {
        return d_internal_fail(_in,
                               "out of memory");
    }

    *_buffer   = grown;
    *_capacity = wanted;

    return true;
}

/**
 * @brief Appends one snprintf conversion to a growing text, whatever its
 *        length.
 *
 * @note The conversion is tried in the room left; one that did not fit is
 *       measured by that same call, the buffer grown to hold it, and the call
 *       made again.  A fixed scratch buffer here clamped every conversion to
 *       511 bytes, so `printf "%s", $0` silently cut a long line short.
 *
 * @param[in,out] _in        the interpreter, for the error.
 * @param[out]    _buffer    the text; may be NULL, and is replaced when it
 *                           moves.
 * @param[in,out] _used      the bytes it holds, advanced past the conversion.
 * @param[in,out] _capacity  its capacity, updated with it.
 * @param[in]     _spec      the one conversion, as snprintf reads it. ...:
 *                           the conversion's argument.
 * @return true if the conversion was appended; false otherwise, with the error
 *         raised.
 */
static
bool
d_internal_append_formatted(
    struct dj_awk_interp* _in,
    char**                _buffer,
    size_t*               _used,
    size_t*               _capacity,
    const char*           _spec,
    ...
)
{
    va_list arguments;
    va_list again;

    va_start(arguments,
             _spec);
    va_copy(again,
            arguments);

    const size_t room  = *_capacity - *_used;
    const int    wrote = vsnprintf((room > 0u) ? &(*_buffer)[*_used] : NULL,
                                   room,
                                   _spec,
                                   arguments);

    va_end(arguments);

    // a conversion the C library cannot render is an error, not empty text
    if (wrote < 0)
    {
        va_end(again);

        return d_internal_fail(_in,
                               "printf: a conversion could not be "
                               "rendered");
    }

    // a conversion that did not fit is rendered again into room for it
    if ((size_t)wrote >= room)
    {
        // abandon the conversion when the text could not grow
        if (!d_internal_grow(_in,
                             _buffer,
                             _capacity,
                             *_used + (size_t)wrote + 1u))
        {
            va_end(again);

            return false;
        }

        (void)vsnprintf(&(*_buffer)[*_used],
                        *_capacity - *_used,
                        _spec,
                        again);
    }

    va_end(again);
    *_used += (size_t)wrote;

    return true;
}

/**
 * @brief Appends a text as %s does, but all of it: C's own stops at a NUL,
 *        which a text of awk's may hold.
 *
 * @param[in,out] _in        the interpreter, for the error.
 * @param[out]    _buffer    the text so far, as d_internal_append_formatted
 *                           takes it.
 * @param[in,out] _used      its length.
 * @param[in,out] _capacity  its capacity.
 * @param[in]     _spec      the conversion, `%` through the precision, each
 *                           star's number written in its place.
 * @param[in]     _text      the text to append.
 * @param[in]     _length    its length.
 * @return true if the text was appended; false otherwise, with the error
 *         raised.
 */
static
bool
d_internal_append_text(
    struct dj_awk_interp* _in,
    char**                _buffer,
    size_t*               _used,
    size_t*               _capacity,
    const char*           _spec,
    const char*           _text,
    size_t                _length
)
{
    const char*   at        = &_spec[1];
    char*         end       = NULL;
    bool          left      = false;
    unsigned long width     = 0;
    unsigned long precision = 0;
    size_t        shown     = _length;

    // `-` is the one flag that means something to a text
    while ( (*at != '\0') &&
            (strchr("-+ #0",
                    *at) != NULL) )
    {
        left = ( (left) ||
                 (*at == '-') );
        ++at;
    }

    width = strtoul(at,
                    &end,
                    10);

    // the precision is the most of the text that is shown
    if (*end == '.')
    {
        precision = strtoul(end + 1,
                            NULL,
                            10);
        shown     = (precision < _length) ? (size_t)precision : _length;
    }

    // a width past an int's range is one the C library refuses too
    if (width > (unsigned long)INT_MAX)
    {
        return d_internal_fail(_in,
                               "printf: a conversion could not be "
                               "rendered");
    }

    const size_t padding = ((size_t)width > shown) ? (size_t)width - shown
                                                   : 0u;

    // abandon the conversion when the text could not grow
    if (!d_internal_grow(_in,
                         _buffer,
                         _capacity,
                         *_used + shown + padding + 1u))
    {
        return false;
    }

    char* const out = &(*_buffer)[*_used];

    memset(out + ((left) ? shown : 0u),
           ' ',
           padding);
    memcpy(out + ((left) ? 0u : padding),
           _text,
           shown);
    out[shown + padding] = '\0';
    *_used += shown + padding;

    return true;
}

/**
 * @brief Renders %d, %i, %o, %u, %x or %X.
 *
 * @note A value outside what a long long, or for the unsigned conversions an
 *       unsigned long long, can hold would be undefined behaviour to convert,
 *       so it is rendered as its integral value with %.0f instead, keeping the
 *       flags and the width: gawk's answer, and every digit is the value's.
 *       NaN and the infinities come out as the C library spells them.
 *
 * @param[in,out] _in           the interpreter.
 * @param[out]    _buffer       the text, as d_internal_append_formatted takes
 *                              it.
 * @param[in,out] _used         its length.
 * @param[in,out] _capacity     its capacity.
 * @param[in,out] _spec         the conversion so far, `%` through the
 *                              precision, with room for four more bytes and a
 *                              terminator.
 * @param[in]     _spec_length  the length of `_spec`.
 * @param[in]     _conversion   the conversion letter.
 * @param[in]     _number       the value.
 * @return true if the conversion was appended; false otherwise.
 */
static
bool
d_internal_format_integer(
    struct dj_awk_interp* _in,
    char**                _buffer,
    size_t*               _used,
    size_t*               _capacity,
    char*                 _spec,
    size_t                _spec_length,
    char                  _conversion,
    double                _number
)
{
    const bool is_signed = ( (_conversion == 'd') ||
                             (_conversion == 'i') );

    // the range a conversion to long long, or unsigned long long, survives;
    // both bounds are powers of two, so the doubles hold them exactly
    const bool fits = is_signed
                    ? ( (_number >= -9223372036854775808.0) &&
                        (_number <   9223372036854775808.0) )
                    : ( (_number >  -9223372036854775808.0) &&
                        (_number <  18446744073709551616.0) );

    // a value past the range is rendered as an integral double
    if (!fits)
    {
        char* const dot = memchr(_spec,
                                 '.',
                                 _spec_length);

        // a precision means digits after a point, which %.0f has none of
        const size_t kept = (dot) ? (size_t)(dot - _spec) : _spec_length;

        memcpy(&_spec[kept],
               ".0f",
               4u);

        return d_internal_append_formatted(_in,
                                           _buffer,
                                           _used,
                                           _capacity,
                                           _spec,
                                           _number);
    }

    _spec[_spec_length++] = 'l';
    _spec[_spec_length++] = 'l';
    _spec[_spec_length++] = (_conversion == 'i') ? 'd' : _conversion;
    _spec[_spec_length]   = '\0';

    // a signed conversion takes the value as it is
    if (is_signed)
    {
        return d_internal_append_formatted(_in,
                                           _buffer,
                                           _used,
                                           _capacity,
                                           _spec,
                                           (long long)_number);
    }

    // an unsigned one takes a negative value modulo 2^64, as C does
    const unsigned long long bits = (_number < 0.0)
                                  ? (unsigned long long)(long long)_number
                                  : (unsigned long long)_number;

    return d_internal_append_formatted(_in,
                                       _buffer,
                                       _used,
                                       _capacity,
                                       _spec,
                                       bits);
}

/**
 * @brief Converts a number to the unsigned that srand takes: its value modulo
 *        one past UINT_MAX, as a whole number converts, whatever its size.
 *
 * @param[in] _seed  the seed, a whole number, or an infinity or NaN.
 * @return the unsigned; 0 for an infinity and NaN.
 */
static
unsigned
d_internal_seed(
    double _seed
)
{
    const double range = (double)UINT_MAX + 1.0;
    const double rest  = fmod(_seed,
                              range);

    // fmod gives NaN for an infinity, and for NaN
    if (rest != rest)
    {
        return 0u;
    }

    return (unsigned)((rest < 0.0) ? (rest + range) : rest);
}

/**
 * @brief Converts a number to the int that a `*`'s width or precision, an exit
 *        status or an ARGC takes.
 *
 * @param[in] _number  the number.
 * @return the int; INT_MAX or -INT_MAX for a value an int cannot hold, 0 for
 *         NaN.
 *
 * A value an int cannot hold, NaN included, is clamped rather than converted,
 * which would be undefined.
 */
static
int
d_internal_star(
    double _number
)
{
    // NaN asks for no width at all
    if (_number != _number)
    {
        return 0;
    }

    // a width past an int's range is held to its ends
    if (_number >= (double)INT_MAX)
    {
        return INT_MAX;
    }

    if (_number <= (double)-INT_MAX)
    {
        return -INT_MAX;
    }

    return (int)_number;
}

/**
 * @brief Renders a printf-style format with awk's conversions.
 *
 * @note Each conversion is copied out into its own small format string and
 *       handed to snprintf, which keeps the platform's own rounding and padding
 *       rather than reimplementing them.  `*` takes its width or precision from
 *       the next argument, as in C. Arguments past the last conversion are
 *       still evaluated, in order, for what they do: `sprintf("%d", 99, ++j)`
 *       increments j in every awk.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the node whose list holds the format and its arguments.
 * @param[out]    _out   receives the rendered text.
 * @return true if the text was rendered; false otherwise.
 *
 * Long as a format is rendered a conversion at a time, each kind a few lines.
 */
static
bool
d_internal_format(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
)
{
    // a format is required
    if (_node->count == 0)
    {
        return d_internal_fail(_in,
                               "printf: no format supplied");
    }

    struct dj_awk_value* const fmt_cell = d_internal_acquire(_in);

    // abandon the rendering when the format could not be evaluated
    if ( (!fmt_cell)                  ||
         (!d_internal_eval(_in,
                           _node->list[0],
                           fmt_cell)) )
    {
        d_internal_release(_in,
                           fmt_cell);

        return false;
    }

    size_t            fmt_length = 0;
    const char* const format     = d_internal_as_text(_in,
                                                      fmt_cell,
                                                      &fmt_length);

    char*  out      = NULL;
    size_t used     = 0;
    size_t capacity = 0;
    size_t argument = 1;
    bool   ok       = true;

    for (size_t at = 0;
         ( (at < fmt_length) &&
           (ok) );
         ++at)
    {
        // anything outside a conversion is copied through unchanged, and %%
        // is one percent sign
        if ( (format[at] != '%') ||
             ( ((at + 1u) < fmt_length) &&
               (format[at + 1u] == '%') ) )
        {
            ok = d_internal_grow(_in,
                                 &out,
                                 &capacity,
                                 used + 2u);

            if (ok)
            {
                out[used++] = format[at];
            }

            // the second percent sign of %% is consumed with the first
            at += (format[at] == '%') ? 1u : 0u;

            continue;
        }

        char   spec[64]    = {0};
        size_t spec_length = 0;

        spec[spec_length++] = '%';
        at++;

        // flags, width and precision, with `*` taking an argument each; the
        // bound leaves room for one star's digits, the conversion and the
        // terminator
        while ( (at < fmt_length)                     &&
                (spec_length < (sizeof(spec) - 16u))  &&
                (strchr("-+ #0123456789.*",
                        format[at]) != NULL) )
        {
            // a star consumes an argument as its numeric value
            if (format[at] == '*')
            {
                struct dj_awk_value* const cell = d_internal_acquire(_in);

                // abandon the rendering when the width failed
                if ( (!cell)                     ||
                     (argument >= _node->count)  ||
                     (!d_internal_eval(_in,
                                       _node->list[argument++],
                                       cell)) )
                {
                    d_internal_release(_in,
                                       cell);
                    ok = d_internal_fail(_in,
                                         "printf: missing width argument");
                    break;
                }

                const int star = d_internal_star(d_awk_value_number(cell));

                d_internal_release(_in,
                                   cell);

                // a negative precision is none, as in C; a negative width is
                // the flag `-` and the width, which is how it is written
                if ( (star < 0) &&
                     (spec[spec_length - 1u] == '.') )
                {
                    spec_length--;
                }
                else
                {
                    spec_length += (size_t)snprintf(&spec[spec_length],
                                                    sizeof(spec) - spec_length,
                                                    "%d",
                                                    star);
                }
            }
            else
            {
                spec[spec_length++] = format[at];
            }

            at++;
        }

        // abandon the rendering when a width argument was missing
        if (!ok)
        {
            break;
        }

        // a format that ends inside a conversion is an error
        if (at >= fmt_length)
        {
            ok = d_internal_fail(_in,
                                 "printf: truncated conversion");
            break;
        }

        const char conversion = format[at];

        struct dj_awk_value* const cell = d_internal_acquire(_in);

        // abandon the rendering when no cell could be held for the argument
        if (!cell)
        {
            ok = d_internal_fail(_in,
                                 "out of memory");
            break;
        }

        // every conversion but %% consumes one argument; a missing one reads
        // as the uninitialised value
        if (argument < _node->count)
        {
            // abandon the rendering when the argument failed
            if (!d_internal_eval(_in,
                                 _node->list[argument++],
                                 cell))
            {
                d_internal_release(_in,
                                   cell);
                ok = false;
                break;
            }
        }

        switch (conversion)
        {
            case 'd':
            case 'i':
            case 'o':
            case 'x':
            case 'X':
            case 'u':
            {
                ok = d_internal_format_integer(_in,
                                               &out,
                                               &used,
                                               &capacity,
                                               spec,
                                               spec_length,
                                               conversion,
                                               d_awk_value_number(cell));
                break;
            }

            case 'e':
            case 'E':
            case 'f':
            case 'F':
            case 'g':
            case 'G':
            {
                spec[spec_length++] = conversion;
                spec[spec_length]   = '\0';
                ok = d_internal_append_formatted(_in,
                                                 &out,
                                                 &used,
                                                 &capacity,
                                                 spec,
                                                 d_awk_value_number(cell));
                break;
            }

            case 'c':
            {
                size_t                      length = 0;
                const char* const           text   = d_awk_value_text(cell,
                                                                      NULL,
                                                                      &length);
                const enum dj_awk_value_tag tag    = d_awk_value_tag_of(cell);

                const bool numeric = ( (tag == D_AWK_VAL_NUMBER) ||
                                       (tag == D_AWK_VAL_STRNUM) );

                // the empty string has no first character, and renders as
                // nothing, padded, rather than as a NUL byte
                if ( (!numeric) &&
                     (length == 0) )
                {
                    spec[spec_length++] = 's';
                    spec[spec_length]   = '\0';
                    ok = d_internal_append_formatted(_in,
                                                     &out,
                                                     &used,
                                                     &capacity,
                                                     spec,
                                                     "");
                    break;
                }

                // a number gives a code, and so does a numeric string, as
                // `printf "%c", $1` on "65" is "A" in every awk; any other
                // string gives its first byte
                const int byte = numeric
                               ? (int)(unsigned char)d_internal_star(
                                   d_awk_value_number(cell))
                               : (int)(unsigned char)text[0];

                spec[spec_length++] = 'c';
                spec[spec_length]   = '\0';
                ok = d_internal_append_formatted(_in,
                                                 &out,
                                                 &used,
                                                 &capacity,
                                                 spec,
                                                 byte);
                break;
            }

            default:
            {
                size_t            length = 0;
                const char* const text   = d_internal_as_text(_in,
                                                              cell,
                                                              &length);

                spec[spec_length] = '\0';
                ok = d_internal_append_text(_in,
                                            &out,
                                            &used,
                                            &capacity,
                                            spec,
                                            text,
                                            length);
                break;
            }
        }

        d_internal_release(_in,
                           cell);
    }

    // arguments no conversion consumed are evaluated for their effects
    while ( (ok) &&
            (argument < _node->count) )
    {
        struct dj_awk_value* const cell = d_internal_acquire(_in);

        ok = ( (cell)                  &&
               (d_internal_eval(_in,
                                _node->list[argument++],
                                cell)) );

        d_internal_release(_in,
                           cell);
    }

    d_internal_release(_in,
                       fmt_cell);

    // report the rendering only when every conversion succeeded
    if (ok)
    {
        ok = d_awk_value_set_string(_out,
                                    out ? out : "",
                                    used);
    }

    free(out);

    return ok;
}


//==============================================================================
// 6.  BUILTIN FUNCTIONS
//==============================================================================

/**
 * @brief Implements sub and gsub.
 *
 * @note The replacement is measured once, before the scan: its literal bytes
 *       and its unescaped `&`s, each of which expands to a whole match.  Sizing
 *       each match's output from the replacement's length alone overran the
 *       buffer as soon as a match was longer than two bytes. An empty match
 *       where the previous match ended is not a match: replacing each match of
 *       `b*` in "abc" with "-" gives "-a-c-", as in every awk, and not
 *       "-a--c-". The target is resolved to a place after the pattern and the
 *       replacement are evaluated, read, and written back, so a subscript in it
 *       is evaluated once.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the call node.
 * @param[in]     _all   true for gsub, false for sub.
 * @param[out]    _out   receives the number of substitutions made.
 * @return true if the substitution ran; false otherwise.
 *
 * Long as the pattern, the subject, the replacement's measure and each match
 * are worked through in turn.
 */
static
bool
d_internal_substitute(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    bool                  _all,
    struct dj_awk_value*  _out
)
{
    // the pattern and the replacement are both required
    if (_node->count < 2u)
    {
        return d_internal_fail(_in,
                               "sub: too few arguments");
    }

    bool                   owned = false;
    struct dj_regex* const regex = d_internal_regex_of(_in,
                                                       _node->list[0],
                                                       &owned);

    // abandon the substitution when the pattern failed
    if (!regex)
    {
        return false;
    }

    struct dj_awk_value* const repl_cell = d_internal_acquire(_in);
    struct dj_awk_value* const subject   = d_internal_acquire(_in);
    bool                       ok        = ( (repl_cell) &&
                                             (subject) );

    if (ok)
    {
        ok = d_internal_eval(_in,
                             _node->list[1],
                             repl_cell);
    }

    // the subject defaults to the whole record, which is field 0
    struct dj_internal_place place = { NULL, false, 0 };

    if ( (ok) &&
         (_node->count > 2u) )
    {
        ok = d_internal_place_of(_in,
                                 _node->list[2],
                                 &place);
    }

    if (ok)
    {
        ok = d_internal_place_read(_in,
                                   &place,
                                   subject);
    }

    size_t            repl_length = 0;
    const char* const replacement = ok
                                  ? d_internal_as_text(_in,
                                                       repl_cell,
                                                       &repl_length)
                                  : "";
    size_t            text_length = 0;
    const char* const text        = ok
                                  ? d_awk_value_text(
                                        subject,
                                        d_internal_special(_in,
                                                           "CONVFMT",
                                                           "%.6g"),
                                        &text_length)
                                  : "";

    size_t literals = 0;
    size_t matches  = 0;

    // measure the replacement: what it copies, and how often it copies a match
    for (size_t at = 0; at < repl_length; ++at)
    {
        // an escaped `&` or backslash is one literal byte
        if ( (replacement[at] == '\\')  &&
             ((at + 1u) < repl_length)  &&
             ( (replacement[at + 1u] == '&') ||
               (replacement[at + 1u] == '\\') ) )
        {
            ++at;
            literals++;
        }
        else if (replacement[at] == '&')
        {
            matches++;
        }
        else
        {
            literals++;
        }
    }

    char*  out         = NULL;
    size_t used        = 0;
    size_t capacity    = 0;
    size_t from        = 0;
    long   made        = 0;
    bool   after_match = false;

    // each match is replaced, with `&` standing for the matched text
    while (ok)
    {
        struct dj_regex_match match = { 0, 0 };

        // no further match leaves the remainder to be copied
        if (!d_regex_search(regex,
                            text,
                            text_length,
                            from,
                            &match))
        {
            break;
        }

        // the text before the match, the replacement, and the byte an empty
        // match carries across
        const size_t piece = (match.start - from)       +
                             literals                   +
                             (matches * match.length)   +
                             1u;

        // abandon the substitution when the output could not grow
        if (!d_internal_grow(_in,
                             &out,
                             &capacity,
                             used + piece + 1u))
        {
            ok = false;
            break;
        }

        memcpy(&out[used],
               &text[from],
               match.start - from);
        used += match.start - from;

        // an empty match where the last one ended is no match at all
        if ( (match.length == 0)    &&
             (match.start == from)  &&
             (after_match) )
        {
            // the byte there is carried across, and the scan moves past it
            if (match.start < text_length)
            {
                out[used++] = text[match.start];
            }

            from        = match.start + 1u;
            after_match = false;

            // a scan past the end is complete
            if (from > text_length)
            {
                break;
            }

            continue;
        }

        // the replacement expands `&` and honours a backslash before it
        for (size_t at = 0; at < repl_length; ++at)
        {
            if ( (replacement[at] == '\\')  &&
                 ((at + 1u) < repl_length)  &&
                 ( (replacement[at + 1u] == '&') ||
                   (replacement[at + 1u] == '\\') ) )
            {
                out[used++] = replacement[++at];
            }
            else if (replacement[at] == '&')
            {
                memcpy(&out[used],
                       &text[match.start],
                       match.length);
                used += match.length;
            }
            else
            {
                out[used++] = replacement[at];
            }
        }

        made++;

        // an empty match must advance the scan or it would not terminate
        if (match.length == 0)
        {
            // the byte at the empty match is carried across unchanged
            if (match.start < text_length)
            {
                out[used++] = text[match.start];
            }

            from        = match.start + 1u;
            after_match = false;
        }
        else
        {
            from        = match.start + match.length;
            after_match = true;
        }

        // one substitution is all sub performs
        if (!_all)
        {
            break;
        }

        // a scan past the end is complete
        if (from > text_length)
        {
            break;
        }
    }

    // the tail after the last match is copied through
    if ( (ok) &&
         (made > 0) )
    {
        const size_t tail = (from <= text_length) ? (text_length - from) : 0u;

        ok = d_internal_grow(_in,
                             &out,
                             &capacity,
                             used + tail + 1u);

        if (ok)
        {
            memcpy(&out[used],
                   &text[from],
                   tail);
            used += tail;

            struct dj_awk_value* const result = d_internal_acquire(_in);

            ok = ( (result)                       &&
                   (d_awk_value_set_string(result,
                                           out,
                                           used)) );

            // the result is written back to the place the subject came from
            if (ok)
            {
                ok = d_internal_place_write(_in,
                                            &place,
                                            result);
            }

            d_internal_release(_in,
                               result);
        }
    }

    d_awk_value_set_number(_out,
                           (double)made);

    free(out);
    d_internal_release(_in,
                       repl_cell);
    d_internal_release(_in,
                       subject);

    // a dynamic pattern belongs to this call alone
    if (owned)
    {
        d_regex_free(regex);
    }

    return ok;
}

// dj_internal_split_target
//   struct: the array a split is filling, and the index its next piece takes.
struct dj_internal_split_target
{
    struct dj_awk_array* array;
    size_t               index;
};

/**
 * @brief Appends one piece to the array a split is filling.
 *
 * @param[in]     _in      the interpreter.
 * @param[in,out] _user    the array and the running index.
 * @param[in]     _text    the piece bytes.
 * @param[in]     _length  the number of bytes.
 * @return true if the element was stored; false otherwise.
 */
static
bool
d_internal_split_sink(
    struct dj_awk_interp* _in,
    void*                 _user,
    const char*           _text,
    size_t                _length
)
{
    struct dj_internal_split_target* const target = _user;

    char      key[32] = {0};
    const int written = snprintf(key,
                                 sizeof(key),
                                 "%zu",
                                 ++target->index);

    struct dj_awk_value* const cell = d_awk_array_lookup(target->array,
                                                         key,
                                                         (size_t)written);

    // abandon the split when the element could not be created
    if (!cell)
    {
        return d_internal_fail(_in,
                               "out of memory");
    }

    // a split piece is input-derived, so the numeric string rule applies
    return d_awk_value_set_input(cell,
                                 _text,
                                 _length)
         ? true
         : d_internal_fail(_in,
                           "out of memory");
}

/**
 * @brief Evaluates a call to a builtin function.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the call node.
 * @param[out]    _out   receives the result.
 * @return true if the call succeeded; false otherwise.
 *
 * Long as each builtin awk has is run here, a few lines each.
 */
static
bool
d_internal_builtin(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
)
{
    const char* const name = _node->text;

    // the substitutions write back through their subject
    if ( (strcmp(name,
                 "sub") == 0)  ||
         (strcmp(name,
                 "gsub") == 0) )
    {
        return d_internal_substitute(_in,
                                     _node,
                                     (strcmp(name,
                                             "gsub") == 0),
                                     _out);
    }

    // split fills an array, so its second argument is not an ordinary value
    if (strcmp(name,
               "split") == 0)
    {
        // the text and the array are both required
        if (_node->count < 2u)
        {
            return d_internal_fail(_in,
                                   "split: too few arguments");
        }

        struct dj_awk_value* const text_cell = d_internal_acquire(_in);
        struct dj_awk_value* const sep_cell  = d_internal_acquire(_in);
        bool                       ok        = ( (text_cell) &&
                                                 (sep_cell) );

        if (ok)
        {
            ok = d_internal_eval(_in,
                                 _node->list[0],
                                 text_cell);
        }

        // the separator's text is borrowed from FS, the pattern or the
        // argument's cell, each of which outlives the split
        const char* separator  = d_internal_special(_in,
                                                    "FS",
                                                    " ");
        char        grouped[4] = {0};

        // a third argument overrides FS for this call only
        if ( (ok)                &&
             (_node->count > 2u) )
        {
            // a literal pattern is used as its own text
            if (_node->list[2]->kind == D_AWK_N_REGEX)
            {
                separator = _node->list[2]->text;

                // a one-byte pattern is grouped, since a one-byte separator
                // is otherwise taken literally and " " as the default: the
                // pattern / / splits at every space, and /./ at every byte
                if ( (separator[0] != '\0') &&
                     (separator[1] == '\0') )
                {
                    grouped[0] = '(';
                    grouped[1] = separator[0];
                    grouped[2] = ')';
                    grouped[3] = '\0';
                    separator  = grouped;
                }
            }
            else
            {
                ok        = d_internal_eval(_in,
                                            _node->list[2],
                                            sep_cell);
                separator = d_internal_as_text(_in,
                                               sep_cell,
                                               NULL);
            }
        }

        struct dj_internal_split_target target = { NULL, 0 };

        if (ok)
        {
            target.array = d_internal_array(_in,
                                            _node->list[1]->text);
            ok           = (target.array != NULL);
        }

        if (ok)
        {
            size_t            length = 0;
            const char* const text   = d_internal_as_text(_in,
                                                          text_cell,
                                                          &length);

            d_awk_array_clear(target.array);
            ok = d_internal_split_into(_in,
                                       text,
                                       length,
                                       separator,
                                       d_internal_split_sink,
                                       &target);
        }

        d_awk_value_set_number(_out,
                               (double)target.index);
        d_internal_release(_in,
                           text_cell);
        d_internal_release(_in,
                           sep_cell);

        return ok;
    }

    // match sets RSTART and RLENGTH as well as returning the offset
    if (strcmp(name,
               "match") == 0)
    {
        // the subject and the pattern are both required
        if (_node->count < 2u)
        {
            return d_internal_fail(_in,
                                   "match: too few arguments");
        }

        struct dj_awk_value* const subject = d_internal_acquire(_in);
        bool                       ok      = (subject != NULL);

        if (ok)
        {
            ok = d_internal_eval(_in,
                                 _node->list[0],
                                 subject);
        }

        bool                   owned = false;
        struct dj_regex* const regex = ok
                                     ? d_internal_regex_of(_in,
                                                           _node->list[1],
                                                           &owned)
                                     : NULL;

        if (regex)
        {
            size_t                length = 0;
            const char* const     text   = d_internal_as_text(_in,
                                                              subject,
                                                              &length);
            struct dj_regex_match match  = { 0, 0 };
            const bool            found  = d_regex_search(regex,
                                                          text,
                                                          length,
                                                          0,
                                                          &match);

            d_awk_value_set_number(_out,
                                   found ? (double)(match.start + 1u) : 0.0);
            d_awk_value_set_number(d_internal_cell(_in,
                                                   "RSTART"),
                                   found ? (double)(match.start + 1u) : 0.0);
            d_awk_value_set_number(d_internal_cell(_in,
                                                   "RLENGTH"),
                                   found ? (double)match.length : -1.0);

            // a dynamic pattern belongs to this call alone
            if (owned)
            {
                d_regex_free(regex);
            }
        }
        else
        {
            ok = false;
        }

        d_internal_release(_in,
                           subject);

        return ok;
    }

    // sprintf shares the whole of printf's rendering
    if (strcmp(name,
               "sprintf") == 0)
    {
        return d_internal_format(_in,
                                 _node,
                                 _out);
    }

    // length with no argument measures the record, not a value
    if ( (strcmp(name,
                 "length") == 0) &&
         (_node->count == 0) )
    {
        // abandon the call when the record could not be rebuilt
        if (!d_internal_ensure_record(_in))
        {
            return false;
        }

        d_awk_value_set_number(_out,
                               (double)_in->record_length);

        return true;
    }

    // length of a bare name that denotes an array counts its elements
    if ( (strcmp(name,
                 "length") == 0)  &&
         (_node->count == 1u)     &&
         (_node->list[0]->kind == D_AWK_N_VAR) )
    {
        size_t                    at    = 0;
        struct dj_internal_frame* frame = d_internal_local(_in,
                                                           _node->list[0]->text,
                                                           &at);

        struct dj_awk_value* cell = frame
                                  ? NULL
                                  : d_awk_array_find(_in->globals,
                                                     _node->list[0]->text,
                                                     strlen(
                                                         _node->list[0]->text));

        // only a name already holding an array is counted
        if ( (frame)             &&
             (frame->arrays[at]) )
        {
            d_awk_value_set_number(_out,
                                   (double)d_awk_array_count(
                                       frame->arrays[at]));

            return true;
        }

        if ( (cell)                                        &&
             (d_awk_value_tag_of(cell) == D_AWK_VAL_ARRAY) )
        {
            d_awk_value_set_number(_out,
                                   (double)d_awk_array_count(
                                       d_awk_value_array_of(cell)));

            return true;
        }
    }

    // every remaining builtin takes ordinary values
    struct dj_awk_value* args[4] = { NULL, NULL, NULL, NULL };
    const size_t         count   = (_node->count < 4u) ? _node->count : 4u;
    bool                 ok      = true;

    for (size_t at = 0;
         ( (at < count) &&
           (ok) );
         ++at)
    {
        args[at] = d_internal_acquire(_in);
        ok       = ( (args[at])                  &&
                     (d_internal_eval(_in,
                                      _node->list[at],
                                      args[at])) );
    }

    // abandon the call when an argument failed
    if (!ok)
    {
        for (size_t at = 0; at < count; ++at)
        {
            d_internal_release(_in,
                               args[at]);
        }

        return false;
    }

    const double first  = (count > 0) ? d_awk_value_number(args[0]) : 0.0;
    const double second = (count > 1u) ? d_awk_value_number(args[1]) : 0.0;

    if (strcmp(name,
               "length") == 0)
    {
        size_t length = 0;

        (void)d_awk_value_text(args[0],
                               d_internal_special(_in,
                                                  "CONVFMT",
                                                  "%.6g"),
                               &length);
        d_awk_value_set_number(_out,
                               (double)length);
    }
    else if (strcmp(name,
                    "substr") == 0)
    {
        size_t            length = 0;
        const char* const text   =
            d_awk_value_text(args[0],
                             d_internal_special(_in,
                                                "CONVFMT",
                                                "%.6g"),
                             &length);

        double start = (count > 1u) ? second : 1.0;
        double wide  = (count > 2u) ? d_awk_value_number(args[2]) : 0.0;

        // whole numbers, and a start before the text, or one that is no
        // number, the first character's: the length is counted from there. By
        // POSIX's wording it is counted from the start as given, so that the
        // result is shorter
        if (D_INTERNAL_SUBSTR_WHOLE)
        {
            start = (start >= 1.0) ? floor(start) : 1.0;
            wide  = floor(wide);
        }

        double from = start;

        // an omitted length runs to the end of the string, which is not the
        // same as a length of len+1 once the start is negative
        double to = (count > 2u) ? (start + wide) : ((double)length + 1.0);

        // clamp both ends into the string rather than indexing outside it;
        // a start that is no number is the first character's
        if (!(from >= 1.0))
        {
            from = 1.0;
        }

        if (from > ((double)length + 1.0))
        {
            from = (double)length + 1.0;
        }

        if (to > ((double)length + 1.0))
        {
            to = (double)length + 1.0;
        }

        const size_t begin = (size_t)from;
        const size_t end   = (to > from) ? (size_t)to : begin;

        (void)d_awk_value_set_string(_out,
                                     &text[begin - 1u],
                                     end - begin);
    }
    else if (strcmp(name,
                    "index") == 0)
    {
        size_t            hay_length = 0;
        size_t            pin_length = 0;
        const char* const hay        = d_internal_as_text(_in,
                                                          args[0],
                                                          &hay_length);
        const char* const pin        = d_internal_as_text(_in,
                                                          args[1],
                                                          &pin_length);
        double            found      = 0.0;

        // an empty needle is found at the first position
        for (size_t at = 0;
             ( (pin_length <= hay_length)      &&
               (at + pin_length <= hay_length) );
             ++at)
        {
            if (memcmp(&hay[at],
                       pin,
                       pin_length) == 0)
            {
                found = (double)(at + 1u);
                break;
            }
        }

        d_awk_value_set_number(_out,
                               found);
    }
    else if (strcmp(name,
                    "toupper") == 0)
    {
        size_t            length = 0;
        const char* const text   = d_internal_as_text(_in,
                                                      args[0],
                                                      &length);
        char*             copy   = malloc(length + 1u);

        ok = (copy != NULL);

        if (ok)
        {
            for (size_t at = 0; at < length; ++at)
            {
                copy[at] = ( (text[at] >= 'a') &&
                             (text[at] <= 'z') )
                         ? (char)(text[at] - 'a' + 'A')
                         : text[at];
            }

            ok = d_awk_value_set_string(_out,
                                        copy,
                                        length);
            free(copy);
        }
    }
    else if (strcmp(name,
                    "tolower") == 0)
    {
        size_t            length = 0;
        const char* const text   = d_internal_as_text(_in,
                                                      args[0],
                                                      &length);
        char*             copy   = malloc(length + 1u);

        ok = (copy != NULL);

        if (ok)
        {
            for (size_t at = 0; at < length; ++at)
            {
                copy[at] = ( (text[at] >= 'A') &&
                             (text[at] <= 'Z') )
                         ? (char)(text[at] - 'A' + 'a')
                         : text[at];
            }

            ok = d_awk_value_set_string(_out,
                                        copy,
                                        length);
            free(copy);
        }
    }
    else if (strcmp(name,
                    "int") == 0)
    {
        d_awk_value_set_number(_out,
                               (first < 0.0) ? ceil(first) : floor(first));
    }
    else if (strcmp(name,
                    "sqrt") == 0)
    {
        d_awk_value_set_number(_out,
                               sqrt(first));
    }
    else if (strcmp(name,
                    "exp") == 0)
    {
        d_awk_value_set_number(_out,
                               exp(first));
    }
    else if (strcmp(name,
                    "log") == 0)
    {
        d_awk_value_set_number(_out,
                               log(first));
    }
    else if (strcmp(name,
                    "sin") == 0)
    {
        d_awk_value_set_number(_out,
                               sin(first));
    }
    else if (strcmp(name,
                    "cos") == 0)
    {
        d_awk_value_set_number(_out,
                               cos(first));
    }
    else if (strcmp(name,
                    "atan2") == 0)
    {
        d_awk_value_set_number(_out,
                               atan2(first,
                                     second));
    }
    else if (strcmp(name,
                    "rand") == 0)
    {
        d_awk_value_set_number(_out,
                               (double)rand() / ((double)RAND_MAX + 1.0));
    }
    else if (strcmp(name,
                    "srand") == 0)
    {
        const double previous = _in->seed;

        // no seed is the time of day, so each run differs
        _in->seed = (count > 0) ? trunc(first) : (double)time(NULL);
        srand(d_internal_seed(_in->seed));

        // POSIX returns the PREVIOUS seed, which is easy to get wrong
        d_awk_value_set_number(_out,
                               previous);
    }
    else if (strcmp(name,
                    "close") == 0)
    {
        d_awk_value_set_number(
            _out,
            (double)d_internal_stream_close(_in,
                                            d_internal_as_text(_in,
                                                               args[0],
                                                               NULL)));
    }
    else if (strcmp(name,
                    "fflush") == 0)
    {
        d_awk_value_set_number(
            _out,
            (double)d_internal_stream_flush(
                _in,
                (count > 0) ? d_internal_as_text(_in,
                                                 args[0],
                                                 NULL) : NULL));
    }
    else if (strcmp(name,
                    "system") == 0)
    {
        // every buffer is flushed first, so the child's output interleaves
        // with ours in the order a reader would expect
        (void)fflush(stdout);
        (void)fflush(stderr);

        const int status = system(d_internal_as_text(_in,
                                                     args[0],
                                                     NULL));
        const int signal = status & 0x7F;

        // a command that a signal ended gives 256 and the signal, as in
        // gawk, mawk and the one true awk, and not the 0 of a success
        d_awk_value_set_number(_out,
                               (status < 0)
                               ? -1.0
                               : ( (signal != 0)
                                   ? (double)(256 + signal)
                                   : (double)((status >> 8) & 0xFF) ));
    }
    else
    {
        ok = d_internal_fail(_in,
                             "unsupported builtin");
    }

    for (size_t at = 0; at < count; ++at)
    {
        d_internal_release(_in,
                           args[at]);
    }

    return ok;
}


//==============================================================================
// 7.  USER FUNCTIONS
//==============================================================================

/**
 * @brief Calls the host function a name denotes, when an extension added one; a
 *        call to a name nothing defines is a runtime error, naming it.
 *
 * @note The arguments are evaluated in order, as a user function's are, and
 *       handed over by value.  The count is checked here, so an implementation
 *       indexes its arguments without checking it.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the call node.
 * @param[out]    _out   receives the result.
 * @return true if the call completed; false otherwise, with the error raised.
 *
 * Long as the function is found, its arity checked, its arguments evaluated and
 * its result taken, each a few lines.
 */
static
bool
d_internal_call_host(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
)
{
    const struct dj_awk_host_function* function = NULL;
    void*                              user     = NULL;

    for (size_t at = 0; at < _in->host_count; ++at)
    {
        // the first function of the name is the one called
        if (strcmp(_in->hosts[at].function->name,
                   _node->text) == 0)
        {
            function = _in->hosts[at].function;
            user     = _in->hosts[at].user;
            break;
        }
    }

    // a name no extension defines either is a call to nothing
    if (!function)
    {
        return d_internal_fail_about(_in,
                                     "call to an undefined function",
                                     _node->text);
    }

    // a call outside the function's arity is refused by name
    if ( (_node->count < function->least) ||
         (_node->count > function->most) )
    {
        char message[96] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "%s called with %s arguments",
                       function->name,
                       (_node->count < function->least) ? "too few"
                                                        : "too many");

        return d_internal_fail(_in,
                               message);
    }

    struct dj_awk_value* args[16] = {0};
    bool                 ok       = (_node->count <= 16u);
    size_t               taken    = 0;

    // more arguments than are held here is a host function no one can write
    if (!ok)
    {
        return d_internal_fail_about(_in,
                                     "more than 16 arguments to",
                                     function->name);
    }

    // each argument is evaluated, in order, into a cell of its own
    for (;
         ( (ok)                   &&
           (taken < _node->count) );
         ++taken)
    {
        args[taken] = d_internal_acquire(_in);
        ok          = ( (args[taken])                  &&
                        (d_internal_eval(_in,
                                         _node->list[taken],
                                         args[taken])) );
    }

    char problem[200] = {0};

    problem[0] = '\0';
    d_awk_value_set_uninit(_out);

    // the function runs only on arguments that all evaluated
    if (ok)
    {
        ok = function->call(user,
                            args,
                            _node->count,
                            _out,
                            problem,
                            sizeof(problem));

        // a failure the function did not explain is still named
        if (!ok)
        {
            (void)d_internal_fail_about(_in,
                                        function->name,
                                        (problem[0] != '\0') ? problem
                                                              : "failed");
        }
    }

    for (size_t at = 0; at < taken; ++at)
    {
        d_internal_release(_in,
                           args[at]);
    }

    return ok;
}

#ifdef UINTPTR_MAX
/**
 * @brief Tells whether this run has used more stack than its budget.
 *
 * @param[in] _in  the interpreter.
 * @return true when the run has used more than its stack budget; false
 *         otherwise, and when the run set no marker.
 *
 * The distance from the marker set when the run began to a local of this
 * call is how much stack the run has consumed, whichever way the stack
 * grows.
 */
static
bool
d_internal_stack_spent(
    const struct dj_awk_interp* _in
)
{
    volatile char   marker = 0;
    const uintptr_t here   = (uintptr_t)&marker;
    const uintptr_t used   = (here < _in->stack_base)
                           ? (_in->stack_base - here)
                           : (here - _in->stack_base);

    return ( (_in->stack_base != 0)     &&
             (used > _in->stack_budget) );
}

#else

/**
 * @brief Tells whether this run has used more stack than its budget: never,
 *        where the platform has no uintptr_t to measure the stack with; the
 *        call count alone then bounds it.
 *
 * @param[in] _in  the interpreter.
 * @return false.
 */
static
bool
d_internal_stack_spent(
    const struct dj_awk_interp* _in
)
{
    (void)_in;

    return false;
}

#endif  // UINTPTR_MAX

/**
 * @brief Calls a user-defined function.
 *
 * @note Scalars pass by value and arrays by reference, which is awk's rule and
 *       the only place an array crosses a frame boundary.  A parameter past
 *       those the caller supplied is an uninitialised local, which is how awk
 *       declares locals at all.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the call node.
 * @param[out]    _out   receives the return value.
 * @return true if the call completed; false otherwise.
 *
 * Long as a call's host function, its recursion and stack checks, its arguments
 * and its frame are each a step.
 */
static
bool
d_internal_call(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
)
{
    struct dj_awk_function* target = NULL;

    for (size_t at = 0; at < _in->program->function_count; ++at)
    {
        if (strcmp(_in->program->functions[at].name,
                   _node->text) == 0)
        {
            target = &_in->program->functions[at];
            break;
        }
    }

    // a name the program does not define may be a host function's
    if (!target)
    {
        return d_internal_call_host(_in,
                                    _node,
                                    _out);
    }

    // a runaway recursion is reported rather than exhausting the stack
    if (_in->frame_count >= _in->call_depth_limit)
    {
        return d_internal_fail(_in,
                               "function call nesting too deep "
                               "(setting interp.call-depth)");
    }

    // the count alone does not bound the stack: measure it
    if (d_internal_stack_spent(_in))
    {
        return d_internal_fail(_in,
                               "function call nesting would exhaust "
                               "the stack (setting "
                               "interp.stack-budget)");
    }

    // grow the frame stack when it is full
    if (_in->frame_count == _in->frame_capacity)
    {
        const size_t capacity = (_in->frame_capacity == 0)
                              ? 16u
                              : (_in->frame_capacity * 2u);

        struct dj_internal_frame* grown = realloc(_in->frames,
                                                  capacity * sizeof(*grown));

        // abandon the call when the stack could not grow
        if (!grown)
        {
            return d_internal_fail(_in,
                                   "out of memory");
        }

        _in->frames         = grown;
        _in->frame_capacity = capacity;
    }

    const size_t count = target->param_count;

    struct dj_internal_frame frame = {0};

    memset(&frame,
           0,
           sizeof(frame));
    frame.names      = target->params;
    frame.count      = count;
    frame.cells      = calloc(count ? count : 1u,
                              sizeof(*frame.cells));
    frame.arrays     = calloc(count ? count : 1u,
                              sizeof(*frame.arrays));
    frame.owns_array = calloc(count ? count : 1u,
                              sizeof(*frame.owns_array));

    // abandon the call when the frame could not be held
    if ( (!frame.cells)   ||
         (!frame.arrays)  ||
         (!frame.owns_array) )
    {
        free(frame.cells);
        free(frame.arrays);
        free(frame.owns_array);

        return d_internal_fail(_in,
                               "out of memory");
    }

    bool ok = true;

    // arguments bind in the caller's scope, before the frame is pushed
    for (size_t at = 0;
         ( (at < count) &&
           (ok) );
         ++at)
    {
        // a parameter past the supplied arguments is an empty local
        if (at >= _node->count)
        {
            continue;
        }

        struct dj_awk_node* const argument = _node->list[at];

        // A bare name may be an array, and awk does not say which until the
        // callee uses it.  A name already holding an array binds by
        // reference; a name holding nothing yet binds BOTH ways, so the slot
        // stays untyped and whichever the callee does is right.  Only a name
        // already holding a scalar is passed purely by value - and NF, which
        // holds nothing because it is computed, and is a number all the same.
        if ( (argument->kind == D_AWK_N_VAR) &&
             (strcmp(argument->text,
                     "NF") != 0) )
        {
            size_t                    outer_at = 0;
            struct dj_internal_frame* outer    =
                d_internal_local(_in,
                                 argument->text,
                                 &outer_at);

            if ( (outer)                   &&
                 (outer->arrays[outer_at]) )
            {
                frame.arrays[at] = outer->arrays[outer_at];
                continue;
            }

            struct dj_awk_value* const existing =
                outer ? outer->cells[outer_at]
                      : d_awk_array_find(_in->globals,
                                         argument->text,
                                         strlen(argument->text));

            if ( (existing) &&
                 (d_awk_value_tag_of(existing) == D_AWK_VAL_ARRAY) )
            {
                frame.arrays[at] = d_awk_value_array_of(existing);
                continue;
            }

            // a name that holds nothing yet could still become an array
            if ( (!existing) ||
                 (d_awk_value_tag_of(existing) == D_AWK_VAL_UNINIT) )
            {
                frame.arrays[at] = d_internal_array(_in,
                                                    argument->text);
                frame.cells[at]  = d_awk_value_new();
                ok               = ( (frame.arrays[at] != NULL) &&
                                     (frame.cells[at] != NULL) );
                continue;
            }
        }

        frame.cells[at] = d_awk_value_new();
        ok              = ( (frame.cells[at] != NULL)          &&
                            (d_internal_eval(_in,
                                             argument,
                                             frame.cells[at])) );
    }

    // the frame becomes visible only once every argument has been evaluated
    if (ok)
    {
        _in->frames[_in->frame_count++] = frame;

        ok = d_internal_exec(_in,
                             target->body);

        // an exit within the call abandons the expression that made it, and
        // the statement that holds it, as far as the rule: nothing after it
        // runs, and an `exit f()` keeps the status the call's exit set
        if (_in->flow == D_INTERNAL_FLOW_EXIT)
        {
            ok = false;
        }

        // a return unwinds only as far as this call
        if (_in->flow == D_INTERNAL_FLOW_RETURN)
        {
            _in->flow = D_INTERNAL_FLOW_NONE;

            // the returned value is copied out before the frame dies
            if (_in->retval)
            {
                ok = ( (d_awk_value_copy(_out,
                                         _in->retval)) &&
                       (ok) );
                d_internal_release(_in,
                                   _in->retval);
                _in->retval = NULL;
            }
        }

        _in->frame_count--;
    }

    for (size_t at = 0; at < count; ++at)
    {
        d_awk_value_free(frame.cells[at]);

        // only an array the frame created is the frame's to destroy
        if (frame.owns_array[at])
        {
            d_awk_array_free(frame.arrays[at]);
        }
    }

    free(frame.cells);
    free(frame.arrays);
    free(frame.owns_array);

    return ok;
}


//==============================================================================
// 8.  EVALUATION
//==============================================================================

/*
d_internal_eval
  One case a node kind; a value that is not the result is released before the
case returns.
  Long as awk has kinds of expression: each is a few lines, and splitting the
switch would scatter one table.
  Nested eight deep where division tests for zero: inside the dispatch on the
node's kind, the binary case's two dispatches on the operator, each case its
own block.
*/
static
bool
d_internal_eval(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
)
{
    // an error already raised stops further evaluation
    if (_in->flow == D_INTERNAL_FLOW_ERROR)
    {
        return false;
    }

    switch (_node->kind)
    {
        case D_AWK_N_NUMBER:
        {
            d_awk_value_set_number(_out,
                                   _node->number);

            return true;
        }

        case D_AWK_N_STRING:
        {
            // a program literal is never a numeric string
            return d_awk_value_set_string(_out,
                                          _node->text,
                                          _node->length)
                 ? true
                 : d_internal_fail(_in,
                                   "out of memory");
        }

        case D_AWK_N_REGEX:
        {
            // a bare pattern is a match against the whole record
            if (!d_internal_ensure_record(_in))
            {
                return false;
            }

            d_awk_value_set_number(_out,
                                   d_regex_test(_node->regex,
                                                _in->record,
                                                _in->record_length)
                                 ? 1.0
                                 : 0.0);

            return true;
        }

        case D_AWK_N_VAR:
        {
            // NF is computed from the fields rather than stored
            if (strcmp(_node->text,
                       "NF") == 0)
            {
                d_awk_value_set_number(_out,
                                       (double)d_internal_field_count(_in));

                return true;
            }

            struct dj_awk_value* const cell = d_internal_cell(_in,
                                                              _node->text);

            // an unset variable reads as uninitialised, not as an error
            if (!cell)
            {
                d_awk_value_set_uninit(_out);

                return true;
            }

            return d_awk_value_copy(_out,
                                    cell)
                 ? true
                 : d_internal_fail(_in,
                                   "out of memory");
        }

        case D_AWK_N_FIELD:
        {
            size_t at = 0;

            // abandon the read when the number names no field
            if (!d_internal_field_number(_in,
                                         _node->a,
                                         &at))
            {
                return false;
            }

            return d_internal_field_value(_in,
                                          at,
                                          _out);
        }

        case D_AWK_N_INDEX:
        {
            char*  key    = NULL;
            size_t length = 0;

            // abandon the read when the subscript could not be built
            if (!d_internal_subscript(_in,
                                      _node,
                                      &key,
                                      &length))
            {
                return false;
            }

            struct dj_awk_array* const array = d_internal_array(_in,
                                                                _node->a->text);

            // referencing a subscript CREATES the element, as awk specifies
            struct dj_awk_value* const cell = array
                                            ? d_awk_array_lookup(array,
                                                                 key,
                                                                 length)
                                            : NULL;

            free(key);

            // abandon the read when the element could not be created
            if (!cell)
            {
                return d_internal_fail(_in,
                                       "out of memory");
            }

            return d_awk_value_copy(_out,
                                    cell)
                 ? true
                 : d_internal_fail(_in,
                                   "out of memory");
        }

        case D_AWK_N_IN:
        {
            char*  key    = NULL;
            size_t length = 0;

            // abandon the test when the subscript could not be built
            if (!d_internal_subscript(_in,
                                      _node,
                                      &key,
                                      &length))
            {
                return false;
            }

            struct dj_awk_array* const array = d_internal_array(_in,
                                                                _node->b->text);

            // membership must NOT create the element, unlike a reference
            const bool present = ( (array)                            &&
                                   (d_awk_array_find(array,
                                                     key,
                                                     length) != NULL) );

            free(key);
            d_awk_value_set_number(_out,
                                   present ? 1.0 : 0.0);

            return true;
        }

        case D_AWK_N_ASSIGN:
        {
            struct dj_awk_value* const value = d_internal_acquire(_in);
            struct dj_internal_place   place = {0};

            // abandon the assignment when the value could not be evaluated or
            // the target resolved; the target is resolved once, after the
            // value, and nothing runs between its read and its write
            if ( (!value)                   ||
                 (!d_internal_eval(_in,
                                   _node->b,
                                   value))  ||
                 (!d_internal_place_of(_in,
                                       _node->a,
                                       &place)) )
            {
                d_internal_release(_in,
                                   value);

                return false;
            }

            // a compound assignment folds the old value into the new one
            if (_node->op != D_AWK_TOK_ASSIGN)
            {
                struct dj_awk_value* const old = d_internal_acquire(_in);

                // abandon the assignment when the target could not be read
                if ( (!old)                        ||
                     (!d_internal_place_read(_in,
                                             &place,
                                             old)) )
                {
                    d_internal_release(_in,
                                       value);
                    d_internal_release(_in,
                                       old);

                    return false;
                }

                const double left   = d_awk_value_number(old);
                const double right  = d_awk_value_number(value);
                double       result = 0.0;

                switch (_node->op)
                {
                    case D_AWK_TOK_ADD_ASSIGN: result = left + right;  break;
                    case D_AWK_TOK_SUB_ASSIGN: result = left - right;  break;
                    case D_AWK_TOK_MUL_ASSIGN: result = left * right;  break;
                    case D_AWK_TOK_POW_ASSIGN: result = pow(left,
                                                            right); break;

                    case D_AWK_TOK_DIV_ASSIGN:
                    {
                        // division by zero is a runtime error in awk
                        if (right == 0.0)
                        {
                            d_internal_release(_in,
                                               value);
                            d_internal_release(_in,
                                               old);

                            return d_internal_fail(_in,
                                                   "division by zero");
                        }

                        result = left / right;
                        break;
                    }

                    default:
                    {
                        // the remainder shares division's zero check
                        if (right == 0.0)
                        {
                            d_internal_release(_in,
                                               value);
                            d_internal_release(_in,
                                               old);

                            return d_internal_fail(_in,
                                                   "division by zero in %");
                        }

                        result = fmod(left,
                                      right);
                        break;
                    }
                }

                d_awk_value_set_number(value,
                                       result);
                d_internal_release(_in,
                                   old);
            }

            const bool ok = ( (d_internal_place_write(_in,
                                                      &place,
                                                      value)) &&
                              (d_awk_value_copy(_out,
                                                value)) );

            d_internal_release(_in,
                               value);

            return ok;
        }

        case D_AWK_N_TERNARY:
        {
            return d_internal_truth(_in,
                                    _node->a)
                 ? d_internal_eval(_in,
                                   _node->b,
                                   _out)
                 : d_internal_eval(_in,
                                   _node->c,
                                   _out);
        }

        case D_AWK_N_CONCAT:
        {
            struct dj_awk_value* const left  = d_internal_acquire(_in);
            struct dj_awk_value* const right = d_internal_acquire(_in);
            bool                       ok    = ( (left)  &&
                                                 (right) );

            if (ok)
            {
                ok = ( (d_internal_eval(_in,
                                        _node->a,
                                        left))  &&
                       (d_internal_eval(_in,
                                        _node->b,
                                        right)) );
            }

            if (ok)
            {
                const char* const convfmt      = d_internal_special(_in,
                                                                    "CONVFMT",
                                                                    "%.6g");
                size_t            left_length  = 0;
                size_t            right_length = 0;
                const char* const left_text    = d_awk_value_text(left,
                                                                  convfmt,
                                                                  &left_length);

                char* joined = malloc(left_length + 1u);

                ok = (joined != NULL);

                if (ok)
                {
                    memcpy(joined,
                           left_text,
                           left_length);

                    const char* const right_text =
                        d_awk_value_text(right,
                                         convfmt,
                                         &right_length);

                    char* grown = realloc(joined,
                                          left_length + right_length + 1u);

                    ok = (grown != NULL);

                    if (ok)
                    {
                        joined = grown;
                        memcpy(&joined[left_length],
                               right_text,
                               right_length);
                        ok = d_awk_value_set_string(_out,
                                                    joined,
                                                    left_length +
                                                    right_length);
                    }
                }

                free(joined);
            }

            d_internal_release(_in,
                               left);
            d_internal_release(_in,
                               right);

            return ok ? true : d_internal_fail(_in,
                                               "out of memory");
        }

        case D_AWK_N_MATCH:
        {
            struct dj_awk_value* const subject = d_internal_acquire(_in);
            bool                       ok      = (subject != NULL);

            if (ok)
            {
                ok = d_internal_eval(_in,
                                     _node->a,
                                     subject);
            }

            bool                   owned = false;
            struct dj_regex* const regex = ok
                                         ? d_internal_regex_of(_in,
                                                               _node->b,
                                                               &owned)
                                         : NULL;

            if (regex)
            {
                size_t            length = 0;
                const char* const text   =
                    d_awk_value_text(subject,
                                     d_internal_special(_in,
                                                        "CONVFMT",
                                                        "%.6g"),
                                     &length);
                const bool        hit    = d_regex_test(regex,
                                                        text,
                                                        length);

                d_awk_value_set_number(
                    _out,
                    ((_node->op == D_AWK_TOK_MATCH) == hit) ? 1.0 : 0.0);

                // a dynamic pattern belongs to this evaluation alone
                if (owned)
                {
                    d_regex_free(regex);
                }
            }
            else
            {
                ok = false;
            }

            d_internal_release(_in,
                               subject);

            return ok;
        }

        case D_AWK_N_UNARY:
        {
            struct dj_awk_value* const cell = d_internal_acquire(_in);

            // abandon the evaluation when the operand failed
            if ( (!cell)                  ||
                 (!d_internal_eval(_in,
                                   _node->a,
                                   cell)) )
            {
                d_internal_release(_in,
                                   cell);

                return false;
            }

            // negation is logical; the signs are arithmetic
            if (_node->op == D_AWK_TOK_NOT)
            {
                d_awk_value_set_number(_out,
                                       d_awk_value_is_true(cell) ? 0.0 : 1.0);
            }
            else
            {
                const double number = d_awk_value_number(cell);

                d_awk_value_set_number(_out,
                                       (_node->op == D_AWK_TOK_MINUS)
                                     ? -number
                                     : number);
            }

            d_internal_release(_in,
                               cell);

            return true;
        }

        case D_AWK_N_PREINCR:
        case D_AWK_N_POSTINCR:
        {
            struct dj_awk_value* const cell  = d_internal_acquire(_in);
            struct dj_internal_place   place = {0};

            // abandon the evaluation when the target could not be resolved
            // or read; it is resolved once, so `a[i++]++` moves i once
            if ( (!cell)                         ||
                 (!d_internal_place_of(_in,
                                       _node->a,
                                       &place))  ||
                 (!d_internal_place_read(_in,
                                         &place,
                                         cell)) )
            {
                d_internal_release(_in,
                                   cell);

                return false;
            }

            const double before = d_awk_value_number(cell);
            const double after  = (_node->op == D_AWK_TOK_INCR)
                                ? (before + 1.0)
                                : (before - 1.0);

            d_awk_value_set_number(cell,
                                   after);

            const bool ok = d_internal_place_write(_in,
                                                   &place,
                                                   cell);

            // a prefix form yields the new value, a postfix one the old
            d_awk_value_set_number(_out,
                                   (_node->kind == D_AWK_N_PREINCR)
                                 ? after
                                 : before);
            d_internal_release(_in,
                               cell);

            return ok;
        }

        case D_AWK_N_BINARY:
        {
            // the logical operators short-circuit, so they evaluate lazily
            if (_node->op == D_AWK_TOK_AND)
            {
                const bool left = d_internal_truth(_in,
                                                   _node->a);

                d_awk_value_set_number(
                    _out,
                    ( (left)                       &&
                      (d_internal_truth(_in,
                                        _node->b)) ) ? 1.0 : 0.0);

                return (_in->flow != D_INTERNAL_FLOW_ERROR);
            }

            if (_node->op == D_AWK_TOK_OR)
            {
                const bool left = d_internal_truth(_in,
                                                   _node->a);

                d_awk_value_set_number(
                    _out,
                    ( (left)                       ||
                      (d_internal_truth(_in,
                                        _node->b)) ) ? 1.0 : 0.0);

                return (_in->flow != D_INTERNAL_FLOW_ERROR);
            }

            struct dj_awk_value* const left  = d_internal_acquire(_in);
            struct dj_awk_value* const right = d_internal_acquire(_in);
            bool                       ok    = ( (left)  &&
                                                 (right) );

            if (ok)
            {
                ok = ( (d_internal_eval(_in,
                                        _node->a,
                                        left))  &&
                       (d_internal_eval(_in,
                                        _node->b,
                                        right)) );
            }

            if (ok)
            {
                switch (_node->op)
                {
                    case D_AWK_TOK_LT:
                    case D_AWK_TOK_LE:
                    case D_AWK_TOK_GT:
                    case D_AWK_TOK_GE:
                    case D_AWK_TOK_EQ:
                    case D_AWK_TOK_NE:
                    {
                        const int order =
                            d_awk_value_compare(left,
                                                right,
                                                d_internal_special(_in,
                                                                   "CONVFMT",
                                                                   "%.6g"));
                        bool      truth = false;

                        switch (_node->op)
                        {
                            case D_AWK_TOK_LT: truth = (order < 0);  break;
                            case D_AWK_TOK_LE: truth = (order <= 0); break;
                            case D_AWK_TOK_GT: truth = (order > 0);  break;
                            case D_AWK_TOK_GE: truth = (order >= 0); break;
                            case D_AWK_TOK_EQ: truth = (order == 0); break;
                            default:           truth = (order != 0); break;
                        }

                        d_awk_value_set_number(_out,
                                               truth ? 1.0 : 0.0);
                        break;
                    }

                    default:
                    {
                        const double a = d_awk_value_number(left);
                        const double b = d_awk_value_number(right);

                        switch (_node->op)
                        {
                            case D_AWK_TOK_PLUS:
                                d_awk_value_set_number(_out,
                                                       a + b);
                                break;

                            case D_AWK_TOK_MINUS:
                                d_awk_value_set_number(_out,
                                                       a - b);
                                break;

                            case D_AWK_TOK_STAR:
                                d_awk_value_set_number(_out,
                                                       a * b);
                                break;

                            case D_AWK_TOK_CARET:
                                d_awk_value_set_number(_out,
                                                       pow(a,
                                                           b));
                                break;

                            case D_AWK_TOK_SLASH:
                            {
                                // division by zero is a runtime error
                                if (b == 0.0)
                                {
                                    ok = d_internal_fail(_in,
                                                         "division by zero");
                                    break;
                                }

                                d_awk_value_set_number(_out,
                                                       a / b);
                                break;
                            }

                            default:
                            {
                                // the remainder shares the zero check
                                if (b == 0.0)
                                {
                                    ok = d_internal_fail(
                                             _in,
                                             "division by zero in %");
                                    break;
                                }

                                d_awk_value_set_number(_out,
                                                       fmod(a,
                                                            b));
                                break;
                            }
                        }

                        break;
                    }
                }
            }

            d_internal_release(_in,
                               left);
            d_internal_release(_in,
                               right);

            return ok;
        }

        case D_AWK_N_BUILTIN:
        {
            return d_internal_builtin(_in,
                                      _node,
                                      _out);
        }

        case D_AWK_N_CALL:
        {
            return d_internal_call(_in,
                                   _node,
                                   _out);
        }

        case D_AWK_N_GETLINE:
        {
            return d_internal_getline(_in,
                                      _node,
                                      _out);
        }

        case D_AWK_N_GROUPLIST:
        {
            // print flattens one of these; nowhere else accepts it
            return d_internal_fail(_in,
                                   "an expression list is only valid as "
                                   "print's arguments or before `in`");
        }

        default:
        {
            return d_internal_fail(_in,
                                   "unsupported expression");
        }
    }
}


//==============================================================================
// 9.  NAMED STREAMS
//==============================================================================
// A stream is identified by its name AND its direction, so "f" open for
// reading and "f" open for writing are two entries and close("f") shuts both.

/**
 * @brief Finds a named stream, opening it on first use.
 *
 * @note A `>` redirection truncates only when the stream is first opened; every
 *       later write to the same name appends, which is what makes `{ print >
 *       "out" }` accumulate rather than keep one line.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _name  the file or command name.
 * @param[in]     _kind  the direction and flavour wanted.
 * @return The handle, or NULL on failure.
 *
 * Long as the standard names, the opening, and the registry's growth are each a
 * step.
 */
static
FILE*
d_internal_stream_open(
    struct dj_awk_interp*        _in,
    const char*                  _name,
    enum dj_internal_stream_kind _kind
)
{
    const bool input = ( (_kind == D_INTERNAL_STREAM_IN_FILE) ||
                         (_kind == D_INTERNAL_STREAM_IN_PIPE) );

    for (size_t at = 0; at < _in->stream_count; ++at)
    {
        const bool same_side =
            input == ( (_in->streams[at].kind ==
                        D_INTERNAL_STREAM_IN_FILE) ||
                       (_in->streams[at].kind ==
                        D_INTERNAL_STREAM_IN_PIPE) );

        // a stream already open on this side is reused rather than reopened
        if ( (same_side)          &&
             (strcmp(_in->streams[at].name,
                     _name) == 0) )
        {
            return _in->streams[at].handle;
        }
    }

    FILE* handle = NULL;

    // the standard names are recognised before the filesystem is consulted
    if ( (_kind == D_INTERNAL_STREAM_IN_FILE) &&
         (strcmp(_name,
                 "-") == 0) )
    {
        handle = stdin;
    }
    else if ( (_kind == D_INTERNAL_STREAM_OUT_FILE) ||
              (_kind == D_INTERNAL_STREAM_OUT_APPEND) )
    {
        // the two standard outputs are named rather than opened
        if (strcmp(_name,
                   "/dev/stdout") == 0)
        {
            handle = stdout;
        }
        else if (strcmp(_name,
                        "/dev/stderr") == 0)
        {
            handle = stderr;
        }
        else
        {
            handle = fopen(_name,
                           (_kind == D_INTERNAL_STREAM_OUT_APPEND) ? "a"
                                                                   : "w");
        }
    }
    else if (_kind == D_INTERNAL_STREAM_IN_FILE)
    {
        handle = fopen(_name,
                       "r");
    }
    else
    {
        // a pipe must not interleave with buffered output of our own
        (void)fflush(stdout);
        handle = popen(_name,
                       input ? "r" : "w");
    }

    // a stream that will not open is reported to the caller, not fatal
    if (!handle)
    {
        return NULL;
    }

    // grow the registry when it is full
    if (_in->stream_count == _in->stream_capacity)
    {
        const size_t capacity = (_in->stream_capacity == 0)
                              ? 8u
                              : (_in->stream_capacity * 2u);

        struct dj_internal_stream* grown = realloc(_in->streams,
                                                   capacity * sizeof(*grown));

        // report the failure rather than losing track of the handle
        if (!grown)
        {
            (void)d_internal_fail(_in,
                                  "out of memory");

            return NULL;
        }

        _in->streams         = grown;
        _in->stream_capacity = capacity;
    }

    char* const copy = malloc(strlen(_name) + 1u);

    // report the failure rather than registering a nameless stream
    if (!copy)
    {
        (void)d_internal_fail(_in,
                              "out of memory");

        return NULL;
    }

    memcpy(copy,
           _name,
           strlen(_name) + 1u);

    memset(&_in->streams[_in->stream_count],
           0,
           sizeof(*_in->streams));
    _in->streams[_in->stream_count].name   = copy;
    _in->streams[_in->stream_count].handle = handle;
    _in->streams[_in->stream_count].kind   = _kind;
    _in->stream_count++;

    return handle;
}

/**
 * @brief The bytes read ahead of the input stream open on a handle, for
 *        getline.
 *
 * @param[in] _in      the interpreter.
 * @param[in] _handle  the handle d_internal_stream_open gave.
 * @return Its bytes read ahead, or NULL for a handle no input stream has.
 */
static
struct dj_internal_ahead*
d_internal_stream_ahead(
    struct dj_awk_interp* _in,
    FILE*                 _handle
)
{
    for (size_t at = 0; at < _in->stream_count; ++at)
    {
        const enum dj_internal_stream_kind kind = _in->streams[at].kind;

        if ( (_in->streams[at].handle == _handle)        &&
             ( (kind == D_INTERNAL_STREAM_IN_FILE) ||
               (kind == D_INTERNAL_STREAM_IN_PIPE) ) )
        {
            return &_in->streams[at].ahead;
        }
    }

    return NULL;
}

/**
 * @brief Closes every stream open under a name.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _name  the name to close.
 * @return The status of the last close, or -1 when nothing was open.
 */
static
int
d_internal_stream_close(
    struct dj_awk_interp* _in,
    const char*           _name
)
{
    int  status = -1;
    bool found  = false;

    for (size_t at = 0; at < _in->stream_count; )
    {
        // a name may be open in both directions, and both are closed
        if (strcmp(_in->streams[at].name,
                   _name) != 0)
        {
            at++;
            continue;
        }

        struct dj_internal_stream* const stream = &_in->streams[at];
        const bool                       pipe   =
            ( (stream->kind == D_INTERNAL_STREAM_IN_PIPE) ||
              (stream->kind == D_INTERNAL_STREAM_OUT_PIPE) );

        // the standard streams are borrowed and must not be closed
        if ( (stream->handle == stdin)   ||
             (stream->handle == stdout)  ||
             (stream->handle == stderr) )
        {
            status = 0;
        }
        else if (pipe)
        {
            (void)fflush(stdout);
            status = pclose(stream->handle);
        }
        else
        {
            status = fclose(stream->handle);
        }

        found = true;
        free(stream->name);
        free(stream->ahead.bytes);

        // the tail entry fills the hole, since order does not matter
        _in->streams[at] = _in->streams[--_in->stream_count];
    }

    return found ? status : -1;
}

/**
 * @brief Writes bytes to an output: to a file or a command as it stands, to
 *        standard output through the host's sink when one is set, and to
 *        standard error through the host's error sink when one is set.
 *
 * @param[in]     _in      the interpreter.
 * @param[in,out] _file    the output; stdout is the main output, the sink's
 *                         when one is set, and stderr is "/dev/stderr", the
 *                         error sink's when one is set.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _length  how many there are.
 * @return true if the bytes were written or handed over; false if a sink
 *         refused them, a runtime error.
 *
 * Every byte print and printf write passes here, so a sink receives exactly
 * what the standard output it stands in for would have.
 */
static
bool
d_internal_put(
    struct dj_awk_interp* _in,
    FILE*                 _file,
    const char*           _bytes,
    size_t                _length
)
{
    // nothing written is nothing to hand over
    if (_length == 0)
    {
        return true;
    }

    // the main output goes to the sink when a host set one
    if ( (_file == stdout) &&
         (_in->output.write) )
    {
        return (_in->output.write(_in->output.user,
                                  _bytes,
                                  _length))
             ? true
             : d_internal_fail(_in,
                               "output refused by the host's sink");
    }

    // standard error goes to the error sink when a host set one
    if ( (_file == stderr) &&
         (_in->error_output.write) )
    {
        return (_in->error_output.write(_in->error_output.user,
                                        _bytes,
                                        _length))
             ? true
             : d_internal_fail(_in,
                               "output refused by the host's error "
                               "sink");
    }

    (void)fwrite(_bytes,
                 1u,
                 _length,
                 _file);

    return true;
}

/**
 * @brief Flushes the main output: standard output, or the host's sink, which
 *        may have no flush and then holds nothing to deliver.
 *
 * @param[in] _in  the interpreter.
 * @return 0 when the output was flushed, or -1 when it could not be.
 */
static
int
d_internal_flush_main(
    struct dj_awk_interp* _in
)
{
    // a sink delivers what it holds, when it holds anything
    if (_in->output.write)
    {
        return ( (!_in->output.flush) ||
                 (_in->output.flush(_in->output.user)) ) ? 0 : -1;
    }

    return (fflush(stdout) == 0) ? 0 : -1;
}

/**
 * @brief Flushes standard error, or the host's error sink, which may have no
 *        flush and then holds nothing to deliver.
 *
 * @param[in] _in  the interpreter.
 * @return 0 when the output was flushed, or -1 when it could not be.
 */
static
int
d_internal_flush_error(
    struct dj_awk_interp* _in
)
{
    // a sink delivers what it holds, when it holds anything
    if (_in->error_output.write)
    {
        return ( (!_in->error_output.flush) ||
                 (_in->error_output.flush(_in->error_output.user)) ) ? 0
                                                                      : -1;
    }

    return (fflush(stderr) == 0) ? 0 : -1;
}

/**
 * @brief Flushes the output open under a name, or, for no name, standard
 *        output, standard error and every output open, as POSIX's fflush has
 *        it.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _name  the name to flush, or NULL for all.
 * @return 0 when what was named was flushed, or -1 when a flush failed or
 *         nothing is open for output under the name.
 */
static
int
d_internal_stream_flush(
    struct dj_awk_interp* _in,
    const char*           _name
)
{
    int  status = 0;
    bool found  = (_name == NULL);

    // with no name, the standard streams first
    if (!_name)
    {
        status = ( (d_internal_flush_main(_in) == 0) &&
                   (d_internal_flush_error(_in) == 0) ) ? 0 : -1;
    }
    else if (strcmp(_name,
                    "/dev/stdout") == 0)
    {
        found  = true;
        status = d_internal_flush_main(_in);
    }
    else if (strcmp(_name,
                    "/dev/stderr") == 0)
    {
        found  = true;
        status = d_internal_flush_error(_in);
    }

    // each output stream, of the name or of any
    for (size_t at = 0; at < _in->stream_count; ++at)
    {
        const struct dj_internal_stream* const stream = &_in->streams[at];

        // an input stream, or one of another name, is not flushed
        if ( (stream->kind == D_INTERNAL_STREAM_IN_FILE)  ||
             (stream->kind == D_INTERNAL_STREAM_IN_PIPE)  ||
             ( (_name)              &&
               (strcmp(stream->name,
                       _name) != 0) ) )
        {
            continue;
        }

        found  = true;
        status = (fflush(stream->handle) == 0) ? status : -1;
    }

    return (found) ? status : -1;
}


//==============================================================================
// 10. STATEMENTS
//==============================================================================

/**
 * @brief Writes a print or printf statement to standard output.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the statement node.
 * @return true if the statement was written; false otherwise.
 *
 * Long as where output goes, printf's rendering and print's values are each a
 * step.
 */
static
bool
d_internal_output(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node
)
{
    FILE* sink = stdout;

    // a redirection names a file or a command to write through
    if (_node->b)
    {
        struct dj_awk_value* const name = d_internal_acquire(_in);

        // abandon the write when the destination could not be evaluated
        if ( (!name)                  ||
             (!d_internal_eval(_in,
                               _node->b,
                               name)) )
        {
            d_internal_release(_in,
                               name);

            return false;
        }

        const enum dj_internal_stream_kind kind =
            (_node->op == D_AWK_TOK_PIPE)   ? D_INTERNAL_STREAM_OUT_PIPE
          : ((_node->op == D_AWK_TOK_APPEND) ? D_INTERNAL_STREAM_OUT_APPEND
                                             : D_INTERNAL_STREAM_OUT_FILE);

        sink = d_internal_stream_open(_in,
                                      d_internal_as_text(_in,
                                                         name,
                                                         NULL),
                                      kind);
        d_internal_release(_in,
                           name);

        // a destination that will not open is a runtime error
        if (!sink)
        {
            return d_internal_fail(_in,
                                   "cannot open output destination");
        }
    }

    // printf renders its whole output through the format
    if (_node->kind == D_AWK_N_PRINTF)
    {
        struct dj_awk_value* const text = d_internal_acquire(_in);
        bool                       ok   = (text != NULL);

        if (ok)
        {
            ok = d_internal_format(_in,
                                   _node,
                                   text);
        }

        if (ok)
        {
            size_t            length = 0;
            const char* const bytes  = d_awk_value_text(text,
                                                        NULL,
                                                        &length);

            ok = d_internal_put(_in,
                                sink,
                                bytes,
                                length);
        }

        d_internal_release(_in,
                           text);

        return ok;
    }

    const char* const ofs = d_internal_special(_in,
                                               "OFS",
                                               " ");
    const char* const ors = d_internal_special(_in,
                                               "ORS",
                                               "\n");

    // print with no arguments writes the whole record
    if (_node->count == 0)
    {
        // abandon the write when the record could not be rebuilt
        if (!d_internal_ensure_record(_in))
        {
            return false;
        }

        return ( (d_internal_put(_in,
                                 sink,
                                 _in->record,
                                 _in->record_length)) &&
                 (d_internal_put(_in,
                                 sink,
                                 ors,
                                 strlen(ors))) );
    }

    // OFMT rather than CONVFMT governs a number printed by print
    const char* const ofmt = d_internal_special(_in,
                                                "OFMT",
                                                "%.6g");

    for (size_t at = 0; at < _node->count; ++at)
    {
        struct dj_awk_value* const cell = d_internal_acquire(_in);

        // abandon the write when an argument could not be evaluated
        if ( (!cell)                  ||
             (!d_internal_eval(_in,
                               _node->list[at],
                               cell)) )
        {
            d_internal_release(_in,
                               cell);

            return false;
        }

        // the separator joins arguments rather than leading them
        bool written = ( (at == 0) ||
                         (d_internal_put(_in,
                                         sink,
                                         ofs,
                                         strlen(ofs))) );

        size_t            length = 0;
        const char* const text   = d_awk_value_text(cell,
                                                    ofmt,
                                                    &length);

        written = ( (written)                &&
                    (d_internal_put(_in,
                                    sink,
                                    text,
                                    length)) );
        d_internal_release(_in,
                           cell);

        // a write the sink refused ends the statement
        if (!written)
        {
            return false;
        }
    }

    return d_internal_put(_in,
                          sink,
                          ors,
                          strlen(ors));
}

/*
d_internal_exec
  One case a statement kind; a loop, a function or a rule ends through the
interpreter's flow, which each case checks.
  Long as awk has kinds of statement, for the reason d_internal_eval is.
  Nested five deep where a for loop's step is run and checked, inside the
loop's case of the dispatch on the statement's kind.
*/
static
bool
d_internal_exec(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node
)
{
    // a pending transfer suspends execution until it is handled
    if ( (!_node)                            ||
         (_in->flow != D_INTERNAL_FLOW_NONE) )
    {
        return (_in->flow != D_INTERNAL_FLOW_ERROR);
    }

    // every so many statements the host is asked whether to go on; a loop
    // runs a statement each time round, so none runs on unasked
    if ( (_in->poll)                                     &&
         ((++_in->poll_count % D_AWK_POLL_EVERY) == 0u)  &&
         (!_in->poll(_in->poll_user)) )
    {
        return d_internal_fail(_in,
                               "the run was stopped");
    }

    switch (_node->kind)
    {
        case D_AWK_N_BLOCK:
        {
            for (size_t at = 0; at < _node->count; ++at)
            {
                // abandon the block when a statement failed or transferred
                if (!d_internal_exec(_in,
                                     _node->list[at]))
                {
                    return false;
                }

                // a transfer leaves the remaining statements unrun
                if (_in->flow != D_INTERNAL_FLOW_NONE)
                {
                    break;
                }
            }

            return true;
        }

        case D_AWK_N_EXPR_STMT:
        {
            struct dj_awk_value* const cell = d_internal_acquire(_in);
            const bool                 ok   = ( (cell)                  &&
                                                (d_internal_eval(_in,
                                                                 _node->a,
                                                                 cell)) );

            d_internal_release(_in,
                               cell);

            return ok;
        }

        case D_AWK_N_PRINT:
        case D_AWK_N_PRINTF:
        {
            return d_internal_output(_in,
                                     _node);
        }

        case D_AWK_N_IF:
        {
            return d_internal_truth(_in,
                                    _node->a)
                 ? d_internal_exec(_in,
                                   _node->b)
                 : d_internal_exec(_in,
                                   _node->c);
        }

        case D_AWK_N_WHILE:
        {
            while (d_internal_truth(_in,
                                    _node->a))
            {
                // abandon the loop when the body failed
                if (!d_internal_exec(_in,
                                     _node->b))
                {
                    return false;
                }

                // a break leaves the loop; a continue only this iteration
                if (_in->flow == D_INTERNAL_FLOW_BREAK)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                    break;
                }

                if (_in->flow == D_INTERNAL_FLOW_CONTINUE)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                    continue;
                }

                // any other transfer propagates out of the loop
                if (_in->flow != D_INTERNAL_FLOW_NONE)
                {
                    break;
                }
            }

            return (_in->flow != D_INTERNAL_FLOW_ERROR);
        }

        case D_AWK_N_DO:
        {
            do
            {
                // abandon the loop when the body failed
                if (!d_internal_exec(_in,
                                     _node->a))
                {
                    return false;
                }

                // a break leaves the loop; a continue tests the condition
                if (_in->flow == D_INTERNAL_FLOW_BREAK)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                    break;
                }

                if (_in->flow == D_INTERNAL_FLOW_CONTINUE)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                }

                // any other transfer propagates out of the loop
                if (_in->flow != D_INTERNAL_FLOW_NONE)
                {
                    break;
                }
            }
            while (d_internal_truth(_in,
                                    _node->b));

            return (_in->flow != D_INTERNAL_FLOW_ERROR);
        }

        case D_AWK_N_FOR:
        {
            // the initialiser runs once, before the first test
            if (_node->a)
            {
                struct dj_awk_value* const cell = d_internal_acquire(_in);
                const bool                 ok   = ( (cell)                  &&
                                                    (d_internal_eval(_in,
                                                                     _node->a,
                                                                     cell)) );

                d_internal_release(_in,
                                   cell);

                // abandon the loop when the initialiser failed
                if (!ok)
                {
                    return false;
                }
            }

            // an absent condition is an infinite loop
            while ( (!_node->b)                  ||
                    (d_internal_truth(_in,
                                      _node->b)) )
            {
                // abandon the loop when the body failed
                if (!d_internal_exec(_in,
                                     _node->d))
                {
                    return false;
                }

                // a break leaves the loop; a continue runs the step
                if (_in->flow == D_INTERNAL_FLOW_BREAK)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                    break;
                }

                if (_in->flow == D_INTERNAL_FLOW_CONTINUE)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                }

                // any other transfer propagates out of the loop
                if (_in->flow != D_INTERNAL_FLOW_NONE)
                {
                    break;
                }

                // the step runs after the body and before the next test
                if (_node->c)
                {
                    struct dj_awk_value* const cell = d_internal_acquire(_in);

                    const bool ok = ( (cell) &&
                                      (d_internal_eval(_in,
                                                       _node->c,
                                                       cell)) );

                    d_internal_release(_in,
                                       cell);

                    // abandon the loop when the step failed
                    if (!ok)
                    {
                        return false;
                    }
                }
            }

            return (_in->flow != D_INTERNAL_FLOW_ERROR);
        }

        case D_AWK_N_FORIN:
        {
            struct dj_awk_array* const array = d_internal_array(_in,
                                                                _node->b->text);

            // abandon the loop when the array could not be resolved
            if (!array)
            {
                return d_internal_fail(_in,
                                       "out of memory");
            }

            size_t               cursor = 0;
            const char*          key    = NULL;
            size_t               length = 0;
            struct dj_awk_value* cell   = d_internal_acquire(_in);

            // abandon the loop when the scratch cell could not be held
            if (!cell)
            {
                return d_internal_fail(_in,
                                       "out of memory");
            }

            while (d_awk_array_next(array,
                                    &cursor,
                                    &key,
                                    &length,
                                    NULL))
            {
                // a subscript is input-derived, so "1" iterates numerically
                if (!d_awk_value_set_input(cell,
                                           key,
                                           length))
                {
                    d_internal_release(_in,
                                       cell);

                    return d_internal_fail(_in,
                                           "out of memory");
                }

                // abandon the loop when the variable could not be set
                if (!d_internal_assign_to(_in,
                                          _node->a,
                                          cell))
                {
                    d_internal_release(_in,
                                       cell);

                    return false;
                }

                // abandon the loop when the body failed
                if (!d_internal_exec(_in,
                                     _node->d))
                {
                    d_internal_release(_in,
                                       cell);

                    return false;
                }

                // a break leaves the loop; a continue only this iteration
                if (_in->flow == D_INTERNAL_FLOW_BREAK)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                    break;
                }

                if (_in->flow == D_INTERNAL_FLOW_CONTINUE)
                {
                    _in->flow = D_INTERNAL_FLOW_NONE;
                    continue;
                }

                // any other transfer propagates out of the loop
                if (_in->flow != D_INTERNAL_FLOW_NONE)
                {
                    break;
                }
            }

            d_internal_release(_in,
                               cell);

            return (_in->flow != D_INTERNAL_FLOW_ERROR);
        }

        case D_AWK_N_BREAK:
        {
            _in->flow = D_INTERNAL_FLOW_BREAK;

            return true;
        }

        case D_AWK_N_CONTINUE:
        {
            _in->flow = D_INTERNAL_FLOW_CONTINUE;

            return true;
        }

        case D_AWK_N_NEXT:
        {
            _in->flow = D_INTERNAL_FLOW_NEXT;

            return true;
        }

        case D_AWK_N_NEXTFILE:
        {
            // the current operand is abandoned; the next one opens normally
            if ( (_in->stream)       &&
                 (_in->stream_owned) )
            {
                (void)fclose(_in->stream);
            }

            _in->stream       = NULL;
            _in->stream_owned = false;
            _in->text         = NULL;
            _in->flow         = D_INTERNAL_FLOW_NEXT;
            d_internal_ahead_reset(&_in->ahead);

            return true;
        }

        case D_AWK_N_EXIT:
        {
            // an exit value is optional and defaults to the current status
            if (_node->a)
            {
                struct dj_awk_value* const cell = d_internal_acquire(_in);
                const bool                 ok   = ( (cell)                  &&
                                                    (d_internal_eval(_in,
                                                                     _node->a,
                                                                     cell)) );

                if (ok)
                {
                    _in->exit_status = d_internal_star(
                                           d_awk_value_number(cell));
                }

                d_internal_release(_in,
                                   cell);

                // abandon the exit when the value failed
                if (!ok)
                {
                    return false;
                }
            }

            _in->flow = D_INTERNAL_FLOW_EXIT;

            return true;
        }

        case D_AWK_N_RETURN:
        {
            // a return value is optional and defaults to uninitialised
            if (_node->a)
            {
                struct dj_awk_value* const cell = d_internal_acquire(_in);
                const bool                 ok   = ( (cell)                  &&
                                                    (d_internal_eval(_in,
                                                                     _node->a,
                                                                     cell)) );

                // abandon the return when the value failed
                if (!ok)
                {
                    d_internal_release(_in,
                                       cell);

                    return false;
                }

                d_internal_release(_in,
                                   _in->retval);
                _in->retval = cell;
            }

            _in->flow = D_INTERNAL_FLOW_RETURN;

            return true;
        }

        case D_AWK_N_DELETE:
        {
            char*  key    = NULL;
            size_t length = 0;

            // abandon the deletion when the subscript could not be built
            if (!d_internal_subscript(_in,
                                      _node,
                                      &key,
                                      &length))
            {
                return false;
            }

            struct dj_awk_array* const array = d_internal_array(_in,
                                                                _node->a->text);

            // a deletion of an absent element is not an error
            if (array)
            {
                (void)d_awk_array_delete(array,
                                         key,
                                         length);
            }

            free(key);

            return true;
        }

        case D_AWK_N_DELETE_ALL:
        {
            struct dj_awk_array* const array = d_internal_array(_in,
                                                                _node->a->text);

            // clearing an array that does not exist is not an error
            if (array)
            {
                d_awk_array_clear(array);
            }

            return true;
        }

        default:
        {
            struct dj_awk_value* const cell = d_internal_acquire(_in);
            const bool                 ok   = ( (cell)                  &&
                                                (d_internal_eval(_in,
                                                                 _node,
                                                                 cell)) );

            d_internal_release(_in,
                               cell);

            return ok;
        }
    }
}


//==============================================================================
// 11. THE MAIN LOOP
//==============================================================================

/**
 * @brief Finds the text a host handed in as an ARGV entry, when the entry still
 *        holds the name the text was given.
 *
 * @param[in] _in      the interpreter.
 * @param[in] _index   the entry's index in ARGV.
 * @param[in] _name    what the entry holds.
 * @param[in] _length  its length.
 * @return The text, or NULL when the entry is no text's.
 */
static
const struct dj_internal_text*
d_internal_text_of(
    const struct dj_awk_interp* _in,
    size_t                      _index,
    const char*                 _name,
    size_t                      _length
)
{
    for (size_t at = 0; at < _in->text_count; ++at)
    {
        const struct dj_internal_text* const text = &_in->texts[at];

        // the entry must be the one the text was given, and unchanged
        if ( (text->argv == _index)           &&
             (strlen(text->name) == _length)  &&
             (memcmp(text->name,
                     _name,
                     _length) == 0) )
        {
            return text;
        }
    }

    return NULL;
}

/**
 * @brief Empties an input's bytes read ahead, for an input that ends or
 *        changes.
 *
 * @param[in,out] _ahead  the bytes read ahead.
 */
static
void
d_internal_ahead_reset(
    struct dj_internal_ahead* _ahead
)
{
    _ahead->context = 0;
    _ahead->at      = 0;
    _ahead->length  = 0;
    _ahead->begun   = false;

    return;
}

/**
 * @brief Reads the next byte of an input: first what a read took past the last
 *        record, then a stream's, or, for no stream, that of the text the main
 *        input is reading.
 *
 * @param[in,out] _in      the interpreter.
 * @param[in]     _stream  the stream, or NULL for the current text.
 * @param[in,out] _ahead   the input's bytes read ahead; NULL for none.
 * @return The byte, as an unsigned char, or EOF at the end.
 */
static
int
d_internal_read_byte(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead
)
{
    int byte = EOF;

    if (_ahead)
    {
        // bytes read past the last record come first
        if (_ahead->at < _ahead->length)
        {
            return (unsigned char)_ahead->bytes[_ahead->at++];
        }

        // drained, they are forgotten, so a byte given back is the input's
        _ahead->context = 0;
        _ahead->at      = 0;
        _ahead->length  = 0;
    }

    // a stream reads as C reads one; a text ends where its bytes do
    if (_stream)
    {
        byte = fgetc(_stream);
    }
    else if ( (_in->text) &&
              (_in->text_at < _in->text->length) )
    {
        byte = (unsigned char)_in->text->bytes[_in->text_at++];
    }

    if ( (_ahead) &&
         (byte != EOF) )
    {
        _ahead->begun = true;
    }

    return byte;
}

/**
 * @brief Gives back the byte d_internal_read_byte last read, so the next read
 *        yields it again.
 *
 * @param[in,out] _in      the interpreter.
 * @param[in]     _stream  the stream, or NULL for the current text.
 * @param[in,out] _ahead   the input's bytes read ahead; NULL for none.
 * @param[in]     _byte    the byte, or EOF, which gives nothing back.
 */
static
void
d_internal_unread_byte(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    int                       _byte
)
{
    // the end of an input is not a byte
    if (_byte == EOF)
    {
        return;
    }

    // a byte from those read ahead goes back among them
    if ( (_ahead) &&
         (_ahead->at > _ahead->context) )
    {
        _ahead->at--;
    }
    else if (_stream)
    {
        (void)ungetc(_byte,
                     _stream);
    }
    else
    {
        _in->text_at--;
    }

    return;
}

/**
 * @brief Copies a record's bytes into the interpreter's read buffer,
 *        terminated.
 *
 * @param[in,out] _in          the interpreter.
 * @param[in]     _bytes       the record's bytes.
 * @param[in]     _length      how many there are.
 * @param[out]    _out_length  receives the record's length.
 * @return true if the record is held; false when memory ran out, a runtime
 *         error.
 */
static
bool
d_internal_hold_record(
    struct dj_awk_interp* _in,
    const char*           _bytes,
    size_t                _length,
    size_t*               _out_length
)
{
    // grow the buffer when the record and its terminator do not fit
    if (_in->read_capacity < (_length + 1u))
    {
        char* const grown = realloc(_in->read_buffer,
                                    _length + 1u);

        if (!grown)
        {
            return d_internal_fail(_in,
                                   "out of memory");
        }

        _in->read_buffer   = grown;
        _in->read_capacity = _length + 1u;
    }

    if (_length > 0)
    {
        memmove(_in->read_buffer,
                _bytes,
                _length);
    }

    _in->read_buffer[_length] = '\0';
    *_out_length              = _length;

    return true;
}

/**
 * @brief RS compiled as a regular expression, compiled again only when RS
 *        changes.
 *
 * @param[in,out] _in  the interpreter.
 * @param[in]     _rs  RS's text, of more than one character.
 * @return The pattern, which the interpreter keeps, or NULL when it will not
 *         compile or memory ran out, a runtime error.
 */
static
struct dj_regex*
d_internal_rs_regex(
    struct dj_awk_interp* _in,
    const char*           _rs
)
{
    // the pattern compiled last serves while RS holds its text
    if ( (_in->rs_regex) &&
         (strcmp(_in->rs_pattern,
                 _rs) == 0) )
    {
        return _in->rs_regex;
    }

    enum dj_regex_status status = D_REGEX_OK;
    struct dj_regex*     regex  = d_regex_compile(_rs,
                                                  &status);
    const size_t         size   = strlen(_rs) + 1u;
    char*                copy   = NULL;

    // an RS that will not compile is a runtime error, naming it
    if (!regex)
    {
        (void)d_internal_fail_about(_in,
                                    d_regex_status_text(status),
                                    _rs);

        return NULL;
    }

    copy = malloc(size);

    if (!copy)
    {
        d_regex_free(regex);
        (void)d_internal_fail(_in,
                              "out of memory");

        return NULL;
    }

    memcpy(copy,
           _rs,
           size);
    d_regex_free(_in->rs_regex);
    free(_in->rs_pattern);
    _in->rs_regex   = regex;
    _in->rs_pattern = copy;

    return regex;
}

/**
 * @brief Finds the leftmost-longest match of RS at or after a place that
 *        matches something: a match of nothing would end a record of nothing,
 *        again and again, so RS separates only where it matches a byte at
 *        least.
 *
 * @param[in]  _regex      RS, compiled.
 * @param[in]  _bytes      the bytes to search.
 * @param[in]  _length     how many there are.
 * @param[in]  _from       where the search starts.
 * @param[out] _out_match  receives the match.
 * @return true if a match of one byte or more was found; false otherwise.
 */
static
bool
d_internal_rs_search(
    struct dj_regex*       _regex,
    const char*            _bytes,
    size_t                 _length,
    size_t                 _from,
    struct dj_regex_match* _out_match
)
{
    size_t from = _from;

    while (from <= _length)
    {
        if (!d_regex_search(_regex,
                            _bytes,
                            _length,
                            from,
                            _out_match))
        {
            return false;
        }

        if (_out_match->length > 0)
        {
            return true;
        }

        from = _out_match->start + 1u;
    }

    return false;
}

/**
 * @brief Reads more of a stream into its bytes read ahead: to the end of a
 *        line, or 4096 bytes when a line is longer, so that a terminal is not
 *        waited on past the line it gave.
 *
 * @param[in]     _in       the interpreter.
 * @param[in]     _stream   the stream.
 * @param[in,out] _ahead    its bytes read ahead.
 * @param[out]    _out_eof  set when the stream ended.
 * @return true if the bytes were read, or the stream ended; false when memory
 *         ran out, a runtime error.
 */
static
bool
d_internal_ahead_fill(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    bool*                     _out_eof
)
{
    for (size_t count = 0; count < 4096u; ++count)
    {
        const int byte = fgetc(_stream);

        if (byte == EOF)
        {
            *_out_eof = true;

            return true;
        }

        // grow the buffer when the byte does not fit
        if (_ahead->length == _ahead->capacity)
        {
            const size_t wanted = (_ahead->capacity == 0)
                                ? 256u
                                : (_ahead->capacity * 2u);
            char* const  grown  = realloc(_ahead->bytes,
                                          wanted);

            if (!grown)
            {
                return d_internal_fail(_in,
                                       "out of memory");
            }

            _ahead->bytes    = grown;
            _ahead->capacity = wanted;
        }

        _ahead->bytes[_ahead->length++] = (char)byte;
        _ahead->begun                   = true;

        if (byte == '\n')
        {
            break;
        }
    }

    return true;
}

/**
 * @brief Moves a stream's unread bytes to the front of its buffer, behind a
 *        byte the stream gave before them when it has begun: RS is searched
 *        from after that byte, so `^` matches only where the stream began.
 *
 * @param[in]     _in     the interpreter.
 * @param[in,out] _ahead  the stream's bytes read ahead.
 * @return true if the bytes were moved; false when memory ran out, a runtime
 *         error.
 */
static
bool
d_internal_ahead_compact(
    struct dj_awk_interp*     _in,
    struct dj_internal_ahead* _ahead
)
{
    const size_t unread  = _ahead->length - _ahead->at;
    const size_t context = (_ahead->begun) ? 1u : 0u;

    // the buffer holds the context byte at least
    if (_ahead->capacity < (context + unread + 1u))
    {
        const size_t wanted = context + unread + 256u;
        char* const  grown  = realloc(_ahead->bytes,
                                      wanted);

        if (!grown)
        {
            return d_internal_fail(_in,
                                   "out of memory");
        }

        _ahead->bytes    = grown;
        _ahead->capacity = wanted;
    }

    // the byte before the unread ones is the context, where there is one
    if ( (context > 0) &&
         (_ahead->at > 0) )
    {
        _ahead->bytes[0] = _ahead->bytes[_ahead->at - 1u];
    }
    else if (context > 0)
    {
        memmove(&_ahead->bytes[1],
                &_ahead->bytes[_ahead->at],
                unread);
        _ahead->bytes[0] = '\n';
        _ahead->at       = 0;
    }

    if ( (unread > 0) &&
         (_ahead->at != context) )
    {
        memmove(&_ahead->bytes[context],
                &_ahead->bytes[_ahead->at],
                unread);
    }

    _ahead->context = context;
    _ahead->at      = context;
    _ahead->length  = context + unread;

    return true;
}

/**
 * @brief Reads one record from a stream whose RS is a regular expression: what
 *        comes before RS's first match, the match itself dropped.
 *
 * @param[in,out] _in          the interpreter.
 * @param[in,out] _stream      the stream.
 * @param[in,out] _ahead       its bytes read ahead.
 * @param[in]     _regex       RS, compiled.
 * @param[out]    _out_length  receives the record's length.
 * @return true if a record was read; false at the stream's end, or on an error.
 *
 * A match that ends where the bytes read so far end may go on, so the stream is
 * read on until a match ends short of them, or the stream ends.  What follows
 * the match waits in the stream's bytes read ahead, for the next read, whatever
 * RS is then. NOTE: As in gawk, a match is decided on the bytes read: a longer
 * one starting earlier, which needs bytes not yet read, is not looked for.
 */
static
bool
d_internal_read_regex(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    struct dj_regex*          _regex,
    size_t*                   _out_length
)
{
    bool eof = false;

    if (!d_internal_ahead_compact(_in,
                                  _ahead))
    {
        return false;
    }

    while (true)
    {
        struct dj_regex_match match = { 0, 0 };
        const bool            found = d_internal_rs_search(_regex,
                                                           _ahead->bytes,
                                                           _ahead->length,
                                                           _ahead->context,
                                                           &match);
        const size_t          end   = match.start + match.length;

        // a match short of the bytes read cannot go on, nor any at the end
        if ( (found)   &&
             ( (end < _ahead->length) ||
               (eof) ) )
        {
            _ahead->at = end;

            return d_internal_hold_record(_in,
                                          &_ahead->bytes[_ahead->context],
                                          match.start - _ahead->context,
                                          _out_length);
        }

        // at the end, what is left is the last record, and nothing left none
        if (eof)
        {
            const size_t start = _ahead->context;

            _ahead->at = _ahead->length;

            return ( (_ahead->length > start)              &&
                     (d_internal_hold_record(_in,
                                             &_ahead->bytes[start],
                                             _ahead->length - start,
                                             _out_length)) );
        }

        if (!d_internal_ahead_fill(_in,
                                   _stream,
                                   _ahead,
                                   &eof))
        {
            return false;
        }
    }
}

/**
 * @brief Reads one record from the text the main input is reading, whose RS is
 *        a regular expression.
 *
 * @param[in,out] _in          the interpreter.
 * @param[in]     _regex       RS, compiled.
 * @param[out]    _out_length  receives the record's length.
 * @return true if a record was read; false at the text's end, or on an error.
 *
 * The text is whole, so its first match is final, and `^` matches only at the
 * text's start.
 */
static
bool
d_internal_read_regex_text(
    struct dj_awk_interp* _in,
    struct dj_regex*      _regex,
    size_t*               _out_length
)
{
    const struct dj_internal_text* const text  = _in->text;
    struct dj_regex_match                match = { 0, 0 };
    size_t                               start = 0;
    size_t                               end   = 0;

    // a text read to its end has no record left
    if ( (!text) ||
         (_in->text_at >= text->length) )
    {
        return false;
    }

    start = _in->text_at;

    if (d_internal_rs_search(_regex,
                             text->bytes,
                             text->length,
                             start,
                             &match))
    {
        end          = match.start;
        _in->text_at = match.start + match.length;
    }
    else
    {
        end          = text->length;
        _in->text_at = text->length;
    }

    return d_internal_hold_record(_in,
                                  &text->bytes[start],
                                  end - start,
                                  _out_length);
}

/**
 * @brief Reads one record by an RS that is a regular expression, from a stream
 *        or the text the main input is reading.
 *
 * @param[in,out] _in          the interpreter.
 * @param[in,out] _stream      the stream, or NULL for the current text.
 * @param[in,out] _ahead       the stream's bytes read ahead.
 * @param[in]     _rs          RS's text.
 * @param[out]    _out_length  receives the record's length.
 * @return true if a record was read; false at the input's end, or on an error.
 */
static
bool
d_internal_read_rs(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    const char*               _rs,
    size_t*                   _out_length
)
{
    struct dj_regex* const regex = d_internal_rs_regex(_in,
                                                       _rs);

    if (!regex)
    {
        return false;
    }

    return ( (_stream) &&
             (_ahead) )
         ? d_internal_read_regex(_in,
                                 _stream,
                                 _ahead,
                                 regex,
                                 _out_length)
         : d_internal_read_regex_text(_in,
                                      regex,
                                      _out_length);
}

/**
 * @brief Opens the next input named by ARGV, applying any assignment operands.
 *
 * @note The walk reads ARGV at the moment it advances rather than from a list
 *       built at startup, so a program that rewrites ARGV in BEGIN is obeyed.
 *       An operand of the form name=value is an assignment performed when it is
 *       reached, not a file, which is how a program can change FS between
 *       files.
 *
 * @param[in,out] _in  the interpreter.
 * @return true if a stream is open; false when the operands are exhausted.
 *
 * Long as each operand is closed, read as an assignment or opened in turn.
 */
static
bool
d_internal_next_stream(
    struct dj_awk_interp* _in
)
{
    // close whatever the previous operand left open
    if ( (_in->stream)       &&
         (_in->stream_owned) )
    {
        (void)fclose(_in->stream);
    }

    _in->stream       = NULL;
    _in->stream_owned = false;
    _in->text         = NULL;
    _in->text_at      = 0;
    d_internal_ahead_reset(&_in->ahead);

    struct dj_awk_array* const argv = d_internal_array(_in,
                                                       "ARGV");
    const double               argc =
        d_awk_value_number(d_internal_cell(_in,
                                           "ARGC"));

    while ( (argv)                        &&
            ((double)_in->argv_at < argc) )
    {
        const size_t index   = _in->argv_at++;
        char         key[32] = {0};
        const int    written = snprintf(key,
                                        sizeof(key),
                                        "%zu",
                                        index);

        struct dj_awk_value* const slot = d_awk_array_find(argv,
                                                           key,
                                                           (size_t)written);

        // a slot the program deleted or emptied contributes nothing
        if (!slot)
        {
            continue;
        }

        size_t            length = 0;
        const char* const text   = d_awk_value_text(slot,
                                                    NULL,
                                                    &length);

        if (length == 0)
        {
            continue;
        }

        // a text a host handed in is read where its entry stands, before the
        // entry could be taken for an assignment
        _in->text = d_internal_text_of(_in,
                                       index,
                                       text,
                                       length);

        if (_in->text)
        {
            _in->opened_any = true;

            (void)d_awk_value_set_input(d_internal_cell(_in,
                                                        "FILENAME"),
                                        text,
                                        length);
            d_awk_value_set_number(d_internal_cell(_in,
                                                   "FNR"),
                                   0.0);

            return true;
        }

        // an assignment operand takes effect here rather than opening a file
        if (d_awk_interp_assign(_in,
                                text))
        {
            continue;
        }

        _in->stream       = (strcmp(text,
                                    "-") == 0) ? stdin : fopen(text,
                                                               "r");
        _in->stream_owned = (_in->stream != stdin);
        _in->opened_any   = true;

        // a file that will not open is a runtime error, naming the file
        if (!_in->stream)
        {
            return d_internal_fail_about(_in,
                                         "cannot open input file",
                                         text);
        }

        (void)d_awk_value_set_input(d_internal_cell(_in,
                                                    "FILENAME"),
                                    text,
                                    length);
        d_awk_value_set_number(d_internal_cell(_in,
                                               "FNR"),
                               0.0);

        return true;
    }

    // operands that were all assignments still leave standard input to read
    if ( (!_in->opened_any) &&
         (!_in->used_stdin) )
    {
        _in->used_stdin = true;
        _in->stream     = stdin;

        return true;
    }

    return false;
}

/**
 * @brief Reads one record from a stream, honouring RS: a character, paragraphs
 *        when it is empty, and a regular expression when it is longer, as gawk,
 *        mawk and the one true awk take it; D_AWK_STRICT_POSIX keeps POSIX's
 *        first character.
 *
 * @param[in,out] _in          the interpreter, which owns the shared read
 *                             buffer.
 * @param[in,out] _stream      the stream to read, or NULL for the text the main
 *                             input is reading.
 * @param[in,out] _ahead       the stream's bytes read ahead; NULL for a text.
 * @param[out]    _out_length  receives the record length.
 * @return true if a record was read; false at end of stream.
 */
static
bool
d_internal_read_one(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    size_t*                   _out_length
)
{
    const char* const rs = d_internal_special(_in,
                                              "RS",
                                              "\n");

    // an RS of more than one character is a regular expression
    if ( (D_INTERNAL_RS_REGEX)  &&
         (rs[0] != '\0')        &&
         (rs[1] != '\0') )
    {
        return d_internal_read_rs(_in,
                                  _stream,
                                  _ahead,
                                  rs,
                                  _out_length);
    }

    return d_internal_read_chars(_in,
                                 _stream,
                                 _ahead,
                                 rs,
                                 _out_length);
}

/**
 * @brief Reads one record by an RS of one character, or by paragraphs when it
 *        is empty.
 *
 * @param[in,out] _in          the interpreter, which owns the shared read
 *                             buffer.
 * @param[in,out] _stream      the stream to read, or NULL for the text the main
 *                             input is reading.
 * @param[in,out] _ahead       the stream's bytes read ahead; NULL for a text.
 * @param[in]     _rs          RS's text: its first character, or none for
 *                             paragraphs.
 * @param[out]    _out_length  receives the record length.
 * @return true if a record was read; false at end of stream.
 *
 * Long as each record separator - newline, paragraph, one character - reads in
 * a way of its own.
 */
static
bool
d_internal_read_chars(
    struct dj_awk_interp*     _in,
    FILE*                     _stream,
    struct dj_internal_ahead* _ahead,
    const char*               _rs,
    size_t*                   _out_length
)
{
    const bool paragraph = (_rs[0] == '\0');
    const char delimiter = paragraph ? '\n' : _rs[0];

    size_t used     = 0;
    int    byte     = 0;
    bool   any      = false;
    int    newlines = 0;

    // paragraph mode skips the blank lines before a record
    if (paragraph)
    {
        while ((byte = d_internal_read_byte(_in,
                                            _stream,
                                            _ahead)) == '\n')
        {
            continue;
        }

        // a stream holding only blank lines yields no record
        d_internal_unread_byte(_in,
                               _stream,
                               _ahead,
                               byte);
    }

    while ((byte = d_internal_read_byte(_in,
                                        _stream,
                                        _ahead)) != EOF)
    {
        any = true;

        // a paragraph ends at a blank line rather than a single newline
        if (paragraph)
        {
            newlines = (byte == '\n') ? (newlines + 1) : 0;

            // two consecutive newlines close the record
            if (newlines == 2)
            {
                used--;
                break;
            }
        }
        else if (byte == delimiter)
        {
            break;
        }

        // grow the buffer when the byte does not fit
        if ((used + 2u) > _in->read_capacity)
        {
            const size_t wanted = (_in->read_capacity == 0)
                                ? 256u
                                : (_in->read_capacity * 2u);
            char*        grown  = realloc(_in->read_buffer,
                                          wanted);

            // abandon the read when the buffer could not grow
            if (!grown)
            {
                (void)d_internal_fail(_in,
                                      "out of memory");

                return false;
            }

            _in->read_buffer   = grown;
            _in->read_capacity = wanted;
        }

        _in->read_buffer[used++] = (char)byte;
    }

    // a stream at its end with no trailing bytes yields no record
    if ( (!any)        &&
         (byte == EOF) )
    {
        return false;
    }

    // a paragraph the stream ends with one newline after does not keep it:
    // that newline ends the last line, and no blank line follows to end the
    // record, so without this the last record of a file ending, as files do,
    // in a newline would carry it
    if ( (paragraph)    &&
         (byte == EOF)  &&
         (newlines == 1) )
    {
        used--;
    }

    // a buffer that was never grown still needs a terminator
    if (_in->read_capacity == 0)
    {
        _in->read_buffer   = malloc(1u);
        _in->read_capacity = 1u;

        // abandon the read when even one byte could not be held
        if (!_in->read_buffer)
        {
            (void)d_internal_fail(_in,
                                  "out of memory");

            return false;
        }
    }

    _in->read_buffer[used] = '\0';
    *_out_length           = used;

    return true;
}

/**
 * @brief Yields the next record from the host source when one is installed, and
 *        from RS splitting otherwise.
 *
 * @param[in,out] _in          the interpreter.
 * @param[out]    _out_length  receives the record's length.
 * @return true for a record; false at the end of the input, or on an error.
 *
 * The source hands back a borrowed buffer, so its bytes are copied into the
 * interpreter's read buffer before the loop sees them; that keeps the lifetime
 * rule for a source as weak as possible - valid until the next call - and
 * leaves every downstream invariant identical in both modes.
 */
static
bool
d_internal_next_record(
    struct dj_awk_interp* _in,
    size_t*               _out_length
)
{
    // no host source means the POSIX path, unchanged
    if (!_in->source)
    {
        return d_internal_next_main_record(_in,
                                           _out_length);
    }

    const char* text   = NULL;
    size_t      length = 0;

    // an exhausted source ends the record loop
    if (!_in->source->next_record(_in->source->user,
                                  &text,
                                  &length))
    {
        return false;
    }

    // a source that reports success without bytes is a wiring bug
    if ( (!text)      &&
         (length > 0) )
    {
        return d_internal_fail(_in,
                               "record source returned no bytes");
    }

    // grow the read buffer when the record and its terminator do not fit
    if (_in->read_capacity < (length + 1u))
    {
        char* const grown = realloc(_in->read_buffer,
                                    length + 1u);

        // report the failure rather than truncating the record
        if (!grown)
        {
            return d_internal_fail(_in,
                                   "out of memory");
        }

        _in->read_buffer   = grown;
        _in->read_capacity = length + 1u;
    }

    if (length > 0)
    {
        memcpy(_in->read_buffer,
               text,
               length);
    }

    _in->read_buffer[length] = '\0';
    *_out_length             = length;

    return true;
}

/**
 * @brief Reads the next record from the main input, advancing between operands.
 *
 * @note A plain getline shares this with the main loop, so the two never read
 *       the same record twice.
 *
 * @param[in,out] _in          the interpreter.
 * @param[out]    _out_length  receives the record length.
 * @return true if a record was read; false when every input is exhausted.
 */
static
bool
d_internal_next_main_record(
    struct dj_awk_interp* _in,
    size_t*               _out_length
)
{
    while (true)
    {
        // open the next operand when no stream or text is current
        if ( (!_in->stream)  &&
             (!_in->text)    &&
             (!d_internal_next_stream(_in)) )
        {
            return false;
        }

        // a record from the current stream is the answer
        if (d_internal_read_one(_in,
                                _in->stream,
                                &_in->ahead,
                                _out_length))
        {
            return true;
        }

        // an error during the read is not an end of input
        if (_in->flow == D_INTERNAL_FLOW_ERROR)
        {
            return false;
        }

        // an exhausted stream is dropped so the next operand is opened
        if ( (_in->stream)       &&
             (_in->stream_owned) )
        {
            (void)fclose(_in->stream);
        }

        _in->stream       = NULL;
        _in->stream_owned = false;
        _in->text         = NULL;
        d_internal_ahead_reset(&_in->ahead);
    }
}

/**
 * @brief Reads one record from an input stream the program opened by name,
 *        after the bytes an earlier read took past its record.
 *
 * @param[in,out] _in          the interpreter.
 * @param[in,out] _stream      the stream's handle.
 * @param[out]    _out_length  receives the record's length.
 * @return true if a record was read; false at the stream's end, or on an error.
 */
static
bool
d_internal_read_named(
    struct dj_awk_interp* _in,
    FILE*                 _stream,
    size_t*               _out_length
)
{
    return d_internal_read_one(_in,
                               _stream,
                               d_internal_stream_ahead(_in,
                                                       _stream),
                               _out_length);
}

/**
 * @brief Evaluates any of the six getline forms.
 *
 * @note Which counters move depends on the form, and the pattern is not
 *       arbitrary: a form that reads the MAIN input advances NR and FNR, a form
 *       that reads a command advances NR only, and a form that reads a named
 *       file advances neither.  Setting $0 always recomputes NF, since the
 *       fields are lazy.
 *
 * @param[in,out] _in    the interpreter.
 * @param[in]     _node  the getline node.
 * @param[out]    _out   receives 1, 0 at end of input, or -1 on error.
 * @return true if the form was evaluated; false on a fatal error.
 *
 * Long as each source - a file, a command, the main input - and each target is
 * handled in turn.
 */
static
bool
d_internal_getline(
    struct dj_awk_interp* _in,
    struct dj_awk_node*   _node,
    struct dj_awk_value*  _out
)
{
    FILE* stream     = NULL;
    bool  main_input = false;

    // the source is a file, a command, or the main input
    if ( (_node->op == D_AWK_TOK_LT)   ||
         (_node->op == D_AWK_TOK_PIPE) )
    {
        struct dj_awk_value* const name = d_internal_acquire(_in);

        // abandon the read when the source name could not be evaluated
        if ( (!name)                  ||
             (!d_internal_eval(_in,
                               _node->b,
                               name)) )
        {
            d_internal_release(_in,
                               name);

            return false;
        }

        size_t            length = 0;
        const char* const text   = d_internal_as_text(_in,
                                                      name,
                                                      &length);

        stream = d_internal_stream_open(_in,
                                        text,
                                        (_node->op == D_AWK_TOK_LT)
                                            ? D_INTERNAL_STREAM_IN_FILE
                                            : D_INTERNAL_STREAM_IN_PIPE);
        d_internal_release(_in,
                           name);

        // a source that will not open reports -1 rather than failing
        if (!stream)
        {
            d_awk_value_set_number(_out,
                                   -1.0);

            return true;
        }
    }
    else
    {
        main_input = true;
    }

    size_t     length = 0;
    const bool got    = main_input
                      ? d_internal_next_main_record(_in,
                                                    &length)
                      : d_internal_read_named(_in,
                                              stream,
                                              &length);

    // an error during the read is fatal rather than an end of input
    if (_in->flow == D_INTERNAL_FLOW_ERROR)
    {
        return false;
    }

    // the end of the source reports zero and changes nothing
    if (!got)
    {
        d_awk_value_set_number(_out,
                               0.0);

        return true;
    }

    // a target takes the record; without one it becomes $0 and resplits
    if (_node->a)
    {
        struct dj_awk_value* const cell = d_internal_acquire(_in);
        bool                       ok   = (cell != NULL);

        if (ok)
        {
            ok = ( (d_awk_value_set_input(cell,
                                          _in->read_buffer,
                                          length)) &&
                   (d_internal_assign_to(_in,
                                         _node->a,
                                         cell)) );
        }

        d_internal_release(_in,
                           cell);

        // abandon the read when the target could not be assigned
        if (!ok)
        {
            return false;
        }
    }
    else if (!d_internal_set_record(_in,
                                    _in->read_buffer,
                                    length))
    {
        return false;
    }

    // the main input advances both counters; a command advances only NR
    if ( (main_input)                  ||
         (_node->op == D_AWK_TOK_PIPE) )
    {
        struct dj_awk_value* const nr = d_internal_cell(_in,
                                                        "NR");

        d_awk_value_set_number(nr,
                               d_awk_value_number(nr) + 1.0);
    }

    if (main_input)
    {
        struct dj_awk_value* const fnr = d_internal_cell(_in,
                                                         "FNR");

        d_awk_value_set_number(fnr,
                               d_awk_value_number(fnr) + 1.0);
    }

    d_awk_value_set_number(_out,
                           1.0);

    return true;
}

/**
 * @brief Runs the main rules against the current record.
 *
 * @param[in,out] _in  the interpreter.
 * @return true if the record was processed; false otherwise.
 *
 * Long as each rule's pattern, range and action is tried in turn, with each way
 * a record can be abandoned.
 */
static
bool
d_internal_run_rules(
    struct dj_awk_interp* _in
)
{
    for (size_t at = 0; at < _in->program->rule_count; ++at)
    {
        struct dj_awk_rule* const rule = &_in->program->rules[at];

        // only the main rules see records
        if (rule->kind != D_AWK_RULE_MAIN)
        {
            continue;
        }

        bool matched = true;

        // a range is entered by its first pattern and left by its second
        if (rule->pattern_end)
        {
            if (!rule->active)
            {
                rule->active = d_internal_truth(_in,
                                                rule->pattern);
                matched      = rule->active;

                // a range whose ends both match on one record is one record
                if ((rule->active) &&
                    (d_internal_truth(_in,
                                      rule->pattern_end)))
                {
                    rule->active = false;
                }
            }
            else
            {
                matched = true;

                // the closing pattern is tested on every later record
                if (d_internal_truth(_in,
                                     rule->pattern_end))
                {
                    rule->active = false;
                }
            }
        }
        else if (rule->pattern)
        {
            matched = d_internal_truth(_in,
                                       rule->pattern);
        }

        // abandon the record when a pattern raised an error
        if (_in->flow == D_INTERNAL_FLOW_ERROR)
        {
            return false;
        }

        // a rule that does not match contributes nothing
        if (!matched)
        {
            continue;
        }

        // a rule with no action prints the record
        if (!rule->action)
        {
            // abandon the record when the record could not be rebuilt
            if (!d_internal_ensure_record(_in))
            {
                return false;
            }

            const char* const ors = d_internal_special(_in,
                                                       "ORS",
                                                       "\n");

            // abandon the record when the sink refused it
            if ( (!d_internal_put(_in,
                                  stdout,
                                  _in->record,
                                  _in->record_length)) ||
                 (!d_internal_put(_in,
                                  stdout,
                                  ors,
                                  strlen(ors))) )
            {
                return false;
            }

            continue;
        }

        // abandon the record when the action failed
        if (!d_internal_exec(_in,
                             rule->action))
        {
            return false;
        }

        // next abandons the remaining rules for this record only
        if (_in->flow == D_INTERNAL_FLOW_NEXT)
        {
            _in->flow = D_INTERNAL_FLOW_NONE;
            break;
        }

        // exit and errors propagate out of the main loop
        if (_in->flow != D_INTERNAL_FLOW_NONE)
        {
            break;
        }
    }

    return (_in->flow != D_INTERNAL_FLOW_ERROR);
}


//==============================================================================
// 12. PUBLIC INTERFACE
//==============================================================================

/*
d_awk_interp_new
  Creates an interpreter over a parsed program.
  Long as each special variable POSIX defines is given its default here, one
after another, with ARGV.
*/
struct dj_awk_interp*
d_awk_interp_new(
    struct dj_awk_program* _program
)
{
    // parameter validation first
    if (!_program)
    {
        return NULL;
    }

    struct dj_awk_interp* interp = calloc(1,
                                          sizeof(*interp));

    // abandon the allocation when the handle could not be held
    if (!interp)
    {
        return NULL;
    }

    interp->program          = _program;
    interp->call_depth_limit = D_AWK_CALL_DEPTH_DEFAULT;
    interp->stack_budget     = D_AWK_STACK_BUDGET_DEFAULT;
    interp->globals          = d_awk_array_new();

    // abandon the allocation when the globals could not be held
    if (!interp->globals)
    {
        free(interp);

        return NULL;
    }

    // the special variables start at their documented defaults
    (void)d_awk_value_set_string(d_internal_cell(interp,
                                                 "FS"),
                                 " ",
                                 1u);
    (void)d_awk_value_set_string(d_internal_cell(interp,
                                                 "OFS"),
                                 " ",
                                 1u);
    (void)d_awk_value_set_string(d_internal_cell(interp,
                                                 "ORS"),
                                 "\n",
                                 1u);
    (void)d_awk_value_set_string(d_internal_cell(interp,
                                                 "RS"),
                                 "\n",
                                 1u);
    (void)d_awk_value_set_string(d_internal_cell(interp,
                                                 "SUBSEP"),
                                 "\034",
                                 1u);
    (void)d_awk_value_set_string(d_internal_cell(interp,
                                                 "CONVFMT"),
                                 "%.6g",
                                 4u);
    (void)d_awk_value_set_string(d_internal_cell(interp,
                                                 "OFMT"),
                                 "%.6g",
                                 4u);
    d_awk_value_set_number(d_internal_cell(interp,
                                           "NR"),
                           0.0);
    d_awk_value_set_number(d_internal_cell(interp,
                                           "FNR"),
                           0.0);
    d_awk_value_set_number(d_internal_cell(interp,
                                           "RSTART"),
                           0.0);
    d_awk_value_set_number(d_internal_cell(interp,
                                           "RLENGTH"),
                           -1.0);

    // ARGV[0] names the interpreter, as POSIX specifies; the operands follow
    struct dj_awk_array* const argv = d_internal_array(interp,
                                                       "ARGV");

    // abandon the allocation when ARGV could not be created
    if (!argv)
    {
        d_awk_interp_free(interp);

        return NULL;
    }

    (void)d_awk_value_set_input(d_awk_array_lookup(argv,
                                                   "0",
                                                   1u),
                                "awk",
                                3u);
    d_awk_value_set_number(d_internal_cell(interp,
                                           "ARGC"),
                           1.0);
    interp->argv_at = 1u;

    srand(0);

    return interp;
}

/*
d_awk_interp_free
  Releases an interpreter and everything it owns.
*/
void
d_awk_interp_free(
    struct dj_awk_interp* _interp
)
{
    if (_interp)
    {
        // the source releases what it owns before the interpreter goes away
        if ( (_interp->source)          &&
             (_interp->source->release) )
        {
            _interp->source->release(_interp->source->user);
        }

        // a file still open at teardown is closed here
        if ( (_interp->stream)       &&
             (_interp->stream_owned) )
        {
            (void)fclose(_interp->stream);
        }

        for (size_t at = 0; at < _interp->field_capacity; ++at)
        {
            d_awk_value_free(_interp->fields[at]);
        }

        for (size_t at = 0; at < _interp->owned_count; ++at)
        {
            d_awk_array_free(_interp->owned[at]);
        }

        for (size_t at = 0; at < _interp->pool_count; ++at)
        {
            d_awk_value_free(_interp->pool[at]);
        }

        for (size_t at = 0; at < _interp->input_count; ++at)
        {
            free(_interp->inputs[at]);
        }

        // a text's bytes are the host's; only its name is ours
        for (size_t at = 0; at < _interp->text_count; ++at)
        {
            free(_interp->texts[at].name);
        }

        free(_interp->texts);

        // a stream the program left open is closed at teardown
        while (_interp->stream_count > 0)
        {
            struct dj_internal_stream* const stream =
                &_interp->streams[--_interp->stream_count];
            const bool pipe =
                ( (stream->kind == D_INTERNAL_STREAM_IN_PIPE) ||
                  (stream->kind == D_INTERNAL_STREAM_OUT_PIPE) );

            if ( (stream->handle != stdin)   &&
                 (stream->handle != stdout)  &&
                 (stream->handle != stderr) )
            {
                if (pipe)
                {
                    (void)pclose(stream->handle);
                }
                else
                {
                    (void)fclose(stream->handle);
                }
            }

            free(stream->name);
            free(stream->ahead.bytes);
        }

        free(_interp->streams);
        free(_interp->read_buffer);
        free(_interp->ahead.bytes);
        d_regex_free(_interp->rs_regex);
        free(_interp->rs_pattern);
        free(_interp->split_fs);
        free(_interp->rebuild_ofs);
        free(_interp->hosts);

        d_awk_value_free(_interp->retval);
        d_awk_array_free(_interp->globals);
        free(_interp->fields);
        free(_interp->owned);
        free(_interp->pool);
        free(_interp->inputs);
        free(_interp->frames);
        free(_interp->record);
        free(_interp);
    }

    return;
}

/**
 * @brief Reports whether a byte may stand in an awk name: a letter of the
 *        portable character set or an underscore anywhere, a digit anywhere but
 *        first.
 *
 * @param[in] _byte   the byte.
 * @param[in] _first  whether it is the first byte of the name.
 * @return true if so; false otherwise.
 *
 * The ranges are spelled out, so the answer does not follow the C locale as
 * isalpha would.
 */
static
bool
d_internal_is_name_byte(
    char _byte,
    bool _first
)
{
    return ( (_byte == '_')      ||
             ( (_byte >= 'a') &&
               (_byte <= 'z') )  ||
             ( (_byte >= 'A') &&
               (_byte <= 'Z') )  ||
             ( (!_first)       &&
               (_byte >= '0')  &&
               (_byte <= '9') ) );
}

/*
d_awk_interp_assign
  An operand is an assignment only when what precedes its first `=` is a name,
as POSIX says; `dir/x=y.txt` is a file.  The value is decoded by the scanner's
own decoder before the numeric string test sees it.
*/
bool
d_awk_interp_assign(
    struct dj_awk_interp* _interp,
    const char*           _text
)
{
    // parameter validation first
    if ( (!_interp) ||
         (!_text) )
    {
        return false;
    }

    size_t name_length = 0;

    // the name runs up to the first byte that cannot stand in one
    while (d_internal_is_name_byte(_text[name_length],
                                   (name_length == 0)))
    {
        name_length++;
    }

    // anything but `=` after a name makes the text no assignment
    if ( (name_length == 0) ||
         (_text[name_length] != '=') )
    {
        return false;
    }

    const char* const value        = &_text[name_length + 1u];
    const size_t      value_length = strlen(value);

    char* const name    = malloc(name_length + 1u);
    char* const decoded = malloc(value_length + 1u);
    bool        ok      = ( (name)    &&
                            (decoded) );

    if (ok)
    {
        memcpy(name,
               _text,
               name_length);
        name[name_length] = '\0';

        const size_t decoded_length = d_awk_unescape(value,
                                                     value_length,
                                                     decoded);

        struct dj_awk_value* const cell = d_internal_cell(_interp,
                                                          name);

        ok = ( (cell)                                  &&
               (d_awk_value_set_input(cell,
                                      decoded,
                                      decoded_length)) );
    }

    free(name);
    free(decoded);

    return ok;
}

/*
d_awk_interp_set_variable
  The name is checked as d_awk_interp_assign checks one, but whole: every byte
of it must stand in a name, since nothing follows it.  The value is not
decoded; it passes the numeric string test as it stands.
*/
bool
d_awk_interp_set_variable(
    struct dj_awk_interp* _interp,
    const char*           _name,
    const char*           _value,
    size_t                _length
)
{
    // parameter validation first
    if ( (!_interp)  ||
         (!_name)    ||
         ( (!_value)     &&
           (_length > 0) ) )
    {
        return false;
    }

    size_t name_length = 0;

    while (d_internal_is_name_byte(_name[name_length],
                                   (name_length == 0)))
    {
        name_length++;
    }

    // a name is name bytes to its end, and at least one
    if ( (name_length == 0) ||
         (_name[name_length] != '\0') )
    {
        return false;
    }

    struct dj_awk_value* const cell = d_internal_cell(_interp,
                                                      _name);

    return ( (cell)                           &&
             (d_awk_value_set_input(cell,
                                    (_value) ? _value : "",
                                    _length)) );
}

/*
d_awk_interp_add_input
  Appends a file operand to the input list.
*/
bool
d_awk_interp_add_input(
    struct dj_awk_interp* _interp,
    const char*           _path
)
{
    // parameter validation first
    if ( (!_interp) ||
         (!_path) )
    {
        return false;
    }

    struct dj_awk_array* const argv = d_internal_array(_interp,
                                                       "ARGV");
    struct dj_awk_value* const argc = d_internal_cell(_interp,
                                                      "ARGC");

    // report the failure rather than dropping the operand
    if ( (!argv) ||
         (!argc) )
    {
        return false;
    }

    char      key[32] = {0};
    const int written = snprintf(key,
                                 sizeof(key),
                                 "%d",
                                 d_internal_star(d_awk_value_number(argc)));

    struct dj_awk_value* const slot = d_awk_array_lookup(argv,
                                                         key,
                                                         (size_t)written);

    // report the failure rather than leaving a gap in ARGV
    if (!slot)
    {
        return false;
    }

    // an operand is input-derived, so a numeric one compares numerically
    if (!d_awk_value_set_input(slot,
                               _path,
                               strlen(_path)))
    {
        return false;
    }

    d_awk_value_set_number(argc,
                           d_awk_value_number(argc) + 1.0);

    return true;
}

/*
d_awk_interp_add_text
  The text's entry is an ordinary ARGV operand holding its name, so a program
sees it as it sees a file; the table beside ARGV is what makes it a text when
the walk reaches it.  The table grows before the entry is added, so a failure
of either leaves neither.
*/
bool
d_awk_interp_add_text(
    struct dj_awk_interp* _interp,
    const char*           _name,
    const char*           _text,
    size_t                _length
)
{
    // parameter validation first
    if ( (!_interp)          ||
         (!_name)            ||
         (_name[0] == '\0')  ||
         ( (!_text)      &&
           (_length > 0) ) )
    {
        return false;
    }

    // grow the table when it is full
    if (_interp->text_count == _interp->text_capacity)
    {
        const size_t capacity = (_interp->text_capacity == 0)
                              ? 4u
                              : (_interp->text_capacity * 2u);

        struct dj_internal_text* const grown =
            realloc(_interp->texts,
                    capacity * sizeof(*grown));

        // report the failure with nothing added
        if (!grown)
        {
            return false;
        }

        _interp->texts         = grown;
        _interp->text_capacity = capacity;
    }

    const size_t size = strlen(_name) + 1u;
    char* const  name = malloc(size);

    // report the failure with nothing added
    if (!name)
    {
        return false;
    }

    memcpy(name,
           _name,
           size);

    // the entry is ARGV's next, which ARGC counts once it is added
    if (!d_awk_interp_add_input(_interp,
                                _name))
    {
        free(name);

        return false;
    }

    const double                   argc =
        d_awk_value_number(d_internal_cell(_interp,
                                           "ARGC"));
    struct dj_internal_text* const text =
        &_interp->texts[_interp->text_count++];

    text->name   = name;
    text->bytes  = (_text) ? _text : "";
    text->length = _length;
    text->argv   = (size_t)argc - 1u;

    return true;
}

/*
d_awk_interp_set_output
  The sink is copied, so the caller's descriptor need not outlive the call;
its user pointer must outlive the run.
*/
bool
d_awk_interp_set_output(
    struct dj_awk_interp*     _interp,
    const struct dj_awk_sink* _sink
)
{
    // parameter validation first
    if ( (!_interp)          ||
         ( (_sink)         &&
           (!_sink->write) ) )
    {
        return false;
    }

    // no sink gives standard output back
    if (!_sink)
    {
        _interp->output.user  = NULL;
        _interp->output.write = NULL;
        _interp->output.flush = NULL;

        return true;
    }

    _interp->output = *_sink;

    return true;
}

/*
d_awk_interp_set_error_output
  As d_awk_interp_set_output, for standard error: the sink is copied, and its
user pointer must outlive the run.
*/
bool
d_awk_interp_set_error_output(
    struct dj_awk_interp*     _interp,
    const struct dj_awk_sink* _sink
)
{
    // parameter validation first
    if ( (!_interp)          ||
         ( (_sink)         &&
           (!_sink->write) ) )
    {
        return false;
    }

    // no sink gives standard error back
    if (!_sink)
    {
        _interp->error_output.user  = NULL;
        _interp->error_output.write = NULL;
        _interp->error_output.flush = NULL;

        return true;
    }

    _interp->error_output = *_sink;

    return true;
}

/*
d_awk_interp_set_poll
  Gives the run a function to ask, every D_AWK_POLL_EVERY statements, whether
it goes on: false stops it as a runtime error, "the run was stopped", and END
does not run.  NULL asks nothing, the default.
*/
bool
d_awk_interp_set_poll(
    struct dj_awk_interp* _interp,
    dj_awk_fn_poll        _poll,
    void*                 _user
)
{
    // parameter validation first
    if (!_interp)
    {
        return false;
    }

    _interp->poll       = _poll;
    _interp->poll_user  = _user;
    _interp->poll_count = 0u;

    return true;
}

/*
d_awk_interp_set_limits
  Sets the call limits.  Zero for either means "keep the current value", so
a host can change one without knowing the other.
*/
bool
d_awk_interp_set_limits(
    struct dj_awk_interp* _interp,
    size_t                _call_depth,
    size_t                _stack_budget
)
{
    // parameter validation first
    if (!_interp)
    {
        return false;
    }

    if (_call_depth > 0)
    {
        _interp->call_depth_limit = _call_depth;
    }

    if (_stack_budget > 0)
    {
        _interp->stack_budget = _stack_budget;
    }

    return true;
}

/*
d_awk_interp_set_source
  Installs a record source in place of RS splitting.  The descriptor is
borrowed, not copied, so it must outlive the interpreter; its `release` is
called at teardown.  Refusing a NULL `next_record` matters because an empty
input and an unwired source are indistinguishable once the loop starts, and
only one of them is a bug worth reporting.
*/
bool
d_awk_interp_set_source(
    struct dj_awk_interp* _interp,
    struct dj_awk_source* _source
)
{
    // parameter validation first
    if (!_interp)
    {
        return false;
    }

#ifdef D_AWK_STRICT_POSIX

    (void)_source;

    return d_internal_fail(_interp,
                           "record sources are refused under strict POSIX");

#else

    // a source without a reader is a wiring bug, not an empty input
    if ( (_source)               &&
         (!_source->next_record) )
    {
        return d_internal_fail(_interp,
                               "record source has no reader");
    }

    _interp->source = _source;

    return true;

#endif  // D_AWK_STRICT_POSIX
}

/*
d_awk_interp_add_functions
  The table grows by the extension's count at once, and every name is checked
before any is added, so a refused extension leaves nothing of itself behind.
*/
bool
d_awk_interp_add_functions(
    struct dj_awk_interp*              _interp,
    const struct dj_awk_host_function* _functions,
    size_t                             _count,
    void*                              _user
)
{
    // parameter validation first
    if ( (!_interp)       ||
         ( (!_functions) &&
           (_count > 0) ) )
    {
        return false;
    }

#ifdef D_AWK_STRICT_POSIX

    (void)_user;

    return d_internal_fail(_interp,
                           "host functions are refused under strict POSIX");

#else

    // a name taken already, or a descriptor that cannot be called, is
    // refused before anything is added
    for (size_t at = 0; at < _count; ++at)
    {
        // a descriptor without a name or a body is a wiring bug
        if ( (!_functions[at].name) ||
             (!_functions[at].call) )
        {
            return d_internal_fail(_interp,
                                   "host function has no name or "
                                   "no implementation");
        }

        for (size_t held = 0; held < _interp->host_count; ++held)
        {
            // two extensions defining one name would make the call ambiguous
            if (strcmp(_interp->hosts[held].function->name,
                       _functions[at].name) == 0)
            {
                return d_internal_fail_about(_interp,
                                             "host function defined twice",
                                             _functions[at].name);
            }
        }
    }

    // grow the table when the extension's functions do not fit
    if ((_interp->host_count + _count) > _interp->host_capacity)
    {
        const size_t capacity = _interp->host_count + _count;

        struct dj_internal_host* const grown =
            realloc(_interp->hosts,
                    capacity * sizeof(*grown));

        // report the failure rather than adding half an extension
        if (!grown)
        {
            return d_internal_fail(_interp,
                                   "out of memory");
        }

        _interp->hosts         = grown;
        _interp->host_capacity = capacity;
    }

    for (size_t at = 0; at < _count; ++at)
    {
        _interp->hosts[_interp->host_count].function = &_functions[at];
        _interp->hosts[_interp->host_count].user     = _user;
        _interp->host_count++;
    }

    return true;

#endif  // D_AWK_STRICT_POSIX
}

/*
d_awk_interp_set_environ
  Fills ENVIRON from a `name=value` vector.
*/
bool
d_awk_interp_set_environ(
    struct dj_awk_interp* _interp,
    char* const*          _vars
)
{
    // parameter validation first
    if ( (!_interp) ||
         (!_vars) )
    {
        return false;
    }

    struct dj_awk_array* const array = d_internal_array(_interp,
                                                        "ENVIRON");

    // abandon the fill when ENVIRON could not be created
    if (!array)
    {
        return false;
    }

    for (size_t at = 0; _vars[at]; ++at)
    {
        const char* const split = strchr(_vars[at],
                                         '=');

        // an entry without an equals sign is not a binding
        if (!split)
        {
            continue;
        }

        struct dj_awk_value* const slot =
            d_awk_array_lookup(array,
                               _vars[at],
                               (size_t)(split - _vars[at]));

        // an entry that cannot be stored is skipped rather than fatal
        if (slot)
        {
            (void)d_awk_value_set_input(slot,
                                        split + 1,
                                        strlen(split + 1));
        }
    }

    return true;
}

/*
d_awk_interp_run
  Runs BEGIN, then the main rules over every record, then END.
NOTE:
  The record loop is skipped entirely when the program has no main or END
  rule, which is what lets `dawk 'BEGIN { ... }'` finish without reading
  standard input.
  Long as BEGIN, the record loop, END and the output's flush each run here in
the order awk requires.
*/
int
d_awk_interp_run(
    struct dj_awk_interp* _interp
)
{
    // parameter validation first
    if (!_interp)
    {
        return 2;
    }

#ifdef UINTPTR_MAX
    // every call this run makes is measured from here
    volatile char marker = 0;

    _interp->stack_base = (uintptr_t)&marker;
#endif

    for (size_t at = 0; at < _interp->program->rule_count; ++at)
    {
        // only the BEGIN rules run before any input is read
        if (_interp->program->rules[at].kind != D_AWK_RULE_BEGIN)
        {
            continue;
        }

        (void)d_internal_exec(_interp,
                              _interp->program->rules[at].action);

        // exit and errors skip the remaining BEGIN rules
        if (_interp->flow != D_INTERNAL_FLOW_NONE)
        {
            break;
        }
    }

    bool wants_input = false;

    for (size_t at = 0; at < _interp->program->rule_count; ++at)
    {
        const enum dj_awk_rule_kind kind = _interp->program->rules[at].kind;

        // a main or END rule is a reason to read the input
        if (kind != D_AWK_RULE_BEGIN)
        {
            wants_input = true;
            break;
        }
    }

    // the record loop runs only when some rule could observe a record
    if ( (wants_input)                            &&
         (_interp->flow != D_INTERNAL_FLOW_EXIT)  &&
         (_interp->flow != D_INTERNAL_FLOW_ERROR) )
    {
        size_t length = 0;

        while (d_internal_next_record(_interp,
                                      &length))
        {
            // abandon the loop when the record could not be stored
            if (!d_internal_set_record(_interp,
                                       _interp->read_buffer,
                                       length))
            {
                break;
            }

            struct dj_awk_value* const nr  = d_internal_cell(_interp,
                                                             "NR");
            struct dj_awk_value* const fnr = d_internal_cell(_interp,
                                                             "FNR");

            d_awk_value_set_number(nr,
                                   d_awk_value_number(nr) + 1.0);
            d_awk_value_set_number(fnr,
                                   d_awk_value_number(fnr) + 1.0);

            // abandon the loop when a rule failed
            if (!d_internal_run_rules(_interp))
            {
                break;
            }

            // exit leaves the record loop but still runs END
            if (_interp->flow != D_INTERNAL_FLOW_NONE)
            {
                break;
            }
        }
    }

    const bool exiting = (_interp->flow == D_INTERNAL_FLOW_EXIT);

    // an exit clears the transfer so END can still run, as awk requires
    if (exiting)
    {
        _interp->flow = D_INTERNAL_FLOW_NONE;
    }

    if (_interp->flow != D_INTERNAL_FLOW_ERROR)
    {
        for (size_t at = 0; at < _interp->program->rule_count; ++at)
        {
            // only the END rules run after the input is exhausted
            if (_interp->program->rules[at].kind != D_AWK_RULE_END)
            {
                continue;
            }

            (void)d_internal_exec(_interp,
                                  _interp->program->rules[at].action);

            // a second exit or an error skips the remaining END rules
            if (_interp->flow != D_INTERNAL_FLOW_NONE)
            {
                break;
            }
        }
    }

    // output that could not be written is an error, whatever the program
    // asked to exit with: a status of 0 would tell a pipeline it succeeded
    const bool sunk      = (_interp->output.write != NULL);
    const bool unwritten = (sunk)
                         ? (d_internal_flush_main(_interp) != 0)
                         : ( (fflush(stdout) != 0) ||
                             (ferror(stdout)) );

    if ( (unwritten) &&
         (_interp->flow != D_INTERNAL_FLOW_ERROR) )
    {
        (void)d_internal_fail(_interp,
                              (sunk) ? "the host's sink could not flush"
                                     : "write error on standard output");
    }

    // the error sink delivers what it holds too; what it could not deliver
    // is not the run's error, as a write to standard error never is
    if (_interp->error_output.write)
    {
        (void)d_internal_flush_error(_interp);
    }

    // a runtime error reports a status of its own
    if (_interp->flow == D_INTERNAL_FLOW_ERROR)
    {
        return 2;
    }

    return _interp->exit_status;
}

/*
d_awk_interp_error
  Returns the runtime diagnostic, if any.
*/
const char*
d_awk_interp_error(
    const struct dj_awk_interp* _interp
)
{
    // parameter validation first
    if ( (!_interp)                  ||
         (_interp->error[0] == '\0') )
    {
        return NULL;
    }

    return _interp->error;
}
