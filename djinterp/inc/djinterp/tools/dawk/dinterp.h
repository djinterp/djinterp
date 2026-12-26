/*******************************************************************************
* djinterp [tools]                                                     dinterp.h
*
*   Tree-walking interpreter for the syntax tree in dparse.h.
*     Fields are split lazily: a record is not divided until a field or NF is
* read, and $0 is not rebuilt until a field is written. A program that only
* prints whole records therefore never splits one.
*     Values are owned by their container and copied on assignment, which is
* what awk's scalar semantics already are. Arrays pass by reference, and only
* through function parameters.
*     A host that runs awk inside a program of its own - a djin - can keep the
* run off the process's own streams: d_awk_interp_add_text hands it input as
* text, read as a file operand is, and d_awk_interp_set_output takes what
* print and printf write, through a sink; d_awk_interp_set_error_output takes
* what they write to "/dev/stderr", through another.
*     A host can also stop a run it no longer wants: d_awk_interp_set_poll
* gives it a function the run asks, every D_AWK_POLL_EVERY statements, whether
* to go on.
*
* HOW TO USE
* ----------
*     struct dj_awk_program* program = d_awk_parse(source, length, "prog");
*     struct dj_awk_interp*  run     = d_awk_interp_new(program);
*     int                    status  = 2;
*
*     if ( (run) &&
*          (d_awk_interp_assign(run, "FS=:")) &&
*          (d_awk_interp_add_input(run, "/etc/passwd")) )
*     {
*         status = d_awk_interp_run(run);  // 2 and d_awk_interp_error on error
*     }
*
*     d_awk_interp_free(run);
*     d_awk_program_free(program);
* A host adds texts with d_awk_interp_add_text in place of files, takes the
* output with d_awk_interp_set_output and d_awk_interp_set_error_output, and
* sets a poll with d_awk_interp_set_poll, before the run.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A run's settings are
* awk's variables, which -v and the operands assign. A djin's come from its
* frame (dframe.h).
*
* CONFIGURATION
* -------------
*   D_AWK_STRICT_POSIX, defined, refuses what POSIX does not have: a record
* source (d_awk_interp_set_source) and host functions
* (d_awk_interp_add_functions). The sinks, text input and the poll change
* nothing in the language, so it allows them. It also keeps RS to POSIX's
* rule, its first character, where otherwise an RS of more than one
* character is an extended regular expression, as gawk, mawk and the one
* true awk take it, and substr to POSIX's wording, which counts a length from
* the start as given, before the text or between two characters, where
* otherwise both are whole numbers and such a start is 1, as gawk, the one
* true awk and busybox's awk have it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dinterp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Interpreter
         1.  dj_awk_interp
         2.  D_AWK_CALL_DEPTH_DEFAULT
         3.  D_AWK_STACK_BUDGET_DEFAULT
         4.  D_AWK_POLL_EVERY
         5.  dj_awk_fn_poll
    2.  Output
         1.  dj_awk_fn_write
         2.  dj_awk_fn_flush
         3.  dj_awk_sink
2.  OPERATIONS
    ----------
    1.  Lifecycle
    2.  Configuration
    3.  Execution
    4.  Diagnostics
*/

#ifndef DJINTERP_TOOLS_DAWK_DINTERP_H
#define DJINTERP_TOOLS_DAWK_DINTERP_H 1

// std
#include <stdbool.h>   // bool
#include <stddef.h>    // size_t
// djinterp
#include "./dparse.h"  // dj_awk_program

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus

// forward declarations
struct dj_awk_source;
struct dj_awk_host_function;


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Interpreter
//------------------------------------------------------------------------------
// 1.1.1
// dj_awk_interp
//   struct: one interpreter over one parsed program.  Layout is private.
struct dj_awk_interp;

// 1.1.2
// D_AWK_CALL_DEPTH_DEFAULT
//   constant: the default cap on nested user-function calls.  A deterministic
// limit: the same program fails at the same depth everywhere.
#define D_AWK_CALL_DEPTH_DEFAULT 512u

// 1.1.3
// D_AWK_STACK_BUDGET_DEFAULT
//   constant: the default stack budget in bytes.  The call count cannot bound
// the stack on its own - a call costs from under 1 KB to nearly 4 KB of C
// stack depending on how deeply its body nests expressions - so the running
// interpreter measures its own stack use against this.  The default leaves
// headroom under the platform's default main-thread stack: 1 MB on Windows,
// 8 MB on the others.  An embedder on a smaller thread must set it lower.
#if defined(_WIN32)
    #define D_AWK_STACK_BUDGET_DEFAULT 786432u
#else
    #define D_AWK_STACK_BUDGET_DEFAULT 6291456u
#endif

// 1.1.4
// D_AWK_POLL_EVERY
//   constant: how many statements a run executes between one question to its
// host's poll and the next.  Often enough that a stop is felt at once, seldom
// enough that asking costs nothing measurable.
#define D_AWK_POLL_EVERY 4096u

// 1.1.5
// dj_awk_fn_poll
//   type: what a run asks, every D_AWK_POLL_EVERY statements, whether to go
// on; it returns false to stop the run.
typedef bool
(*dj_awk_fn_poll)(void* _user);

// 1.2    Output
//------------------------------------------------------------------------------
// 1.2.1
// dj_awk_fn_write
//   type: takes bytes print or printf wrote, never none. Returns false to
// refuse them, which stops the run as an output error.
typedef bool
(*dj_awk_fn_write)(void*       _user,
                   const char* _text,
                   size_t      _length);

// 1.2.2
// dj_awk_fn_flush
//   type: delivers what the sink holds, as fflush() asks and as the run ends.
// Returns false when it could not, which fflush() reports as -1.
typedef bool
(*dj_awk_fn_flush)(void* _user);

// 1.2.3
// dj_awk_sink
//   struct: where print and printf write when they name no file or command,
// or, for the error sink, when they name "/dev/stderr".
struct dj_awk_sink
{
    void*           user;   // handed to both
    dj_awk_fn_write write;  // takes each print's and printf's bytes
    dj_awk_fn_flush flush;  // fflush()'s; may be NULL
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Lifecycle
//------------------------------------------------------------------------------
/**
 * @brief Creates an interpreter over a parsed program.
 *
 * @param[in] _program  the program to run; borrowed, not owned.
 * @return The interpreter, or NULL on failure.
 */
struct dj_awk_interp*
d_awk_interp_new(
    struct dj_awk_program* _program
);

/**
 * @brief Releases an interpreter and everything it owns.
 *
 * @param[in,out] _interp  the interpreter to release; may be NULL.
 */
void
d_awk_interp_free(
    struct dj_awk_interp* _interp
);

// 2.2    Configuration
//------------------------------------------------------------------------------
// an assignment given with -v, or as a file operand of the form name=value,
// is input-derived text and therefore obeys the numeric string rule.
/**
 * @brief Applies a `name=value` assignment, as -v and an operand give one.
 *
 * @note The value's escape sequences are decoded as a string literal's are,
 *       as POSIX has it, so the operand `x='a\nz'` assigns a newline.
 *
 * @param[in,out] _interp  the interpreter.
 * @param[in]     _text    a name - a letter or an underscore, then letters,
 *                         digits and underscores - then `=` and the value.
 * @return `true` if the assignment was applied; `false` if `_text` is not an
 *         assignment, which makes an operand a file name, or if memory ran
 *         out.
 */
bool
d_awk_interp_assign(
    struct dj_awk_interp* _interp,
    const char*           _text
);

/**
 * @brief Assigns a global variable a value as it is given: no escape is
 *        decoded, where d_awk_interp_assign decodes them.
 *
 * @note The value is input-derived text, as an assignment's is, so it obeys
 *       the numeric string rule: "10" compares as a number.
 *
 * @param[in,out] _interp  the interpreter.
 * @param[in]     _name    a name, as d_awk_interp_assign takes one.
 * @param[in]     _value   the value's bytes; may hold a NUL.
 * @param[in]     _length  how many there are.
 * @return `true` if the variable was assigned; `false` if `_name` is not a
 *         name, `_value` is NULL with a length, or memory ran out.
 */
bool
d_awk_interp_set_variable(
    struct dj_awk_interp* _interp,
    const char*           _name,
    const char*           _value,
    size_t                _length
);

/**
 * @brief Appends a file operand to the input list.
 *
 * @param[in] _interp  the interpreter.
 * @param[in] _path    the path to append.
 * @return true if the path was appended; false otherwise.
 */
bool
d_awk_interp_add_input(
    struct dj_awk_interp* _interp,
    const char*           _path
);

/**
 * @brief Adds a text to the input, read as a file operand is.
 *
 * @note The text takes its turn among the operands d_awk_interp_add_input
 *       adds, as the next ARGV entry, which holds `_name`; it is read there,
 *       split by RS as a file is, with FILENAME `_name` and FNR counting
 *       within it. A program that deletes or changes that entry before it is
 *       reached deletes or changes the operand, as for a file. getline reads
 *       it only as the main input: `getline < name` opens a file.
 * @note A record source (d_awk_interp_set_source) replaces the main input,
 *       texts included.
 *
 * @param[in,out] _interp  the interpreter.
 * @param[in]     _name    its name, not empty; copied.
 * @param[in]     _text    its bytes, borrowed: they must stay valid until the
 *                         run ends; may be NULL when `_length` is 0.
 * @param[in]     _length  how many there are.
 * @return `true` if the text was added; `false` if a name or the text is
 *         missing, or memory ran out, with nothing added.
 */
bool
d_awk_interp_add_text(
    struct dj_awk_interp* _interp,
    const char*           _name,
    const char*           _text,
    size_t                _length
);

/**
 * @brief Sends what print and printf write to a sink, in place of standard
 *        output.
 *
 * @note To the sink go: print and printf with no redirection, and with one
 *       to "/dev/stdout"; and the action of a rule that has none. fflush()
 *       and fflush("/dev/stdout") call its flush, and so does the run's end,
 *       as it flushes standard output. A redirection to a file, to a command
 *       or to "/dev/stderr" goes where it says.
 * @note It changes nothing in the language, so D_AWK_STRICT_POSIX allows it.
 *
 * @param[in,out] _interp  the interpreter.
 * @param[in]     _sink    the sink, copied; NULL gives standard output back.
 * @return `true` if the sink was set; `false` for no interpreter, or a sink
 *         with no write.
 */
bool
d_awk_interp_set_output(
    struct dj_awk_interp*     _interp,
    const struct dj_awk_sink* _sink
);

/**
 * @brief Sends what print and printf write to "/dev/stderr" to a sink, in
 *        place of standard error.
 *
 * @note To the sink go print and printf with a redirection to "/dev/stderr";
 *       fflush() and fflush("/dev/stderr") call its flush, and so does the
 *       run's end. A sink that refuses a write stops the run as an error, as
 *       the output sink's does; a flush that fails at the run's end does not,
 *       since nothing written to standard error decides a run's status.
 * @note A command the program runs, with system() or through a pipe, is
 *       another program, and writes to the process's own standard error.
 * @note It changes nothing in the language, so D_AWK_STRICT_POSIX allows it.
 *
 * @param[in,out] _interp  the interpreter.
 * @param[in]     _sink    the sink, copied; NULL gives standard error back.
 * @return `true` if the sink was set; `false` for no interpreter, or a sink
 *         with no write.
 */
bool
d_awk_interp_set_error_output(
    struct dj_awk_interp*     _interp,
    const struct dj_awk_sink* _sink
);

/**
 * @brief Fills ENVIRON from a `name=value` vector.
 *
 * @param[in] _interp  the interpreter.
 * @param[in] _vars    the vector, terminated by a NULL entry; not named
 *                     _environ, which MinGW-w64's <stdlib.h> defines as a
 *                     macro.
 * @return true if ENVIRON was filled; false otherwise.
 */
bool
d_awk_interp_set_environ(
    struct dj_awk_interp* _interp,
    char* const*          _vars
);

/**
 * @brief Installs a record source in place of RS splitting.
 *
 * @note The descriptor is borrowed, not copied, so it must outlive the
 *       interpreter; its `release` is called at teardown.
 *
 * @param[in,out] _interp  the interpreter.
 * @param[in]     _source  the source.
 * @return true when installed; false for a missing interpreter or a source
 *         without a `next_record`.
 */
bool
d_awk_interp_set_source(
    struct dj_awk_interp* _interp,
    struct dj_awk_source* _source
);

/**
 * @brief Sets the call limits; zero for either keeps its current value.
 *
 * @param[in,out] _interp        the interpreter.
 * @param[in]     _call_depth    how deep calls may nest; 0 keeps the current
 *                               depth.
 * @param[in]     _stack_budget  how many bytes of stack a run may use; 0 keeps
 *                               the current budget.
 * @return true when set; false for a missing interpreter.
 */
bool
d_awk_interp_set_limits(
    struct dj_awk_interp* _interp,
    size_t                _call_depth,
    size_t                _stack_budget
);

/**
 * @brief Gives a run a function to ask, every D_AWK_POLL_EVERY statements,
 *        whether it goes on.
 *
 * @note A front end's Stop button, a time limit: false stops the run as a
 *       runtime error, "the run was stopped", and END does not run.
 * @note It changes nothing in the language, so D_AWK_STRICT_POSIX allows it.
 *
 * @param[in,out] _interp  the interpreter.
 * @param[in]     _poll    the function; NULL asks nothing, the default.
 * @param[in]     _user    handed to it each time.
 * @return `true`, or `false` when `_interp` is NULL.
 */
bool
d_awk_interp_set_poll(
    struct dj_awk_interp* _interp,
    dj_awk_fn_poll        _poll,
    void*                 _user
);

/**
 * @brief Adds an extension's host functions, which a program then calls by
 *        name as it calls its own.
 *
 * @note A function the program defines itself wins over a host function of
 *       the same name. Under D_AWK_STRICT_POSIX every call is refused.
 *
 * @param[in,out] _interp     the interpreter.
 * @param[in]     _functions  the descriptors, borrowed: they must outlive
 *                            the interpreter, as a static table does.
 * @param[in]     _count      how many descriptors there are.
 * @param[in]     _user       handed to every one of them when it is called.
 * @return `true` if every function was added; `false` if a name was taken
 *         already, a descriptor is incomplete, or memory ran out, with none
 *         of them added and the error recorded.
 */
bool
d_awk_interp_add_functions(
    struct dj_awk_interp*              _interp,
    const struct dj_awk_host_function* _functions,
    size_t                             _count,
    void*                              _user
);

// 2.3    Execution
//------------------------------------------------------------------------------
/**
 * @brief Runs BEGIN, then the main rules over every record, then END.
 *
 * @note The record loop is skipped entirely when the program has no main or END
 *       rule, which is what lets `dawk 'BEGIN { ... }'` finish without reading
 *       standard input.
 *
 * @param[in,out] _interp  the interpreter.
 * @return The exit status the program requested, or 2 on a runtime error.
 */
int
d_awk_interp_run(
    struct dj_awk_interp* _interp
);

// 2.4    Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief The runtime diagnostic, if any.
 *
 * @param[in] _interp  the interpreter.
 * @return The diagnostic, or NULL when none was recorded.
 */
const char*
d_awk_interp_error(
    const struct dj_awk_interp* _interp
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TOOLS_DAWK_DINTERP_H
