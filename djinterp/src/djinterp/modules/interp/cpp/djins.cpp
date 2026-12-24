/*******************************************************************************
* djinterp [interp]                                                    djins.cpp
*
* A djin's commands run by the command language, declared in djins.hpp: a
* call made as the program makes it, its arguments read by the kit's parser
* with the command's own `define`, and its blocks of the language run
* through the call's `run_block`.
*   A call keeps what it was given and what it came to in a state of its own:
* the text its sinks took, and the first trouble a block of the language came
* to, which the call's trouble passes on, the block's span kept, as a command
* of the language that takes blocks passes it on (evaluate.cpp, run_command).
* Each block's handle is a record of the block and that state.
*   Between the parser's making and its release nothing throws: every
* allocation the call needs is made before it, the sinks catch what their
* own appends throw, and the outcome is built after it.
*
*
* requires:  C++11 <--> C++26
* path:      /src/djinterp/modules/interp/cpp/djins.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/interp/cpp/djins.hpp"  // corresponding header

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (RE_STD_HAS_INT64) )

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"       // d_value_move
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // the kit's parser
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uint32_t


NS_DJINTERP
NS_INTERP


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// DCallState
//   struct: what a call came to beside its status: whether a block of the
// language came to trouble, and the first trouble one did.
struct DCallState
{
    bool     troubled;
    DOutcome trouble;
};

// DBlockHandle
//   struct: a block's handle in its call: the block, and the call's state.
struct DBlockHandle
{
    const DBlock* block;
    DCallState*   state;
};

/**
 * @brief Appends bytes to a text: a sink's write.
 *
 * @param[in] _context  the text, a std::string.
 * @param[in] _data     the bytes; may be null when `_size` is 0.
 * @param[in] _size     how many.
 * @return `_size`; 0 where the append threw, which ends the write.
 *
 * No exception leaves it: it is called from C.
 */
static
std::size_t
append_text(
    void*       _context,
    const void* _data,
    std::size_t _size
)
{
    // nothing to append, or nowhere to append it
    if ( (_context == nullptr)  ||
         (_size == 0u)          ||
         (_data == nullptr) )
    {
        return 0u;
    }

    try
    {
        std::string* const text = static_cast<std::string*>(_context);

        text->append(static_cast<const char*>(_data),
                     _size);
    }
    catch (...)
    {
        return 0u;
    }

    return _size;
}

/**
 * @brief Runs a block of the language on an item: the call's `run_block`.
 *
 * @param[in,out] _call   the call.
 * @param[in]     _block  the block, as the call gave it.
 * @param[in]     _item   the value the block's sequence is given; null for
 *                        nothing.
 * @param[out]    _out    what the sequence came to; may be null.
 * @return the sequence's status, 0, 1 or 2; 2 for a block this call did not
 *         make or a run that threw.
 *
 * The block's handle names the block and the call's state. The first trouble
 * a block comes to is kept in the state, for the call to pass on. No
 * exception leaves it: it is called from C.
 */
static
int
run_block(
    struct dj_djin_call*        _call,
    const struct dj_djin_block* _block,
    const struct dj_value*      _item,
    struct dj_value*            _out
)
{
    (void)_call;

    // no block, or none of this interpreter's
    if ( (_block == nullptr)                      ||
         (_block->kind != D_DJIN_BLOCK_LANGUAGE)  ||
         (_block->handle == nullptr) )
    {
        return STATUS_TROUBLE;
    }

    const DBlockHandle* const handle =
        static_cast<const DBlockHandle*>(_block->handle);

    try
    {
        DOutcome done = handle->block->run(DValue::of(_item));

        // the first trouble a block came to: kept
        if ( (done.status == STATUS_TROUBLE) &&
             (!handle->state->troubled) )
        {
            handle->state->trouble  = done;
            handle->state->troubled = true;
        }

        // what it came to: given
        if (_out != nullptr)
        {
            d_value_move(_out,
                         done.result.get());
        }

        return done.status;
    }
    catch (...)
    {
        return STATUS_TROUBLE;
    }
}

/**
 * @brief Makes a trouble outcome.
 *
 * @param[in] _message  why.
 * @return trouble: nothing, status 2, the message, no span.
 */
static
DOutcome
trouble(
    const std::string& _message
)
{
    return DOutcome{ DValue(), STATUS_TROUBLE, _message, 0u, 0u };
}

/**
 * @brief Names a djin's commands, for a message.
 *
 * @param[in] _djin  the djin.
 * @return its commands' names, each after a comma and a space but the first.
 */
static
std::string
names_of(
    const struct dj_djin& _djin
)
{
    std::string out;

    // each command
    for (std::size_t i = 0u; i < _djin.command_count; ++i)
    {
        // a comma between two
        if (!out.empty())
        {
            out += ", ";
        }

        out += _djin.commands[i].name;
    }

    return out;
}

// DCall
//   struct: a call's storage, which the parse and the call borrow: the
// command's words and main's pointers to them; its blocks' texts, handles
// and records; the call's state; the text its two sinks took; and the value
// it leaves.
struct DCall
{
    std::vector<std::string>          words;
    std::vector<char*>                pointers;
    std::vector<std::string>          texts;
    std::vector<DBlockHandle>         handles;
    std::vector<struct dj_djin_block> records;
    DCallState                        state;
    std::string                       out_text;
    std::string                       err_text;
    DValue                            output;
};

/**
 * @brief Fills a call's storage: the words, main's pointers to them, and a
 *        record of each block.
 *
 * @param[out] _call     the storage, as made.
 * @param[in]  _command  the command, whose name is the first word where there
 *                       is none.
 * @param[in]  _argv     the command's words, its name first.
 * @param[in]  _blocks   its blocks of the language.
 * @param[in]  _skipped  how many words after the script's verb come before the
 *                       command's arguments.
 * @throws std::bad_alloc  where memory ran out.
 *
 * Each vector is reserved before it is filled, so that no word, text or
 * handle moves once a pointer to it is taken. A block's record holds its
 * kind, raw or of the language, its text, its place among the command's
 * arguments, and a handle of the block and the call's state.
 */
static
void
prepare(
    DCall&                          _call,
    const struct dj_djin_command&   _command,
    const std::vector<std::string>& _argv,
    const std::vector<DBlock>&      _blocks,
    std::size_t                     _skipped
)
{
    _call.words          = _argv;
    _call.state.troubled = false;

    // the command's name first, as argv[0]
    if (_call.words.empty())
    {
        _call.words.push_back(_command.name);
    }

    _call.pointers.reserve(_call.words.size() + 1u);
    _call.texts.reserve(_blocks.size());
    _call.handles.reserve(_blocks.size());
    _call.records.reserve(_blocks.size());

    // each word, as main's
    for (std::size_t i = 0u; i < _call.words.size(); ++i)
    {
        _call.pointers.push_back(&_call.words[i][0]);
    }

    _call.pointers.push_back(nullptr);

    // each block, a record of its text, whose handle is the block and the
    // state
    for (std::size_t i = 0u; i < _blocks.size(); ++i)
    {
        const std::size_t place = (_blocks[i].argument() > _skipped)
                                  ? (_blocks[i].argument() - _skipped)
                                  : 0u;

        _call.texts.push_back(_blocks[i].text());
        _call.handles.push_back(DBlockHandle{ &_blocks[i], &_call.state });
        _call.records.push_back(dj_djin_block{
            (re_std::uint32_t)sizeof(struct dj_djin_block),
            (_blocks[i].raw()) ? (re_std::uint32_t)D_DJIN_BLOCK_RAW
                               : (re_std::uint32_t)D_DJIN_BLOCK_LANGUAGE,
            _call.texts.back().data(),
            _call.texts.back().size(),
            place,
            nullptr,
            &_call.handles.back() });
    }

    return;
}

/**
 * @brief Parses a call's words with its command's `define`, and runs the
 *        command where the parse goes on.
 *
 * @param[in,out] _call     the call's storage, as prepare fills it.
 * @param[in]     _djin     the djin.
 * @param[in]     _command  its command, which has a `run`.
 * @param[in]     _input    the value the command is given.
 * @param[in]     _name     the djin's name and the command's, the parser's.
 * @param[in,out] _program  the program; or `nullptr`.
 * @return the command's status; for a parse that did not go on, 0 where the
 *         command line would end with 0, else 2.
 *
 * Nothing in it throws: the sinks catch what their own appends throw, so
 * the parser it makes is always released. Its output goes to the call's two
 * texts. A parse that does not go on is ended as the command line ends it:
 * help, a version or a completion script written to the output text, or a
 * failure to the error text. A parse that goes on fills the call as the
 * program's route fills it, with the input, null for nothing, the blocks
 * and run_block.
 */
static
int
parse_and_run(
    DCall&                        _call,
    const struct dj_djin&         _djin,
    const struct dj_djin_command& _command,
    const DValue&                 _input,
    const std::string&            _name,
    struct dj_cli_program*        _program
)
{
    const struct dj_pack_sink out    = { append_text, &_call.out_text };
    const struct dj_pack_sink err    = { append_text, &_call.err_text };
    struct dj_arg_parser      parser;  // filled before it is read
    int                       status = STATUS_TROUBLE;
    int                       made   = d_arg_parser_init(&parser,
                                                         _command.summary,
                                                         _name.c_str());

    d_arg_parser_set_output(&parser,
                            out,
                            err);

    // the command's options and operands
    if ( (made == D_ARG_OK)           &&
         (_command.define != nullptr) )
    {
        made = _command.define(_program,
                               &parser.command);
    }

    const int parsed = (made == D_ARG_OK)
                       ? d_arg_parser_parse(&parser,
                                            (int)_call.words.size(),
                                            _call.pointers.data())
                       : made;

    // a parse that does not go on: ended as the command line ends it
    if (parsed != D_ARG_OK)
    {
        status = (d_arg_parser_exit_to(&parser,
                                       parsed,
                                       out,
                                       err) == 0)
                 ? STATUS_YES
                 : STATUS_TROUBLE;
    }
    else
    {
        struct dj_djin_call call =
        {
            (re_std::uint32_t)sizeof(struct dj_djin_call),
            _program,
            &_djin,
            &_command,
            &parser.command,
            out,
            err,
            (_input.kind() == DValue::nothing) ? nullptr : _input.get(),
            _call.output.get(),
            (_call.records.empty()) ? nullptr : _call.records.data(),
            _call.records.size(),
            run_block
        };

        status = _command.run(&call);
    }

    d_arg_parser_release(&parser);

    return status;
}

/**
 * @brief Says what a call came to.
 *
 * @param[in,out] _call    the call's storage, after the call; its error text
 *                         loses its last newlines.
 * @param[in]     _status  the command's status.
 * @param[in]     _name    the djin's name and the command's.
 * @return the value it left, else the text it wrote, else nothing; its
 *         status, 0, 1, and any other trouble; and the message: for trouble,
 *         the first trouble a block came to, its span kept, else what it
 *         wrote to its standard error, else that it failed; otherwise what
 *         it wrote to its standard error.
 */
static
DOutcome
outcome_of(
    DCall&             _call,
    int                _status,
    const std::string& _name
)
{
    const int ended = ( (_status == STATUS_YES) ||
                        (_status == STATUS_NO) )
                      ? _status
                      : STATUS_TROUBLE;

    // trouble a block came to: passed on, its span kept
    if ( (ended == STATUS_TROUBLE) &&
         (_call.state.troubled) )
    {
        return _call.state.trouble;
    }

    DValue result;

    // the value it left, else the text it wrote
    if (_call.output.kind() != DValue::nothing)
    {
        result = _call.output;
    }
    else if (!_call.out_text.empty())
    {
        result = DValue::of_text(_call.out_text);
    }

    // what it wrote to standard error, its last newlines left off
    while ( (!_call.err_text.empty()) &&
            (_call.err_text[_call.err_text.size() - 1u] == '\n') )
    {
        _call.err_text.erase(_call.err_text.size() - 1u);
    }

    // trouble, with nothing written: that it failed
    if ( (ended == STATUS_TROUBLE) &&
         (_call.err_text.empty()) )
    {
        return DOutcome{ result, ended, _name + ": failed", 0u, 0u };
    }

    return DOutcome{ result, ended, _call.err_text, 0u, 0u };
}

/**
 * @brief Runs a djin's command, its arguments read as the command line's
 *        are: run's work.
 *
 * @param[in]     _djin     the djin.
 * @param[in]     _command  its command.
 * @param[in]     _argv     the command's words, its name first.
 * @param[in]     _input    the value the command is given.
 * @param[in]     _blocks   its blocks of the language.
 * @param[in]     _skipped  how many words after the script's verb come
 *                          before the command's arguments: 1 where the verb
 *                          is the djin's name and the command's is a word.
 * @param[in,out] _program  the program; or `nullptr`.
 * @return what the command came to, as run's.
 *
 * A command with nothing to run, or given a block of a kind it does not
 * take, is trouble before anything is made. Otherwise the call's storage is
 * prepared, its words parsed and the command run, and what it came to said.
 */
static
DOutcome
run_call(
    const struct dj_djin&           _djin,
    const struct dj_djin_command&   _command,
    const std::vector<std::string>& _argv,
    const DValue&                   _input,
    const std::vector<DBlock>&      _blocks,
    std::size_t                     _skipped,
    struct dj_cli_program*          _program
)
{
    const std::string name = std::string(_djin.name) + " " + _command.name;

    // a command with nothing to run yet
    if (_command.run == nullptr)
    {
        return trouble(name + " has nothing to run yet");
    }

    // each block, of a kind it takes
    for (const DBlock& block : _blocks)
    {
        // a raw block, to a command that takes none
        if ( (block.raw()) &&
             (_command.block != (re_std::uint32_t)D_DJIN_BLOCK_RAW) )
        {
            return trouble(name + " takes no raw block");
        }

        // a block of the language, to a command that takes none
        if ( (!block.raw()) &&
             (_command.block != (re_std::uint32_t)D_DJIN_BLOCK_LANGUAGE) )
        {
            return trouble(name + " takes no block of the language");
        }
    }

    DCall call;

    prepare(call,
            _command,
            _argv,
            _blocks,
            _skipped);

    return outcome_of(call,
                      parse_and_run(call,
                                    _djin,
                                    _command,
                                    _input,
                                    name,
                                    _program),
                      name);
}

/**
 * @brief Runs a djin's command named by a script's words.
 *
 * @param[in]     _djin     the djin.
 * @param[in]     _argv     the words: the djin's name, its command's, then
 *                          the command's arguments.
 * @param[in]     _blocks   the command's blocks.
 * @param[in]     _input    the value the command is given.
 * @param[in,out] _program  the program the command reports through; or
 *                          `nullptr`.
 * @return what the command came to, as run's; trouble, the djin's commands
 *         named, for no command's name or a name the djin has no command of.
 */
static
DOutcome
run_named(
    const struct dj_djin&           _djin,
    const std::vector<std::string>& _argv,
    const std::vector<DBlock>&      _blocks,
    const DValue&                   _input,
    struct dj_cli_program*          _program
)
{
    // no command named
    if (_argv.size() < 2u)
    {
        return trouble(std::string(_djin.name) + ": which command? its "
                       "commands: " + names_of(_djin));
    }

    const struct dj_djin_command* const command =
        d_djin_command_find(&_djin,
                            _argv[1].data(),
                            _argv[1].size());

    // a name the djin has no command of
    if (command == nullptr)
    {
        return trouble(std::string(_djin.name) + " has no command '" +
                       _argv[1] + "'; its commands: " + names_of(_djin));
    }

    return run_call(_djin,
                    *command,
                    std::vector<std::string>(_argv.begin() + 1,
                                             _argv.end()),
                    _input,
                    _blocks,
                    1u,
                    _program);
}


//==============================================================================
// 1.  RUNNING A DJIN'S COMMAND
//==============================================================================

/*
run
  run_call's, its words the arguments after the script's verb: no word
skipped.
*/
DOutcome
run(
    const struct dj_djin&           _djin,
    const struct dj_djin_command&   _command,
    const std::vector<std::string>& _argv,
    const DValue&                   _input,
    const std::vector<DBlock>&      _blocks,
    struct dj_cli_program*          _program
)
{
    return run_call(_djin,
                    _command,
                    _argv,
                    _input,
                    _blocks,
                    0u,
                    _program);
}

/*
add_djins
  Each djin of the set that has commands is a command of its name that takes
blocks; its words name the djin's command, which run_named runs. The set's
records and the program are held by address.
*/
void
add_djins(
    DCommands&                _commands,
    const struct dj_djin_set& _set,
    struct dj_cli_program*    _program
)
{
    const re_std::uint32_t count = d_djin_set_count(&_set);

    // each djin
    for (re_std::uint32_t i = 0u; i < count; ++i)
    {
        const struct dj_djin* const djin = d_djin_set_at(&_set,
                                                         i);

        // a djin with no command: no verb
        if ( (djin == nullptr)            ||
             (djin->commands == nullptr)  ||
             (djin->command_count == 0u) )
        {
            continue;
        }

        const DBlockCommandFn command =
            [djin, _program](const std::vector<std::string>& _argv,
                             const std::vector<DBlock>&      _blocks,
                             const DValue&                   _input)
            {
                return run_named(*djin,
                                 _argv,
                                 _blocks,
                                 _input,
                                 _program);
            };

        _commands.add_blocks(djin->name,
                             command);
    }

    return;
}

/*
raw_blocks
  A resolver over the set, held by address: words that name a djin of it and
one of its commands, the first two, give that command's block_end where it
takes a raw block, and nothing otherwise.
*/
DRawBlocks
raw_blocks(
    const struct dj_djin_set& _set
)
{
    const struct dj_djin_set* const set = &_set;

    return [set](const std::vector<std::string>& _words) -> DBlockEndFn
    {
        // no djin's name and command's
        if (_words.size() < 2u)
        {
            return nullptr;
        }

        const struct dj_djin* const djin = d_djin_set_find(set,
                                                           _words[0].data(),
                                                           _words[0].size());

        // no djin of the name
        if (djin == nullptr)
        {
            return nullptr;
        }

        const struct dj_djin_command* const command =
            d_djin_command_find(djin,
                                _words[1].data(),
                                _words[1].size());

        return ( (command != nullptr)                                    &&
                 (command->block == (re_std::uint32_t)D_DJIN_BLOCK_RAW)  &&
                 (command->block_end != nullptr) )
               ? command->block_end
               : nullptr;
    };
}

NS_END  // interp
NS_END  // djinterp


#endif  // floor, for now, and the 64-bit integer
