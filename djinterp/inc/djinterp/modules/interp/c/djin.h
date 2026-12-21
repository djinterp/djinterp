/*******************************************************************************
* djinterp [interp]                                                       djin.h
*
*   Djins: the named, versioned units of djinterp a program can list,
* describe, configure and run (docs/djinterp/modules/interp/cpp/DESIGN.html,
* section 6). A djin is a record of constant data - its name, version and
* summary, the commands it registers, and its settings, which are its frame in
* the program's option_env registry - so that a djin can be written in C or
* C++ and, later, carried by a module the command-line kit loads.
*   A program keeps its djins in a set over its registry. Registering a djin
* checks its record, refuses a name another djin has or one the program keeps
* for its own commands, and registers the djin's frame in the registry, so
* that its settings are reached by full name ("awk.fs") from a settings
* file, the environment and the command line. The set then lists the djins
* and describes one, as text, for the program's `list` and `describe`.
*     static const struct dj_djin* room[16];
*     struct dj_djin_set           djins;
*     d_djin_set_init(&djins, room, 16, d_option_env_registry(), reserved);
*     d_djin_register(&djins, &my_djin);
*     d_djin_write_list(&djins, sink);
*   A djin's command runs through a call record, dj_djin_call, which the
* program fills and gives the command's `run`: the program, the djin and the
* command the parse reached, the parse's command, the output and error, and
* the value the command is given and the one it comes to, both tagged values
* (c/util/dvalue.h). The status is what `run` returns.
*   A command may take blocks, the `{ ... }` of the command language
* (DESIGN.html, 6.2): a block of the language, which the command runs on an
* item through the call's `run_block`, or a raw block, text in the djin's own
* dialect, whose end the command's `block_end` finds, as awk's scanner does
* (tools/dawk/dscan.h). The call gives a command its blocks, in order.
*
*   The set is written by one thread at a time: register before the program
* starts its threads. On the option core's 64-bit floor, as option_env.h is.
*
* HOW TO USE
* ----------
*   Set up a set over a room of pointers and the program's registry with
* d_djin_set_init, register each djin with d_djin_register before the program
* starts its threads, and write the list or a djin's description to a sink.
*
* OPTIONS
* -------
*   A djin's own settings, in its frame: each is read from the user's file, the
* environment and the command line by its full name. The names a program keeps
* for its own commands are given at d_djin_set_init.
*
* CONFIGURATION
* -------------
*   D_DJIN_ABI is the records' interface, checked at registration: 3 since a
* command's record took its blocks (12-13). The option core's 64-bit floor
* decides whether the set is built.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/interp/c/djin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.13
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RECORDS
    -----------
    1.  dj_djin_block_kind
    2.  dj_djin_command
    3.  dj_djin
    4.  dj_djin_block
    5.  dj_djin_call
    6.  D_DJIN_ABI
        D_DJIN_COMMAND
        D_DJIN_COMMAND_BLOCK
        D_DJIN
2.  THE SET
    -------
    1.  dj_djin_status
    2.  dj_djin_set
    3.  Setting up and registering
    4.  Finding
3.  AS TEXT
    -------
    1.  The list
    2.  A description
*/

#ifndef DJINTERP_C_INTERP_DJIN_H
#define DJINTERP_C_INTERP_DJIN_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"                    // framework root
#include "../../../c/option/option_env.h"           // struct dj_option_env
#include "../../../c/option/option_env_registry.h"  // the program's registry
#include "../../../c/util/sink_common.h"            // struct dj_pack_sink
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN

// forward declarations
struct dj_cli_program;      // the kit's program
struct dj_arg_command;      // the argument parser's command
struct dj_djin_call;        // a command's call (1.5)
struct dj_djin_block;       // its blocks (1.4)
struct dj_value;            // the tagged value (c/util/dvalue.h)
struct dj_desc_sink;        // desc's sink
struct dj_parse_span;       // parse's span (parse/c/diagnostic.h)
struct dj_parse_diag_sink;  // parse's diagnostic sink (parse/c/diagnostic.h)


//==============================================================================
// 1.  THE RECORDS
//==============================================================================

// 1.1    dj_djin_block_kind
//------------------------------------------------------------------------------
// dj_djin_block_kind
//   enum: the blocks a command takes, as its record's `block` holds it.
// NONE, a command that takes none, is what a record built with
// D_DJIN_COMMAND holds. LANGUAGE, a block of the command language, a
// sequence the command runs on an item through the call's `run_block`. RAW,
// text in the djin's own dialect, which the command's `block_end` reads to
// its closing brace, so that a brace inside one of the dialect's strings
// closes nothing.
enum dj_djin_block_kind
{
    D_DJIN_BLOCK_NONE     = 0,  // takes no block
    D_DJIN_BLOCK_LANGUAGE = 1,  // a block of the command language
    D_DJIN_BLOCK_RAW      = 2   // text in the djin's own dialect
};

// 1.2    dj_djin_command
//------------------------------------------------------------------------------
// dj_djin_command
//   struct: a command a djin registers: its verb, a lowercase word (R1,
// cli-taken 66) of letters, digits and '-', starting with a letter; the
// line the command list shows; the function that defines its options and
// operands through the kit; the function that runs it; and the blocks it
// takes, a dj_djin_block_kind, with, for a raw block, the function that finds
// where one ends. `define` and `run` may be null while a djin has no command
// to run yet. A djin's commands are an array, read at the build's size, so a
// record of another size is out of shape: a new member moves D_DJIN_ABI.
//   `block_end` is given the bytes after a raw block's opening brace, which
// need not end in a NUL, how many there are, where they start in their
// source for the sink's span (or null), and parse's diagnostic sink (or
// null). It returns `true` with `*_end` the offset of the brace that closes
// the block; or `false`, reporting why to the sink, with
// D_PARSE_DIAG_FLAG_INCOMPLETE when the text ends inside the block, so that
// a prompt waits for more. awk's scanner, d_awk_scan_block, is one.
struct dj_djin_command
{
    uint32_t    size;       // sizeof(struct dj_djin_command), as built
    const char* name;       // "run"
    const char* summary;    // one line
    int       (*define)(struct dj_cli_program* _program,
                        struct dj_arg_command* _command);
    int       (*run)(struct dj_djin_call* _call);
    uint32_t    block;      // a dj_djin_block_kind
    bool      (*block_end)(const char*                 _text,
                           size_t                      _length,
                           const struct dj_parse_span* _at,
                           struct dj_parse_diag_sink*  _diag,
                           size_t*                     _end);
};

// 1.3    dj_djin
//------------------------------------------------------------------------------
// dj_djin
//   struct: a djin: its name, a lowercase identifier (letters, digits and
// '_', starting with a letter), which its settings' full names begin with;
// its version and summary; its commands; its settings, as its frame in the
// program's registry, named as the djin, or null for a djin with none; and
// the function that gives its description's facts to desc's sink
// (desc/desc.h), null for a djin with nothing to add.
struct dj_djin
{
    uint32_t                      abi;            // D_DJIN_ABI
    uint32_t                      size;           // sizeof(struct dj_djin)
    const char*                   name;           // "awk"
    const char*                   version;        // "0.9.0"
    const char*                   summary;        // one line
    const struct dj_djin_command* commands;       // or null
    size_t                        command_count;  // entries in commands
    struct dj_option_env*         settings;       // or null
    int                         (*describe)(const struct dj_djin* _djin,
                                            struct dj_desc_sink*  _sink);
};

// 1.4    dj_djin_block
//------------------------------------------------------------------------------
// dj_djin_block
//   struct: a block a command is given, in its call: its kind, LANGUAGE or
// RAW; its text, between its braces, as written, and how many bytes it has;
// where it stood among the command's operands, as how many came before it;
// where its text starts in its source, for the command's own reports, or
// null; and the interpreter's handle for it, which `run_block` takes back.
// The interpreter owns every one, for the call's length. The record grows by
// `size`: a member joins at its end, read only where `size` covers it.
struct dj_djin_block
{
    uint32_t                    size;      // sizeof(struct dj_djin_block)
    uint32_t                    kind;      // a dj_djin_block_kind
    const char*                 text;      // between the braces; no NUL
    size_t                      length;    // its bytes
    size_t                      argument;  // operands before it
    const struct dj_parse_span* at;        // where text starts, or null
    void*                       handle;    // the interpreter's own
};

// 1.5    dj_djin_call
//------------------------------------------------------------------------------
// dj_djin_call
//   struct: a command's call (DESIGN.html, 6.2), which the program fills and
// gives the command's `run`, and which `run` leaves what it came to in. The
// program, for its reports and its -q and -v; the djin and its command that
// the parse reached; the parse's command, which holds the options and
// operands the command's `define` added, as the parse left them; the sinks
// the command's text goes to, standard output watched (cli_program.h,
// d_cli_program_watched), so that a write it refuses is said as help says
// it, and standard error; and two tagged values. `input` is the value the
// command is given, or null for none, as on the command line, where its
// input is its operands and standard input. `output` is a value the program
// owns, nothing when the call is made: the command may set it, and a
// command that leaves it nothing comes to the text it wrote, which a
// pipeline's next stage takes as text. The status is what `run` returns, as
// a kit command's is: 0 done and yes, 1 done and no, 2 trouble.
//   Then the command's blocks, in the order written, none for a command
// that takes none or a call from the command line; and `run_block`, which
// runs a block of the language on an item: `_item` is the value the block's
// sequence is given, or null for none, and `_out` a value the caller owns,
// which the block's sequence leaves what it came to in. It returns the
// sequence's status, 0, 1 or 2, as `run` does. It is null where no
// interpreter runs the command, as on the command line, so a command that
// takes a block of the language checks it before the call.
//   The record grows by `size`, as the others do: a member joins at its
// end, and a command reads one only where `size` covers it.
struct dj_djin_call
{
    uint32_t                      size;         // sizeof, as filled
    struct dj_cli_program*        program;      // for reports, -q and -v
    const struct dj_djin*         djin;         // the djin reached
    const struct dj_djin_command* command;      // its command reached
    struct dj_arg_command*        parsed;       // the parse's command
    struct dj_pack_sink           out;          // standard output, watched
    struct dj_pack_sink           err;          // standard error
    const struct dj_value*        input;        // the value given, or null
    struct dj_value*              output;       // the value it comes to
    const struct dj_djin_block*   blocks;       // its blocks, or null
    size_t                        block_count;  // entries in blocks
    int                         (*run_block)(
                                      struct dj_djin_call*        _call,
                                      const struct dj_djin_block* _block,
                                      const struct dj_value*      _item,
                                      struct dj_value*            _out);
};

// 1.6    D_DJIN_ABI, D_DJIN_COMMAND, D_DJIN_COMMAND_BLOCK, D_DJIN
//------------------------------------------------------------------------------
// D_DJIN_ABI
//   constant: the records' layout version, which d_djin_register checks. It
// moves at any change a record built before it would no longer fit: 3 since
// a command's record took its blocks (12-13), its `block` and `block_end`,
// which change the size a djin's array of commands is read at; 2 from
// `describe` taking desc's sink (11-18), where 1 had it take `void*`. The
// call record moved nothing, neither at its definition (12-04), before which
// it was declared and not defined, nor at its blocks, which join at its end.
#define D_DJIN_ABI 3u

// D_DJIN_COMMAND
//   macro: a brace initialiser for a command's record that takes no block,
// for a constant table (C++98 cannot build it member by member).
#define D_DJIN_COMMAND(_name, _summary, _define, _run)                       \
    { (uint32_t)sizeof(struct dj_djin_command), (_name), (_summary),         \
      (_define), (_run), (uint32_t)D_DJIN_BLOCK_NONE, NULL }

// D_DJIN_COMMAND_BLOCK
//   macro: a brace initialiser for a command's record that takes blocks:
// `_block` a dj_djin_block_kind, and `_block_end` the function that finds a
// raw block's end, or NULL for a block of the language.
#define D_DJIN_COMMAND_BLOCK(_name, _summary, _define, _run, _block,         \
                             _block_end)                                     \
    { (uint32_t)sizeof(struct dj_djin_command), (_name), (_summary),         \
      (_define), (_run), (uint32_t)(_block), (_block_end) }

// D_DJIN
//   macro: a brace initialiser for a djin's record, at D_DJIN_ABI, for a
// constant table.
#define D_DJIN(_name, _version, _summary, _commands, _count, _settings)      \
    { D_DJIN_ABI, (uint32_t)sizeof(struct dj_djin), (_name), (_version),     \
      (_summary), (_commands), (_count), (_settings), NULL }


//==============================================================================
// 2.  THE SET
//==============================================================================

// 2.1    dj_djin_status
//------------------------------------------------------------------------------
// dj_djin_status
//   enum: what registering a djin came to.
enum dj_djin_status
{
    D_DJIN_STATUS_OK        = 0,  // registered
    D_DJIN_STATUS_INVALID   = 1,  // a null set or record, another ABI, a
                                  // record smaller than this build's, or a
                                  // name, command or summary out of shape
    D_DJIN_STATUS_DUPLICATE = 2,  // a djin of that name is registered, or
                                  // another frame of it is in the registry
    D_DJIN_STATUS_RESERVED  = 3,  // the name is one of the program's own
    D_DJIN_STATUS_FULL      = 4,  // the set's room is used up
    D_DJIN_STATUS_SETTINGS  = 5   // the registry refused the djin's frame
};

// 2.2    dj_djin_set
//------------------------------------------------------------------------------
// dj_djin_set
//   struct: a program's djins, in the order they were registered, in room
// the caller gives; the registry their settings are in; and the names the
// program keeps for its own commands, which no djin may take.
struct dj_djin_set
{
    const struct dj_djin**         items;     // the caller's room
    uint32_t                       capacity;  // its size
    uint32_t                       count;     // registered
    struct dj_option_env_registry* registry;  // or null: no settings
    const char* const*             reserved;  // null-terminated, or null
};

// 2.3    Setting up and registering
//------------------------------------------------------------------------------
/**
 * @brief Makes an empty set over the caller's room.
 *
 * @param[out] _set        the set.
 * @param[in]  _room       room for `_capacity` djins; borrowed.
 * @param[in]  _capacity   its size.
 * @param[in]  _registry   the registry the djins' settings go in, usually
 *                         d_option_env_registry(); or null for none.
 * @param[in]  _reserved   the program's own command names, ending in a null;
 *                         borrowed; or null.
 * @return D_DJIN_STATUS_OK, or INVALID for a null set, or null room with a
 *         capacity.
 */
int32_t
d_djin_set_init(
    struct dj_djin_set*            _set,
    const struct dj_djin**         _room,
    uint32_t                       _capacity,
    struct dj_option_env_registry* _registry,
    const char* const*             _reserved
);

/**
 * @brief Registers a djin: checks its record and lists it, and registers its
 *        settings' frame in the set's registry, unless the frame is already
 *        there, as a module's static frame may be.
 *
 * @param[in,out] _set   the set.
 * @param[in]     _djin  the record; borrowed, so it must outlive the set.
 * @return D_DJIN_STATUS_OK, or the status that says why not; nothing is
 *         changed when it is not OK.
 * @pre The program has no threads yet, or none that reads the set.
 */
int32_t
d_djin_register(
    struct dj_djin_set*   _set,
    const struct dj_djin* _djin
);

/**
 * @brief Names a status: "ok" or "duplicate", say.
 *
 * @param[in] _status  a D_DJIN_STATUS_ value.
 * @return the status's name, a static string; "unknown" for any value that
 *         is no status of this module.
 */
const char*
d_djin_status_name(
    int32_t _status
);

// 2.4    Finding
//------------------------------------------------------------------------------
/**
 * @brief Counts the djins registered.
 *
 * @param[in] _set  the set; or null.
 * @return how many djins the set holds; 0 for a null set.
 */
uint32_t
d_djin_set_count(
    const struct dj_djin_set* _set
);

/**
 * @brief Gives the djin at a place in the set, in the order registered.
 *
 * @param[in] _set    the set; or null.
 * @param[in] _index  the place, from 0.
 * @return the djin; null for a null set, or a place past the last.
 */
const struct dj_djin*
d_djin_set_at(
    const struct dj_djin_set* _set,
    uint32_t                  _index
);

/**
 * @brief Finds a registered djin by its name.
 *
 * @param[in] _set   the set; or null.
 * @param[in] _name  the name's bytes, which need not end in a NUL.
 * @param[in] _size  how many bytes the name has.
 * @return the djin of that name; null when none is, or for a null set or
 *         name.
 */
const struct dj_djin*
d_djin_set_find(
    const struct dj_djin_set* _set,
    const char*               _name,
    size_t                    _size
);

/**
 * @brief Finds a djin's command by its name.
 *
 * @param[in] _djin  the djin; or null.
 * @param[in] _name  the name's bytes, which need not end in a NUL.
 * @param[in] _size  how many bytes the name has.
 * @return the command of that name; null when none is, or for a null djin
 *         or name.
 */
const struct dj_djin_command*
d_djin_command_find(
    const struct dj_djin* _djin,
    const char*           _name,
    size_t                _size
);


//==============================================================================
// 3.  AS TEXT
//==============================================================================

// 3.1    The list
//------------------------------------------------------------------------------
/**
 * @brief Writes the djins, a line each, in the order they were registered:
 *        the name, the version and the summary, each column as wide as its
 *        widest entry. A registry frame no djin record names - a module's
 *        settings alone - follows, with "-" for its version and "settings
 *        only" for its summary.
 *
 * @param[in] _set   the set.
 * @param[in] _sink  where the text goes.
 * @return 0, or -1 for a null set or a sink that took less than it was given.
 */
int
d_djin_write_list(
    const struct dj_djin_set* _set,
    struct dj_pack_sink       _sink
);

// 3.2    A description
//------------------------------------------------------------------------------
/**
 * @brief Writes what a djin is: its name and version, its summary, its
 *        commands (each with its summary), and its settings, a line each:
 *        the full name, the kind, the default as text, the knob the default
 *        comes from, and the help. A section with nothing in it is left out.
 *
 * @param[in] _djin  the djin.
 * @param[in] _sink  where the text goes.
 * @return 0, or -1 for a null djin or a sink that took less than it was
 *         given.
 */
int
d_djin_write_description(
    const struct dj_djin* _djin,
    struct dj_pack_sink   _sink
);

/**
 * @brief As d_djin_write_description, for a frame of the registry that no
 *        djin record names: its name, and its settings.
 *
 * @param[in] _frame  the frame.
 * @param[in] _sink   where the text goes.
 * @return 0, or -1 for a null frame or a sink that took less than it was
 *         given.
 */
int
d_djin_write_frame(
    const struct dj_option_env* _frame,
    struct dj_pack_sink         _sink
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_INTERP_DJIN_H
