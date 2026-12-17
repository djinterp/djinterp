/*******************************************************************************
* djinterp [tools]                                                 dhost_cmake.c
*
* Definitions for the declarations in dhost_cmake.h.
*   Each file open is a dcmake document; its handle is its place in the list
* of files, from 1, and a file closed keeps its place, empty, so a handle to
* it names nothing rather than another file. What a file holds is read from
* the document's records as they are now, each field by its name; a change
* is the document's, which keeps it or says why not.
*
*
* path:      /src/djinterp/tools/dawk/ext/cmake/dhost_cmake.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.15
*******************************************************************************/
#include "../../../../../../inc/djinterp/tools/dawk/ext/cmake/dhost_cmake.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, calloc, free
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/tools/dawk/dhost.h"                 // dj_awk_host_function
#include "../../../../../../inc/djinterp/tools/dawk/dvalue.h"                // d_awk_value_text
#include "../../../../../../inc/djinterp/tools/dawk/ext/cmake/dcmake.h"      // dj_cmake
#include "../../../../../../inc/djinterp/tools/dawk/ext/cmake/dcmake_doc.h"  // dj_cmake_doc


//==============================================================================
// 1.  INTERNAL TYPES
//==============================================================================

// 1.1    Extension
//------------------------------------------------------------------------------
// 1.1.1
// dj_host_cmake
//   struct: the files, open or closed, and the last failure.
struct dj_host_cmake
{
    struct dj_cmake_doc** files;
    size_t                file_count;
    size_t                file_capacity;
    char                  error[512];
};

// 1.1.2
// D_INTERNAL_CALL_VALUES
//   constant: the most values cmake_call writes, as a host function takes
//   sixteen arguments and the first is the name.
#define D_INTERNAL_CALL_VALUES 15u


//==============================================================================
// 2.  HELPERS
//==============================================================================

/**
 * @brief An argument's text.
 *
 * @param[in] _value  the argument.
 * @return the text; "" for none.
 */
static
const char*
d_internal_text(
    struct dj_awk_value* _value
)
{
    return d_awk_value_text(_value,
                            NULL,
                            NULL);
}

/**
 * @brief An argument as an index from 1: a value below 1, or not a number, is
 *        0.
 *
 * @param[in] _value  the argument.
 * @return the index; 0 for one that names nothing.
 */
static
size_t
d_internal_index(
    struct dj_awk_value* _value
)
{
    const double number = d_awk_value_number(_value);

    // NaN, and anything below 1, is 0
    if (!(number >= 1.0))
    {
        return 0u;
    }

    return (number < 4294967296.0) ? (size_t)number : 0u;
}

/**
 * @brief An argument's text, copied, as the next argument's may be read over
 *        it.
 *
 * @param[in] _value  the argument.
 * @return the copy, for the caller to free; NULL when memory runs out.
 */
static
char*
d_internal_copy_arg(
    struct dj_awk_value* _value
)
{
    size_t            length = 0;
    const char* const text   = d_awk_value_text(_value,
                                                NULL,
                                                &length);
    char* const       copy   = malloc(length + 1u);

    // a copy that cannot be made is NULL
    if (copy)
    {
        memcpy(copy,
               text,
               length);
        copy[length] = '\0';
    }

    return copy;
}

/**
 * @brief Gives -1 for a failure a program can recover from, cmake_error()
 *        saying why.
 *
 * @param[in,out] _host  the extension's state.
 * @param[out]    _out   receives -1.
 * @param[in]     _why   why, as cmake_error() gives it.
 * @return true, always: the failure is the program's to see, not a runtime
 *         error.
 */
static
bool
d_internal_fail(
    struct dj_host_cmake* _host,
    struct dj_awk_value*  _out,
    const char*           _why
)
{
    // a reason already given stays; another is copied
    if (_why != _host->error)
    {
        (void)snprintf(_host->error,
                       sizeof(_host->error),
                       "%s",
                       ( (_why)            &&
                         (_why[0] != '\0') ) ? _why : "failed");
    }
    else if (_host->error[0] == '\0')
    {
        (void)snprintf(_host->error,
                       sizeof(_host->error),
                       "failed");
    }

    d_awk_value_set_number(_out,
                           -1.0);

    return true;
}

/**
 * @brief Gives a string.
 *
 * @param[out] _out   receives the string.
 * @param[in]  _text  the text.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_set_text(
    struct dj_awk_value* _out,
    const char*          _text
)
{
    return d_awk_value_set_string(_out,
                                  (_text) ? _text : "",
                                  (_text) ? strlen(_text) : 0u);
}

/**
 * @brief Gives text of the file, which compares as a number when it looks like
 *        one, as a field does.
 *
 * @param[out] _out     receives the text.
 * @param[in]  _text    the text.
 * @param[in]  _length  the length of `_text`, in bytes.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_set_input(
    struct dj_awk_value* _out,
    const char*          _text,
    size_t               _length
)
{
    return d_awk_value_set_input(_out,
                                 _text,
                                 _length);
}

/**
 * @brief Gives a number.
 *
 * @param[out] _out     receives the number.
 * @param[in]  _number  the number.
 * @return true, always.
 */
static
bool
d_internal_set_number(
    struct dj_awk_value* _out,
    double               _number
)
{
    d_awk_value_set_number(_out,
                           _number);

    return true;
}

/**
 * @brief The file a handle names, or NULL, cmake_error() saying why.
 *
 * @param[in,out] _host    the extension's state.
 * @param[in]     _handle  the file's handle.
 * @return the file; NULL, cmake_error() saying why, for a handle that names
 *         none.
 */
static
struct dj_cmake_doc*
d_internal_file(
    struct dj_host_cmake* _host,
    struct dj_awk_value*  _handle
)
{
    const size_t handle = d_internal_index(_handle);

    // a handle in the list, to a file not closed
    if ( (handle == 0u) ||
         (handle > _host->file_count) ||
         (!_host->files[handle - 1u]) )
    {
        (void)snprintf(_host->error,
                       sizeof(_host->error),
                       "no file has the handle %s",
                       d_internal_text(_handle));

        return NULL;
    }

    return _host->files[handle - 1u];
}

/**
 * @brief A field's place among a table of names; `_count` for none.
 *
 * @param[in] _field  the field's name.
 * @param[in] _names  the table's names.
 * @param[in] _count  how many there are.
 * @return the field's place; `_count` for none.
 */
static
size_t
d_internal_field(
    const char*        _field,
    const char* const* _names,
    size_t             _count
)
{
    // each name in turn
    for (size_t at = 0u; at < _count; ++at)
    {
        // the field's
        if (strcmp(_field,
                   _names[at]) == 0)
        {
            return at;
        }
    }

    return _count;
}

/**
 * @brief Gives "" for a field not known, cmake_error() saying so.
 *
 * @param[in,out] _host   the extension's state.
 * @param[out]    _out    receives "".
 * @param[in]     _field  the field's name.
 * @return true, always.
 */
static
bool
d_internal_unknown_field(
    struct dj_host_cmake* _host,
    struct dj_awk_value*  _out,
    const char*           _field
)
{
    (void)snprintf(_host->error,
                   sizeof(_host->error),
                   "no field %s",
                   _field);

    return d_awk_value_set_string(_out,
                                  "",
                                  0u);
}

/**
 * @brief Gives 1 for a change kept, or -1 for one refused, the document saying
 *        why.
 *
 * @param[in,out] _host  the extension's state.
 * @param[out]    _out   receives 1 or -1.
 * @param[in]     _doc   the document.
 * @param[in]     _ok    whether the change was kept.
 * @return true, always.
 */
static
bool
d_internal_changed(
    struct dj_host_cmake*      _host,
    struct dj_awk_value*       _out,
    const struct dj_cmake_doc* _doc,
    bool                       _ok
)
{
    // refused: the document says why
    if (!_ok)
    {
        return d_internal_fail(_host,
                               _out,
                               d_cmake_doc_problem(_doc));
    }

    return d_internal_set_number(_out,
                                 1.0);
}

/**
 * @brief An argument's value, allocated for the caller to free; NULL when
 *        memory runs out.
 *
 * @param[in]  _cmake       the records.
 * @param[in]  _argument    the argument.
 * @param[out] _out_length  receives the value's length.
 * @return the value, for the caller to free; NULL when memory runs out.
 */
static
char*
d_internal_value_of(
    const struct dj_cmake*          _cmake,
    const struct dj_cmake_argument* _argument,
    size_t*                         _out_length
)
{
    char* const value = malloc((_argument->end - _argument->start) + 1u);

    // the value, when there is room for it
    if (value)
    {
        *_out_length = d_cmake_value(_cmake,
                                     _argument,
                                     value);
    }

    return value;
}

/**
 * @brief Items terminated one after another, given as lines: each terminator
 *        but the last a line's end.
 *
 * @param[out]    _out    receives the lines.
 * @param[in,out] _items  the items; their terminators made line ends.
 * @param[in]     _used   how many bytes the items take.
 * @param[in]     _count  how many items there are.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_lines(
    struct dj_awk_value* _out,
    char*                _items,
    size_t               _used,
    size_t               _count
)
{
    // each terminator between two items
    for (size_t at = 0;
         ( (_count > 0u)       &&
           ((at + 1u) < _used) );
         ++at)
    {
        // a line's end
        if (_items[at] == '\0')
        {
            _items[at] = '\n';
        }
    }

    return d_awk_value_set_string(_out,
                                  _items,
                                  (_count > 0u) ? (_used - 1u) : 0u);
}


//==============================================================================
// 3.  FILES
//==============================================================================

/**
 * @brief Keeps a file, and gives its handle.
 *
 * @param[in,out] _host  the extension's state.
 * @param[out]    _out   receives the file's handle, or -1 when it cannot be
 *                       kept, cmake_error() saying why.
 * @param[in,out] _doc   the document, taken: freed when it cannot be kept.
 * @return true, always.
 */
static
bool
d_internal_add_file(
    struct dj_host_cmake* _host,
    struct dj_awk_value*  _out,
    struct dj_cmake_doc*  _doc
)
{
    // room for one more
    if (_host->file_count >= _host->file_capacity)
    {
        const size_t          wanted = (_host->file_capacity > 0u)
                                           ? (_host->file_capacity * 2u) : 8u;
        struct dj_cmake_doc** grown  = realloc(_host->files,
                                               wanted * sizeof(*grown));

        // a file that cannot be kept is freed, and the handle not given
        if (!grown)
        {
            d_cmake_doc_free(_doc);

            return d_internal_fail(_host,
                                   _out,
                                   "out of memory");
        }

        _host->files         = grown;
        _host->file_capacity = wanted;
    }

    _host->files[_host->file_count++] = _doc;

    return d_internal_set_number(_out,
                                 (double)_host->file_count);
}

/**
 * @brief cmake_open(path), cmake_new(path[, text]): a file from disk, or of a
 *        text.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_open(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host     = _user;
    char                        why[512] = {0};

    (void)_count;
    (void)_problem;
    (void)_capacity;

    struct dj_cmake_doc* const doc = d_cmake_doc_read(d_internal_text(_args[0]),
                                                      why,
                                                      sizeof(why));

    // why it did not read
    if (!doc)
    {
        return d_internal_fail(host,
                               _out,
                               why);
    }

    return d_internal_add_file(host,
                               _out,
                               doc);
}

/**
 * @brief cmake_new(path[, text]): a file not yet on disk, of the text; its
 *        handle, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_new(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host     = _user;
    char* const                 path     = d_internal_copy_arg(_args[0]);
    char                        why[512] = {0};

    (void)_problem;
    (void)_capacity;

    // a path that could not be copied
    if (!path)
    {
        return d_internal_fail(host,
                               _out,
                               "out of memory");
    }

    size_t                     length = 0;
    const char* const          text   = (_count > 1u)
                                            ? d_awk_value_text(_args[1],
                                                               NULL,
                                                               &length)
                                            : "";
    struct dj_cmake_doc* const doc    = d_cmake_doc_make(path,
                                                         text,
                                                         length,
                                                         why,
                                                         sizeof(why));

    free(path);

    // why it could not be made
    if (!doc)
    {
        return d_internal_fail(host,
                               _out,
                               why);
    }

    return d_internal_add_file(host,
                               _out,
                               doc);
}

/**
 * @brief cmake_save(f[, path]): saves a file: 1 written, 0 unchanged, -1
 *        failed.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_save(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host     = _user;
    struct dj_cmake_doc* const  doc      = d_internal_file(host,
                                                           _args[0]);
    char                        why[512] = {0};

    (void)_problem;
    (void)_capacity;

    // a handle to no file
    if (!doc)
    {
        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    const enum dj_cmake_saved saved =
        d_cmake_doc_save(doc,
                         (_count > 1u)
                             ? d_internal_text(_args[1])
                             : NULL,
                         why,
                         sizeof(why));

    // why it could not be written
    if (saved == D_CMAKE_SAVE_FAILED)
    {
        return d_internal_fail(host,
                               _out,
                               why);
    }

    return d_internal_set_number(_out,
                                 (saved == D_CMAKE_SAVE_WRITTEN) ? 1.0 : 0.0);
}

/**
 * @brief cmake_close(f): closes a file: 1, or 0 for no file.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_close(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host   = _user;
    const size_t                handle = d_internal_index(_args[0]);

    (void)_count;
    (void)_problem;
    (void)_capacity;

    // a file open, freed, its place kept
    if ( (handle == 0u) ||
         (handle > host->file_count) ||
         (!host->files[handle - 1u]) )
    {
        return d_internal_set_number(_out,
                                     0.0);
    }

    d_cmake_doc_free(host->files[handle - 1u]);
    host->files[handle - 1u] = NULL;

    return d_internal_set_number(_out,
                                 1.0);
}

/**
 * @brief cmake_error(): why the last failure failed.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_error(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host = _user;

    (void)_args;
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_set_text(_out,
                               host->error);
}

// dj_internal_about
//   enum: what cmake_path ... cmake_comments give of a file.
enum dj_internal_about
{
    D_INTERNAL_ABOUT_PATH = 0,
    D_INTERNAL_ABOUT_TEXT,
    D_INTERNAL_ABOUT_CHANGES,
    D_INTERNAL_ABOUT_GENERATED,
    D_INTERNAL_ABOUT_COMMANDS,
    D_INTERNAL_ABOUT_COMMENTS
};

/**
 * @brief One fact of a file, by what is asked.
 *
 * @param[in,out] _user    the extension's state.
 * @param[in]     _handle  the file's handle.
 * @param[out]    _out     receives the fact.
 * @param[in]     _about   what is asked: the path, the text, the changes, or
 *                         whether it was generated.
 * @return true, always.
 */
static
bool
d_internal_file_fact(
    void*                  _user,
    struct dj_awk_value*   _handle,
    struct dj_awk_value*   _out,
    enum dj_internal_about _about
)
{
    struct dj_host_cmake* const      host = _user;
    const struct dj_cmake_doc* const doc  = d_internal_file(host,
                                                            _handle);

    // a handle to no file
    if (!doc)
    {
        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    size_t                       length  = 0;
    const char* const            text    = d_cmake_doc_text(doc,
                                                            &length);
    const struct dj_cmake* const records = d_cmake_doc_records(doc);

    // a table of what is asked
    switch (_about)
    {
        case D_INTERNAL_ABOUT_PATH:
            return d_internal_set_text(_out,
                                       d_cmake_doc_path(doc));

        case D_INTERNAL_ABOUT_TEXT:
            return d_awk_value_set_string(_out,
                                          text,
                                          length);

        case D_INTERNAL_ABOUT_CHANGES:
            return d_internal_set_number(_out,
                                         (double)d_cmake_doc_changes(doc));

        case D_INTERNAL_ABOUT_GENERATED:
            return d_internal_set_number(_out,
                                         d_cmake_generated(text,
                                                           length)
                                             ? 1.0 : 0.0);

        case D_INTERNAL_ABOUT_COMMANDS:
            return d_internal_set_number(_out,
                                         (double)records->command_count);

        case D_INTERNAL_ABOUT_COMMENTS:
        default:
            break;
    }

    return d_internal_set_number(_out,
                                 (double)records->comment_count);
}

/**
 * @brief cmake_path(f), cmake_text(f), cmake_changes(f), cmake_generated(f),
 *        cmake_commands(f), cmake_comments(f): what a file is, by the field
 *        each names: its path, its text, how many changes it has kept, 1 for a
 *        file CMake or a generator wrote, and how many commands and comments it
 *        holds.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_path(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_file_fact(_user,
                                _args[0],
                                _out,
                                D_INTERNAL_ABOUT_PATH);
}

/**
 * @brief cmake_text(f): the file's text.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_text(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_file_fact(_user,
                                _args[0],
                                _out,
                                D_INTERNAL_ABOUT_TEXT);
}

/**
 * @brief cmake_changes(f): how many changes the file has taken.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_changes(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_file_fact(_user,
                                _args[0],
                                _out,
                                D_INTERNAL_ABOUT_CHANGES);
}

/**
 * @brief cmake_generated(f): 1 for a file CMake or a generator wrote.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_generated(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_file_fact(_user,
                                _args[0],
                                _out,
                                D_INTERNAL_ABOUT_GENERATED);
}

/**
 * @brief cmake_commands(f): how many commands the file has.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_commands(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_file_fact(_user,
                                _args[0],
                                _out,
                                D_INTERNAL_ABOUT_COMMANDS);
}

/**
 * @brief cmake_comments(f): how many comments the file has.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_comments(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_file_fact(_user,
                                _args[0],
                                _out,
                                D_INTERNAL_ABOUT_COMMENTS);
}


//==============================================================================
// 4.  COMMANDS
//==============================================================================

/**
 * @brief The command a handle and an index name, and its file, or NULL,
 *        cmake_error() saying why.
 *
 * @param[in,out] _host     the extension's state.
 * @param[in]     _handle   the file's handle.
 * @param[in]     _index    the command's index, from 1.
 * @param[out]    _out_doc  receives its file.
 * @return the command; NULL, cmake_error() saying why, when there is none.
 */
static
const struct dj_cmake_command*
d_internal_command_at(
    struct dj_host_cmake* _host,
    struct dj_awk_value*  _handle,
    struct dj_awk_value*  _index,
    struct dj_cmake_doc** _out_doc
)
{
    struct dj_cmake_doc* const doc = d_internal_file(_host,
                                                     _handle);

    // a handle to no file
    if (!doc)
    {
        return NULL;
    }

    const struct dj_cmake* const records = d_cmake_doc_records(doc);
    const size_t                 n       = d_internal_index(_index);

    // a command the file has
    if ( (n == 0u) ||
         (n > records->command_count) )
    {
        (void)snprintf(_host->error,
                       sizeof(_host->error),
                       "the file has no command %s",
                       d_internal_text(_index));

        return NULL;
    }

    *_out_doc = doc;

    return &records->commands[n - 1u];
}

/**
 * @brief The blanks a command's line begins with.
 *
 * @param[in]  _cmake    the records.
 * @param[in]  _command  the command.
 * @param[out] _out      receives the blanks.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_indent_of(
    const struct dj_cmake*         _cmake,
    const struct dj_cmake_command* _command,
    struct dj_awk_value*           _out
)
{
    size_t line = _command->start;

    // back to the line's start
    while ( (line > 0u) &&
            (_cmake->text[line - 1u] != '\n') )
    {
        line--;
    }

    size_t end = line;

    // over its blanks
    while ( (_cmake->text[end] == ' ') ||
            (_cmake->text[end] == '\t') )
    {
        end++;
    }

    return d_awk_value_set_string(_out,
                                  &_cmake->text[line],
                                  end - line);
}

/**
 * @brief One field of a command.
 *
 * @param[in,out] _host     the extension's state.
 * @param[in]     _cmake    the records.
 * @param[in]     _command  the command.
 * @param[in]     _field    the field's name.
 * @param[out]    _out      receives the field's value.
 * @return true, always.
 *
 * Long as it is a table of the fields, each a line or two.
 */
static
bool
d_internal_command_field(
    struct dj_host_cmake*          _host,
    const struct dj_cmake*         _cmake,
    const struct dj_cmake_command* _command,
    const char*                    _field,
    struct dj_awk_value*           _out
)
{
    static const char* const fields[] =
    {
        "name", "line", "column", "end_line", "depth", "block", "role",
        "partner", "unpaired", "args", "text", "indent"
    };
    static const char* const roles[]  = { "", "open", "branch", "close" };
    const size_t             count    = sizeof(fields) / sizeof(fields[0]);

    // a table of the fields
    switch (d_internal_field(_field,
                             fields,
                             count))
    {
        case 0:
            return d_internal_set_input(_out,
                                        &_cmake->text[_command->start],
                                        _command->name_length);

        case 1:
            return d_internal_set_number(_out,
                                         (double)_command->line);

        case 2:
            return d_internal_set_number(_out,
                                         (double)_command->column);

        case 3:
            return d_internal_set_number(_out,
                                         (double)_command->end_line);

        case 4:
            return d_internal_set_number(_out,
                                         (double)_command->depth);

        case 5:
            return d_internal_set_text(_out,
                                       d_cmake_block_name(_command->block));

        case 6:
            return d_internal_set_text(_out,
                                       roles[_command->role]);

        case 7:
            return d_internal_set_number(_out,
                                         (_command->partner == D_CMAKE_NONE)
                                             ? 0.0
                                             : (double)(_command->partner +
                                                        1u));

        case 8:
            return d_internal_set_number(_out,
                                         (_command->unpaired) ? 1.0 : 0.0);

        case 9:
            return d_internal_set_number(_out,
                                         (double)_command->argument_count);

        case 10:
            return d_internal_set_input(_out,
                                        &_cmake->text[_command->start],
                                        _command->end - _command->start);

        case 11:
            return d_internal_indent_of(_cmake,
                                        _command,
                                        _out);

        default:
            break;
    }

    return d_internal_unknown_field(_host,
                                    _out,
                                    _field);
}

/**
 * @brief cmake_command(f, n, field), cmake_name(f, n) and cmake_args(f, n): one
 *        field of a command.
 *
 * @param[in,out] _user   the extension's state.
 * @param[in]     _args   the call's arguments.
 * @param[out]    _out    receives the field's value.
 * @param[in]     _field  the field's name.
 * @return true, always.
 */
static
bool
d_internal_command_common(
    void*                 _user,
    struct dj_awk_value** _args,
    struct dj_awk_value*  _out,
    const char*           _field
)
{
    struct dj_host_cmake* const          host    = _user;
    struct dj_cmake_doc*                 doc     = NULL;
    const struct dj_cmake_command* const command =
        d_internal_command_at(host,
                              _args[0],
                              _args[1],
                              &doc);

    // a command the file has
    if (!command)
    {
        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    return d_internal_command_field(host,
                                    d_cmake_doc_records(doc),
                                    command,
                                    _field,
                                    _out);
}

/**
 * @brief cmake_command(f, n, field): one field of a command: name, line,
 *        column, end_line, depth, block, role, partner, unpaired, args, text or
 *        indent.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_command(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    char* const field = d_internal_copy_arg(_args[2]);

    (void)_count;

    // the field's name, copied, as the others are read over it
    if (!field)
    {
        (void)snprintf(_problem,
                       _capacity,
                       "out of memory");

        return false;
    }

    const bool ok = d_internal_command_common(_user,
                                              _args,
                                              _out,
                                              field);

    free(field);

    return ok;
}

/**
 * @brief cmake_name(f, n): a command's name.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_name(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_command_common(_user,
                                     _args,
                                     _out,
                                     "name");
}

/**
 * @brief cmake_args(f, n): how many arguments a command has.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_args(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_command_common(_user,
                                     _args,
                                     _out,
                                     "args");
}

/**
 * @brief cmake_find(f, name[, after]): the first command after `after` - 0, the
 *        start, by default - whose name is `name`, as CMake compares names.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_find(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const      host = _user;
    const struct dj_cmake_doc* const doc  = d_internal_file(host,
                                                            _args[0]);
    char* const                      name = d_internal_copy_arg(_args[1]);

    (void)_problem;
    (void)_capacity;

    // a handle to a file, and a name copied
    if ( (!doc) ||
         (!name) )
    {
        free(name);

        return d_internal_fail(host,
                               _out,
                               (doc) ? "out of memory"
                                     : host->error);
    }

    const struct dj_cmake* const records = d_cmake_doc_records(doc);
    const size_t                 after   = (_count > 2u)
                                               ? d_internal_index(_args[2])
                                               : 0u;
    size_t                       found   = 0;

    // the first so named after the place
    for (size_t at = after;
         ( (found == 0u)                 &&
           (at < records->command_count) );
         ++at)
    {
        // a name as CMake compares names
        if (d_cmake_is(records,
                       &records->commands[at],
                       name))
        {
            found = at + 1u;
        }
    }

    free(name);

    return d_internal_set_number(_out,
                                 (double)found);
}


//==============================================================================
// 5.  ARGUMENTS
//==============================================================================

/**
 * @brief The argument a handle and two indices name, and its file, or NULL,
 *        cmake_error() saying why.
 *
 * @param[in,out] _host     the extension's state.
 * @param[in]     _args     the call's arguments: the handle, the command's
 *                          index and the argument's, each from 1.
 * @param[out]    _out_doc  receives its file.
 * @return the argument; NULL, cmake_error() saying why, when there is none.
 */
static
const struct dj_cmake_argument*
d_internal_argument_at(
    struct dj_host_cmake* _host,
    struct dj_awk_value** _args,
    struct dj_cmake_doc** _out_doc
)
{
    const struct dj_cmake_command* const command =
        d_internal_command_at(_host,
                              _args[0],
                              _args[1],
                              _out_doc);

    // a command the file has
    if (!command)
    {
        return NULL;
    }

    const size_t k = d_internal_index(_args[2]);

    // an argument it has
    if ( (k == 0u) ||
         (k > command->argument_count) )
    {
        (void)snprintf(_host->error,
                       sizeof(_host->error),
                       "command %s has no argument %s",
                       d_internal_text(_args[1]),
                       d_internal_text(_args[2]));

        return NULL;
    }

    const struct dj_cmake* const records = d_cmake_doc_records(*_out_doc);

    return &records->arguments[command->first_argument + k - 1u];
}

/**
 * @brief The arguments CMake passes for an argument, a line each: a quoted or a
 *        bracket one's value, whole; an unquoted one's text divided as a list,
 *        its empty items dropped.
 *
 * @param[in,out] _host      the extension's state.
 * @param[in]     _cmake     the records.
 * @param[in]     _argument  the argument.
 * @param[out]    _out       receives the lines.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_items(
    struct dj_host_cmake*           _host,
    const struct dj_cmake*          _cmake,
    const struct dj_cmake_argument* _argument,
    struct dj_awk_value*            _out
)
{
    const size_t span   = _argument->end - _argument->start;
    char* const  passed = malloc(span + 1u);
    char* const  items  = malloc(span + 2u);

    // room for the text and its items
    if ( (!passed) ||
         (!items) )
    {
        free(passed);
        free(items);

        return d_internal_fail(_host,
                               _out,
                               "out of memory");
    }

    const size_t length = d_cmake_passed(_cmake,
                                         _argument,
                                         passed);
    size_t       used   = 0;
    size_t       count  = 0;

    // an unquoted argument divided; another passed whole
    if (_argument->kind == D_CMAKE_UNQUOTED)
    {
        count = d_cmake_list_items(passed,
                                   length,
                                   false,
                                   items,
                                   &used);
    }
    else
    {
        memcpy(items,
               passed,
               length);
        items[length] = '\0';
        used          = length + 1u;
        count         = 1u;
    }

    const bool set = d_internal_lines(_out,
                                      items,
                                      used,
                                      count);

    free(passed);
    free(items);

    return set;
}

/**
 * @brief An argument's value, as text of the file.
 *
 * @param[in,out] _host      the extension's state.
 * @param[in]     _cmake     the records.
 * @param[in]     _argument  the argument.
 * @param[out]    _out       receives the value.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_argument_value(
    struct dj_host_cmake*           _host,
    const struct dj_cmake*          _cmake,
    const struct dj_cmake_argument* _argument,
    struct dj_awk_value*            _out
)
{
    size_t      length = 0;
    char* const value  = d_internal_value_of(_cmake,
                                             _argument,
                                             &length);

    // room for the value
    if (!value)
    {
        return d_internal_fail(_host,
                               _out,
                               "out of memory");
    }

    const bool set = d_internal_set_input(_out,
                                          value,
                                          length);

    free(value);

    return set;
}

/**
 * @brief One field of an argument.
 *
 * @param[in,out] _host      the extension's state.
 * @param[in]     _cmake     the records.
 * @param[in]     _argument  the argument.
 * @param[in]     _field     the field's name.
 * @param[out]    _out       receives the field's value.
 * @return true, always.
 *
 * Long as it is a table of the fields, each a line or two.
 */
static
bool
d_internal_argument_field(
    struct dj_host_cmake*           _host,
    const struct dj_cmake*          _cmake,
    const struct dj_cmake_argument* _argument,
    const char*                     _field,
    struct dj_awk_value*            _out
)
{
    static const char* const fields[] =
    {
        "text", "value", "items", "kind", "line", "column", "end_line",
        "legacy", "paren"
    };
    static const char* const kinds[]  = { "unquoted", "quoted", "bracket" };
    const size_t             count    = sizeof(fields) / sizeof(fields[0]);
    const char               paren[]  = { _argument->paren, '\0' };

    // a table of the fields
    switch (d_internal_field(_field,
                             fields,
                             count))
    {
        case 0:
            return d_internal_set_input(_out,
                                        &_cmake->text[_argument->start],
                                        _argument->end - _argument->start);

        case 1:
            return d_internal_argument_value(_host,
                                             _cmake,
                                             _argument,
                                             _out);

        case 2:
            return d_internal_items(_host,
                                    _cmake,
                                    _argument,
                                    _out);

        case 3:
            return d_internal_set_text(_out,
                                       kinds[_argument->kind]);

        case 4:
            return d_internal_set_number(_out,
                                         (double)_argument->line);

        case 5:
            return d_internal_set_number(_out,
                                         (double)_argument->column);

        case 6:
            return d_internal_set_number(_out,
                                         (double)_argument->end_line);

        case 7:
            return d_internal_set_number(_out,
                                         (_argument->legacy) ? 1.0 : 0.0);

        case 8:
            return d_internal_set_text(_out,
                                       paren);

        default:
            break;
    }

    return d_internal_unknown_field(_host,
                                    _out,
                                    _field);
}

/**
 * @brief cmake_arg(f, n, k[, field]): one field of an argument: its text, as
 *        written, by default; value, items, kind, line, column, end_line,
 *        legacy or paren.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_arg(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host  = _user;
    char* const                 field = (_count > 3u)
                                            ? d_internal_copy_arg(_args[3])
                                            : NULL;
    struct dj_cmake_doc*        doc   = NULL;

    // the field's name, copied, as the others are read over it
    if ( (_count > 3u) &&
         (!field) )
    {
        (void)snprintf(_problem,
                       _capacity,
                       "out of memory");

        return false;
    }

    const struct dj_cmake_argument* const argument =
        d_internal_argument_at(host,
                               _args,
                               &doc);

    // an argument the command has
    if (!argument)
    {
        free(field);

        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    const bool ok = d_internal_argument_field(host,
                                              d_cmake_doc_records(doc),
                                              argument,
                                              (field) ? field : "text",
                                              _out);

    free(field);

    return ok;
}

/**
 * @brief cmake_value(f, n, k): an argument's value.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_value(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host = _user;
    struct dj_cmake_doc*        doc  = NULL;

    (void)_count;
    (void)_problem;
    (void)_capacity;

    const struct dj_cmake_argument* const argument =
        d_internal_argument_at(host,
                               _args,
                               &doc);

    // an argument the command has
    if (!argument)
    {
        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    return d_internal_argument_value(host,
                                     d_cmake_doc_records(doc),
                                     argument,
                                     _out);
}

/**
 * @brief cmake_find_arg(f, n, value[, after]): the first argument of command n
 *        after `after` whose value is `value`.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_find_arg(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host   = _user;
    char* const                 wanted = d_internal_copy_arg(_args[2]);
    struct dj_cmake_doc*        doc    = NULL;

    (void)_problem;
    (void)_capacity;

    const struct dj_cmake_command* const command =
        d_internal_command_at(host,
                              _args[0],
                              _args[1],
                              &doc);

    // a command the file has, and the value copied
    if ( (!command) ||
         (!wanted) )
    {
        free(wanted);

        return d_internal_fail(host,
                               _out,
                               (command) ? "out of memory"
                                         : host->error);
    }

    const struct dj_cmake* const records = d_cmake_doc_records(doc);
    const size_t                 after   = (_count > 3u)
                                               ? d_internal_index(_args[3])
                                               : 0u;
    size_t                       found   = 0;
    bool                         failed  = false;

    // each argument after the place, the first of that value
    for (size_t k = after;
         ( (found == 0u)                 &&
           (!failed)                     &&
           (k < command->argument_count) );
         ++k)
    {
        const struct dj_cmake_argument* const argument =
            &records->arguments[command->first_argument + k];
        size_t                                length   = 0;
        char* const                           value    =
            d_internal_value_of(records,
                                argument,
                                &length);

        failed = (!value);
        found  = ( (value)               &&
                   (strcmp(value,
                           wanted) == 0) ) ? (k + 1u) : 0u;
        free(value);
    }

    free(wanted);

    // memory that ran out
    if (failed)
    {
        return d_internal_fail(host,
                               _out,
                               "out of memory");
    }

    return d_internal_set_number(_out,
                                 (double)found);
}


//==============================================================================
// 6.  COMMENTS
//==============================================================================

/**
 * @brief What a comment says: a line comment's text past its `#`; a bracket
 *        comment's within its brackets, a newline directly after the opening
 *        one dropped, as a bracket argument drops it.
 *
 * @param[in]  _cmake    the records.
 * @param[in]  _comment  the comment.
 * @param[out] _out      receives the text.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_body(
    const struct dj_cmake*         _cmake,
    const struct dj_cmake_comment* _comment,
    struct dj_awk_value*           _out
)
{
    const char* const text   = &_cmake->text[_comment->start];
    const size_t      length = _comment->end - _comment->start;

    // a line comment's text past its `#`
    if (!_comment->bracket)
    {
        return d_awk_value_set_string(_out,
                                      &text[1],
                                      length - 1u);
    }

    size_t equals = 0;

    // the `=` of its opening: `#[`, the `=`, `[`
    while ( ((equals + 2u) < length) &&
            (text[2u + equals] == '=') )
    {
        equals++;
    }

    size_t       from = equals + 3u;
    const size_t to   = (length >= (from + equals + 2u))
                            ? (length - equals - 2u) : from;

    // a table of the line endings directly after the opening, which are no
    // part of it
    if ( (from < to) &&
         (text[from] == '\n') )
    {
        from++;
    }
    else if ( ((from + 1u) < to) &&
              (text[from] == '\r') &&
              (text[from + 1u] == '\n') )
    {
        from += 2u;
    }

    return d_awk_value_set_string(_out,
                                  &text[from],
                                  to - from);
}

/**
 * @brief The comment a handle and an index name, or NULL, cmake_error() saying
 *        why.
 *
 * @param[in,out] _host         the extension's state.
 * @param[in]     _handle       the file's handle.
 * @param[in]     _index        the comment's index, from 1.
 * @param[out]    _out_records  receives the records it is in.
 * @return the comment; NULL, cmake_error() saying why, when there is none.
 */
static
const struct dj_cmake_comment*
d_internal_comment_at(
    struct dj_host_cmake*   _host,
    struct dj_awk_value*    _handle,
    struct dj_awk_value*    _index,
    const struct dj_cmake** _out_records
)
{
    const struct dj_cmake_doc* const doc = d_internal_file(_host,
                                                           _handle);

    // a handle to no file
    if (!doc)
    {
        return NULL;
    }

    const struct dj_cmake* const records = d_cmake_doc_records(doc);
    const size_t                 index   = d_internal_index(_index);

    // a comment the file has
    if ( (index == 0u) ||
         (index > records->comment_count) )
    {
        (void)snprintf(_host->error,
                       sizeof(_host->error),
                       "the file has no comment %s",
                       d_internal_text(_index));

        return NULL;
    }

    *_out_records = records;

    return &records->comments[index - 1u];
}

/**
 * @brief cmake_comment(f, i, field): a comment's field: its text, its body,
 *        where it is, whether it is bracketed or trails a command, and the
 *        command whose arguments hold it.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 *
 * Long as it is a table of the fields, each a line or two.
 */
static
bool
d_internal_cmake_comment(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    static const char* const    fields[] =
    {
        "text", "body", "line", "column", "end_line", "bracket", "trailing",
        "command"
    };
    struct dj_host_cmake* const host     = _user;
    const struct dj_cmake*      records  = NULL;

    (void)_count;
    (void)_problem;
    (void)_capacity;

    const struct dj_cmake_comment* const comment =
        d_internal_comment_at(host,
                              _args[0],
                              _args[1],
                              &records);

    // a comment the file has
    if (!comment)
    {
        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    const char* const field = d_internal_text(_args[2]);
    const size_t      count = sizeof(fields) / sizeof(fields[0]);

    // a table of the fields
    switch (d_internal_field(field,
                             fields,
                             count))
    {
        case 0:
            return d_awk_value_set_string(_out,
                                          &records->text[comment->start],
                                          comment->end - comment->start);

        case 1:
            return d_internal_body(records,
                                   comment,
                                   _out);

        case 2:
            return d_internal_set_number(_out,
                                         (double)comment->line);

        case 3:
            return d_internal_set_number(_out,
                                         (double)comment->column);

        case 4:
            return d_internal_set_number(_out,
                                         (double)comment->end_line);

        case 5:
            return d_internal_set_number(_out,
                                         (comment->bracket) ? 1.0 : 0.0);

        case 6:
            return d_internal_set_number(_out,
                                         (comment->trailing) ? 1.0 : 0.0);

        case 7:
            return d_internal_set_number(_out,
                                         (comment->within == D_CMAKE_NONE)
                                             ? 0.0
                                             : (double)(comment->within + 1u));

        default:
            break;
    }

    return d_internal_unknown_field(host,
                                    _out,
                                    field);
}


//==============================================================================
// 7.  CHANGES
//==============================================================================

/**
 * @brief An index from 1 as an index from 0; one that names nothing, 0 here, is
 *        past any the file has.
 *
 * @param[in] _value  the index, as an awk value.
 * @return the index from 0; D_CMAKE_NONE for one that names nothing.
 */
static
size_t
d_internal_less_one(
    struct dj_awk_value* _value
)
{
    const size_t index = d_internal_index(_value);

    return (index > 0u) ? (index - 1u) : D_CMAKE_NONE;
}

// dj_internal_edit
//   enum: the changes cmake_set_arg ... cmake_remove_command make.
enum dj_internal_edit
{
    D_INTERNAL_SET_ARG = 0,
    D_INTERNAL_INSERT_ARG,
    D_INTERNAL_INSERT_AFTER,
    D_INTERNAL_REMOVE_ARG,
    D_INTERNAL_SET_NAME,
    D_INTERNAL_SET_COMMAND,
    D_INTERNAL_INSERT_COMMAND,
    D_INTERNAL_REMOVE_COMMAND
};

/**
 * @brief Which argument holds a change's text: the last of those a change
 *        takes, or 0 for a change with none.
 *
 * @param[in] _edit  the change.
 * @return the argument's index.
 */
static
size_t
d_internal_edit_text(
    enum dj_internal_edit _edit
)
{
    // a table of the changes and where their texts are
    switch (_edit)
    {
        case D_INTERNAL_SET_ARG:
        case D_INTERNAL_INSERT_ARG:
        case D_INTERNAL_INSERT_AFTER:
            return 3u;

        case D_INTERNAL_SET_NAME:
        case D_INTERNAL_SET_COMMAND:
        case D_INTERNAL_INSERT_COMMAND:
            return 2u;

        case D_INTERNAL_REMOVE_ARG:
        case D_INTERNAL_REMOVE_COMMAND:
        default:
            break;
    }

    return 0u;
}

/**
 * @brief Makes a change to a document, its indices from 0.
 *
 * @param[in,out] _doc    the document.
 * @param[in]     _edit   the change.
 * @param[in]     _args   the call's arguments.
 * @param[in]     _count  how many there are.
 * @param[in]     _text   the change's text.
 * @return true when the change was kept; false otherwise, the document saying
 *         why.
 *
 * Long as it is a table of the changes, each a call.
 */
static
bool
d_internal_edit_doc(
    struct dj_cmake_doc*  _doc,
    enum dj_internal_edit _edit,
    struct dj_awk_value** _args,
    size_t                _count,
    const char*           _text
)
{
    const size_t n = d_internal_less_one(_args[1]);

    // a table of the changes
    switch (_edit)
    {
        case D_INTERNAL_SET_ARG:
            return d_cmake_doc_set_argument(_doc,
                                            n,
                                            d_internal_less_one(_args[2]),
                                            _text);

        case D_INTERNAL_INSERT_ARG:
            return d_cmake_doc_insert_argument(_doc,
                                               n,
                                               d_internal_less_one(_args[2]),
                                               _text,
                                               false);

        case D_INTERNAL_INSERT_AFTER:
            return d_cmake_doc_insert_argument(_doc,
                                               n,
                                               d_internal_less_one(_args[2]),
                                               _text,
                                               true);

        case D_INTERNAL_REMOVE_ARG:
            return d_cmake_doc_remove_argument(_doc,
                                               n,
                                               d_internal_less_one(_args[2]));

        case D_INTERNAL_SET_NAME:
            return d_cmake_doc_set_name(_doc,
                                        n,
                                        _text);

        case D_INTERNAL_SET_COMMAND:
            return d_cmake_doc_set_command(_doc,
                                           n,
                                           _text);

        case D_INTERNAL_INSERT_COMMAND:
            return d_cmake_doc_insert_commands(_doc,
                                               n,
                                               _text);

        case D_INTERNAL_REMOVE_COMMAND:
        default:
            break;
    }

    return d_cmake_doc_remove_commands(_doc,
                                       n,
                                       (_count > 2u)
                                           ? d_internal_less_one(_args[2])
                                           : n);
}

/**
 * @brief A change, by what it is, to the file the first argument names.
 *
 * @param[in,out] _user   the extension's state.
 * @param[in]     _args   the call's arguments.
 * @param[in]     _count  how many there are.
 * @param[out]    _out    receives 1 for a change kept, or -1.
 * @param[in]     _edit   the change.
 * @return true, always.
 */
static
bool
d_internal_edit(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    enum dj_internal_edit _edit
)
{
    struct dj_host_cmake* const host  = _user;
    const size_t                which = d_internal_edit_text(_edit);
    struct dj_cmake_doc* const  doc   = d_internal_file(host,
                                                        _args[0]);

    // a handle to no file
    if (!doc)
    {
        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    char* const text = (which > 0u) ? d_internal_copy_arg(_args[which])
                                    : NULL;

    // a text that could not be copied
    if ( (which > 0u) &&
         (!text) )
    {
        return d_internal_fail(host,
                               _out,
                               "out of memory");
    }

    const bool ok = d_internal_edit_doc(doc,
                                        _edit,
                                        _args,
                                        _count,
                                        (text) ? text : "");

    free(text);

    return d_internal_changed(host,
                              _out,
                              doc,
                              ok);
}

/**
 * @brief cmake_set_arg(f, n, k, text), cmake_insert_arg(f, n, k, text),
 *        cmake_insert_after(f, n, k, text), cmake_remove_arg(f, n, k),
 *        cmake_set_name(f, n, name), cmake_set_command(f, n, text),
 *        cmake_insert_command(f, n, text), cmake_remove_command(f, n[, last]):
 *        a change to a command's arguments, its name, or the commands
 *        themselves: 1 kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_set_arg(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_SET_ARG);
}

/**
 * @brief cmake_insert_arg(f, n, k, text): an argument before argument k, in its
 *        layout; 1 kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_insert_arg(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_INSERT_ARG);
}

/**
 * @brief cmake_insert_after(f, n, k, text): an argument after argument k, in
 *        its layout; 1 kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_insert_after(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_INSERT_AFTER);
}

/**
 * @brief cmake_remove_arg(f, n, k): removes an argument, with its line when it
 *        stood alone there; 1 kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_remove_arg(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_REMOVE_ARG);
}

/**
 * @brief cmake_set_name(f, n, name): renames a command, the part it takes in
 *        its block kept; 1 kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_set_name(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_SET_NAME);
}

/**
 * @brief cmake_set_command(f, n, text): one command for another, the part it
 *        takes kept; 1 kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_set_command(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_SET_COMMAND);
}

/**
 * @brief cmake_insert_command(f, n, text): commands on lines of their own
 *        before command n; 1 kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_insert_command(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_INSERT_COMMAND);
}

/**
 * @brief cmake_remove_command(f, n[, last]): removes commands n to `last`; 1
 *        kept, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_remove_command(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_problem;
    (void)_capacity;

    return d_internal_edit(_user,
                           _args,
                           _count,
                           _out,
                           D_INTERNAL_REMOVE_COMMAND);
}


//==============================================================================
// 8.  WRITING
//==============================================================================

/**
 * @brief Gives a text a writer made, and frees it; -1, cmake_error() saying
 *        why, for one it could not make.
 *
 * @param[in,out] _host    the extension's state.
 * @param[out]    _out     receives the text, or -1.
 * @param[in,out] _text    the text, taken: freed.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @param[in]     _why     why, when there is no text.
 * @return true, always.
 */
static
bool
d_internal_written(
    struct dj_host_cmake* _host,
    struct dj_awk_value*  _out,
    char*                 _text,
    size_t                _length,
    const char*           _why
)
{
    // a value that could not be written so
    if (!_text)
    {
        return d_internal_fail(_host,
                               _out,
                               _why);
    }

    const bool set = d_awk_value_set_string(_out,
                                            _text,
                                            _length);

    free(_text);

    return set;
}

/**
 * @brief A value written as an argument of a kind, or as plainly as it can be
 *        at D_CMAKE_UNQUOTED with `_any`.
 *
 * @param[in,out] _host   the extension's state.
 * @param[in]     _value  the value.
 * @param[out]    _out    receives the argument, or -1.
 * @param[in]     _kind   the kind.
 * @param[in]     _any    whether any kind will do, the plainest first.
 * @return true, always.
 */
static
bool
d_internal_write_one(
    struct dj_host_cmake*       _host,
    struct dj_awk_value*        _value,
    struct dj_awk_value*        _out,
    enum dj_cmake_argument_kind _kind,
    bool                        _any
)
{
    size_t            length  = 0;
    const char* const value   = d_awk_value_text(_value,
                                                 NULL,
                                                 &length);
    size_t            written = 0;
    char* const       text    = (_any)
                                    ? d_cmake_write_any(value,
                                                        length,
                                                        &written)
                                    : d_cmake_write(value,
                                                    length,
                                                    _kind,
                                                    &written);

    return d_internal_written(_host,
                              _out,
                              text,
                              written,
                              (_kind == D_CMAKE_BRACKET)
                                  ? "a bracket argument cannot hold a CR LF"
                                  : "out of memory");
}

/**
 * @brief cmake_quote(value): a quoted argument.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_quote(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_write_one(_user,
                                _args[0],
                                _out,
                                D_CMAKE_QUOTED,
                                false);
}

/**
 * @brief cmake_bracket(value): a bracket argument, or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_bracket(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_write_one(_user,
                                _args[0],
                                _out,
                                D_CMAKE_BRACKET,
                                false);
}

/**
 * @brief cmake_argument(value): an argument, unquoted where it can be, else
 *        quoted.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_argument(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_internal_write_one(_user,
                                _args[0],
                                _out,
                                D_CMAKE_UNQUOTED,
                                true);
}

/**
 * @brief The name, `(`, the values a space apart, and `)`; each value is freed.
 *
 * @param[in]  _name         the command's name.
 * @param[in]  _name_length  its length.
 * @param[in]  _values       the values, written as arguments; taken: freed.
 * @param[in]  _lengths      each value's length.
 * @param[in]  _count        how many values there are.
 * @param[out] _out_length   receives the call's length.
 * @return the call, for the caller to free; NULL when memory runs out.
 */
static
char*
d_internal_join_call(
    const char* _name,
    size_t      _name_length,
    char**      _values,
    size_t*     _lengths,
    size_t      _count,
    size_t*     _out_length
)
{
    size_t total = _name_length + 2u;

    // the room every value takes, and a space between
    for (size_t at = 0; at < _count; ++at)
    {
        total += _lengths[at] + ( (at > 0u) ? 1u : 0u );
    }

    char* const text = malloc(total + 1u);
    size_t      used = 0;

    // the name and the `(`
    if (text)
    {
        memcpy(text,
               _name,
               _name_length);
        used         = _name_length;
        text[used++] = '(';
    }

    // each value, a space apart, freed once copied
    for (size_t at = 0; at < _count; ++at)
    {
        // the text, when there is room for it
        if (text)
        {
            text[used] = ' ';
            used      += (at > 0u) ? 1u : 0u;
            memcpy(&text[used],
                   _values[at],
                   _lengths[at]);
            used      += _lengths[at];
        }

        free(_values[at]);
    }

    // the `)`
    if (text)
    {
        text[used++] = ')';
        text[used]   = '\0';
    }

    *_out_length = used;

    return text;
}

/**
 * @brief cmake_call(name[, value ...]): a command of values, each written as
 *        plainly as it can be, a space apart.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_call(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host                            = _user;
    char*                       values[D_INTERNAL_CALL_VALUES]  = {0};
    size_t                      lengths[D_INTERNAL_CALL_VALUES] = {0};
    size_t                      made                            = 0;
    const char*                 why                             = NULL;

    (void)_problem;
    (void)_capacity;

    // each value after the name, written
    for (size_t at = 1u;
         ( (!why)                          &&
           (at < _count)                   &&
           (made < D_INTERNAL_CALL_VALUES) );
         ++at)
    {
        size_t            length = 0;
        const char* const value  = d_awk_value_text(_args[at],
                                                    NULL,
                                                    &length);

        values[made] = d_cmake_write_any(value,
                                         length,
                                         &lengths[made]);
        why          = (values[made]) ? NULL : "out of memory";
        made        += (values[made]) ? 1u : 0u;
    }

    size_t            span = 0;
    const char* const name = d_awk_value_text(_args[0],
                                              NULL,
                                              &span);

    // a name a command may have
    if ( (!why) &&
         (!d_cmake_is_name(name,
                           span)) )
    {
        (void)snprintf(host->error,
                       sizeof(host->error),
                       "not a command's name: %s",
                       name);
        why = host->error;
    }

    size_t      length = 0;
    char* const text   = d_internal_join_call(name,
                                              span,
                                              values,
                                              lengths,
                                              made,
                                              &length);

    // a value or a name refused gives no command
    if (why)
    {
        free(text);

        return d_internal_fail(host,
                               _out,
                               why);
    }

    return d_internal_written(host,
                              _out,
                              text,
                              length,
                              "out of memory");
}

/**
 * @brief cmake_unquote(text): the value of a text read as the one argument of a
 *        command.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_unquote(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_cmake* const host    = _user;
    size_t                      length  = 0;
    const char* const           text    = d_awk_value_text(_args[0],
                                                           NULL,
                                                           &length);
    char* const                 wrapped = malloc(length + 4u);
    struct dj_cmake             cmake   = {0};

    (void)_count;
    (void)_problem;
    (void)_capacity;

    // the text, wrapped as `x(...)`
    if (!wrapped)
    {
        return d_internal_fail(host,
                               _out,
                               "out of memory");
    }

    wrapped[0] = 'x';
    wrapped[1] = '(';
    memcpy(&wrapped[2],
           text,
           length);
    wrapped[length + 2u] = ')';
    wrapped[length + 3u] = '\0';

    const bool  read  = d_cmake_read(&cmake,
                                     wrapped,
                                     length + 3u,
                                     NULL,
                                     0u);
    const bool  one   = ( (read)                                    &&
                          (length > 0u)                             &&
                          (cmake.argument_count == 1u)              &&
                          (cmake.comment_count == 0u)               &&
                          (cmake.arguments[0].start == 2u)          &&
                          (cmake.arguments[0].end == (length + 2u)) );
    size_t      span  = 0;
    char* const value = (one) ? d_internal_value_of(&cmake,
                                                    &cmake.arguments[0],
                                                    &span)
                              : NULL;

    d_cmake_release(&cmake);
    free(wrapped);

    // a text that is not one argument
    if (!one)
    {
        (void)snprintf(host->error,
                       sizeof(host->error),
                       "not one argument: %s",
                       d_internal_text(_args[0]));

        return d_internal_fail(host,
                               _out,
                               host->error);
    }

    return d_internal_written(host,
                              _out,
                              value,
                              span,
                              "out of memory");
}

/**
 * @brief cmake_split(list[, keep]): the items, a line each.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_cmake_split(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    size_t            length = 0;
    const char* const list   = d_awk_value_text(_args[0],
                                                NULL,
                                                &length);
    char* const       items  = malloc(length + 1u);

    (void)_problem;
    (void)_capacity;

    // room for the items
    if (!items)
    {
        return d_internal_fail(_user,
                               _out,
                               "out of memory");
    }

    const bool   keep  = ( (_count > 1u) &&
                           (d_awk_value_number(_args[1]) != 0.0) );
    size_t       used  = 0;
    const size_t count = d_cmake_list_items(list,
                                            length,
                                            keep,
                                            items,
                                            &used);
    const bool   set   = d_internal_lines(_out,
                                          items,
                                          used,
                                          count);

    free(items);

    return set;
}


//==============================================================================
// 9.  THE EXTENSION
//==============================================================================

/**
 * @brief The extension's host functions, as a program calls them.
 *
 * @param[out] _out_count  receives how many there are.
 * @return the table; static.
 */
static
const struct dj_awk_host_function*
d_internal_functions(
    size_t* _out_count
)
{
    static const struct dj_awk_host_function functions[] =
    {
        { "cmake_open",           1u, 1u,  d_internal_cmake_open           },
        { "cmake_new",            1u, 2u,  d_internal_cmake_new            },
        { "cmake_save",           1u, 2u,  d_internal_cmake_save           },
        { "cmake_close",          1u, 1u,  d_internal_cmake_close          },
        { "cmake_error",          0u, 0u,  d_internal_cmake_error          },
        { "cmake_path",           1u, 1u,  d_internal_cmake_path           },
        { "cmake_text",           1u, 1u,  d_internal_cmake_text           },
        { "cmake_changes",        1u, 1u,  d_internal_cmake_changes        },
        { "cmake_generated",      1u, 1u,  d_internal_cmake_generated      },
        { "cmake_commands",       1u, 1u,  d_internal_cmake_commands       },
        { "cmake_command",        3u, 3u,  d_internal_cmake_command        },
        { "cmake_name",           2u, 2u,  d_internal_cmake_name           },
        { "cmake_args",           2u, 2u,  d_internal_cmake_args           },
        { "cmake_find",           2u, 3u,  d_internal_cmake_find           },
        { "cmake_arg",            3u, 4u,  d_internal_cmake_arg            },
        { "cmake_value",          3u, 3u,  d_internal_cmake_value          },
        { "cmake_find_arg",       3u, 4u,  d_internal_cmake_find_arg       },
        { "cmake_comments",       1u, 1u,  d_internal_cmake_comments       },
        { "cmake_comment",        3u, 3u,  d_internal_cmake_comment        },
        { "cmake_set_arg",        4u, 4u,  d_internal_cmake_set_arg        },
        { "cmake_insert_arg",     4u, 4u,  d_internal_cmake_insert_arg     },
        { "cmake_insert_after",   4u, 4u,  d_internal_cmake_insert_after   },
        { "cmake_remove_arg",     3u, 3u,  d_internal_cmake_remove_arg     },
        { "cmake_set_name",       3u, 3u,  d_internal_cmake_set_name       },
        { "cmake_set_command",    3u, 3u,  d_internal_cmake_set_command    },
        { "cmake_insert_command", 3u, 3u,  d_internal_cmake_insert_command },
        { "cmake_remove_command", 2u, 3u,  d_internal_cmake_remove_command },
        { "cmake_quote",          1u, 1u,  d_internal_cmake_quote          },
        { "cmake_bracket",        1u, 1u,  d_internal_cmake_bracket        },
        { "cmake_argument",       1u, 1u,  d_internal_cmake_argument       },
        { "cmake_call",           1u, 16u, d_internal_cmake_call           },
        { "cmake_unquote",        1u, 1u,  d_internal_cmake_unquote        },
        { "cmake_split",          1u, 2u,  d_internal_cmake_split          }
    };

    *_out_count = sizeof(functions) / sizeof(functions[0]);

    return functions;
}

/*
d_host_cmake_new
  Zeroed: no file yet, the table allocated as the first is kept.
*/
struct dj_host_cmake*
d_host_cmake_new(void)
{
    return calloc(1u,
                  sizeof(struct dj_host_cmake));
}

/*
d_host_cmake_free
  Every file it holds open, then the table, then the state.
*/
void
d_host_cmake_free(
    struct dj_host_cmake* _host
)
{
    // freeing nothing is allowed
    if (!_host)
    {
        return;
    }

    // each file still open
    for (size_t index = 0; index < _host->file_count; ++index)
    {
        d_cmake_doc_free(_host->files[index]);
    }

    free(_host->files);
    free(_host);

    return;
}

/*
d_host_cmake_install
  d_internal_functions' table, added to the interpreter whole, with the state as
each function's user data.
*/
bool
d_host_cmake_install(
    struct dj_host_cmake* _host,
    struct dj_awk_interp* _interp
)
{
    size_t                                   count     = 0;
    const struct dj_awk_host_function* const functions =
        d_internal_functions(&count);

    // parameter validation first
    if ( (!_host) ||
         (!_interp) )
    {
        return false;
    }

    return d_awk_interp_add_functions(_interp,
                                      functions,
                                      count,
                                      _host);
}
