/*******************************************************************************
* djinterp [tools]                                               cli_program.hpp
*
* The command-line kit's C++ face: the program.
*   `cli::program` is a dj_cli_program over the parser it is. It derives from
* cli::DArgParser, so every definition CLI11's App makes - options, flags,
* option groups, settings - is made on it as on any parser, and `&app` is
* still the dj_arg_parser* the C calls take; it holds the kit's record,
* made by its constructor once the parser is, so that the standard options
* and the rule that an option given twice takes its last value come before
* the program's own definitions, and released by its destructor before the
* parser is.
*   COMMANDS. A command's work is any function object - a function, a
* functor, a lambda - called as `work(program, command)` with the program
* and the command the parse reached, and returning the status the program
* exits with, an int or a DExitStatus. The program keeps a copy of it, and
* frees it with itself. The work runs behind the C boundary's guard: an
* exception it lets out is reported as the program's error - its what(),
* or "out of memory" - and the run is trouble.
*   RUNNING. run() is the whole of main: the parse, its ending where it
* asked for one, and the work of the command it reached. parse_or_exit()
* and dispatch() are its halves, for a program with something to do
* between them. DArgParser's own parse() parses without the kit: no `/?`,
* no standard commands, the standard options unread - a program parses
* through these.
*   DIAGNOSTICS. report(), report_at(), note(), usage_error() and
* file_error() are the C reports with a message already composed; the GNU
* shape and the colour are theirs.
*   THE VERSION. Each constructor tells the kit how the program was built
* (D_CLI_BUILD_INIT), written where the constructor is compiled - in the
* program's own code, the constructors being inline - so that `--version
* --verbose` says it with nothing asked of the program; add_build() adds
* lines of its own.
*   PLUGINS. plugin_path(), plugin_versions() and plugin_privileged() are
* the program's say on where modules are looked for, what a module of
* another version gets, and whether a privileged run takes the plugin
* settings from its caller (cli_plugin.h).
*
* HOW TO USE
* ----------
*   Make a `cli::program` with the program's name and version, define its
* options and commands on it as on any parser, give each command its work,
* and return run(argc, argv) from main. A program with its own say on
* plugins gives it before run().
*
* OPTIONS
* -------
*   The kit's standard options and commands (cli_program.h), and the
* settings the kit keeps (cli_settings.h), on every program; each flag of
* DProgramFlags adds or takes away one of the standard behaviours.
*
* CONFIGURATION
* -------------
*   As the C program's (cfg_cli.h): D_CFG_CLI_PLUGINS and the plugin knobs
* decide what the plugin calls do; D_CFG_CLI_PRIVILEGED_OPTION 0 refuses
* any say on a privileged run but the build's.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/tools/cli/cli_program.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Exit statuses and severities
         1.  DExitStatus
         2.  DSeverity
    2.  Program flags
         1.  DProgramFlags
         2.  DPluginVersions
         3.  DPluginPrivileged
2.  THE PROGRAM
    -----------
    1.  The class
         1.  DProgram
3.  INTERNALS
    ---------
    1.  A command's work
4.  DEFINITIONS
    -----------
    1.  Making and releasing
    2.  Commands
    3.  Running
    4.  Settings and queries
    5.  Diagnostics
    6.  Internals
*/

#ifndef DJINTERP_TOOLS_CLI_PROGRAM_HPP
#define DJINTERP_TOOLS_CLI_PROGRAM_HPP 1

// std
#include <exception>  // std::exception
#include <ostream>    // std::ostream
#include <string>     // std::string
// djinterp
#include "../../cpp/djinterp.hpp"                     // framework root
#include "../../c/util/sink_common.h"                 // dj_pack_sink
#include "../../modules/parse/cpp/cli/arg_parser/arg_parser.hpp"  // DArgParser,
                                                                  // DCommand,
                                                                  // DCString,
                                                                  // DText,
                                                                  // guard
#include "./c/cli_plugin.h"                           // dj_cli_plugin_host,
                                                      // the plugin calls
#include "./c/cli_program.h"                          // dj_cli_program,
                                                      // D_CLI_BUILD_INIT
#include "./cli_io.hpp"                               // DStream
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


namespace djinterp
{
namespace cli
{

// the argument parser's names, which a program makes its definitions
// with, carried by the kit's namespace, so that `kit::command` and
// `kit::program` are spelled alike
using namespace ::djinterp::parse::cli;


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Exit statuses and severities
//------------------------------------------------------------------------------
// 1.1.1
// DExitStatus
//   enum: the grammar's exit statuses (GRAMMAR.html, section 8): done, done
// and the answer is no, and trouble.
struct DExitStatus
{
    // value
    //   enum: the statuses, as the kit numbers them.
    enum value
    {
        ok      = D_CLI_EXIT_OK,
        no      = D_CLI_EXIT_NO,
        trouble = D_CLI_EXIT_TROUBLE
    };
};

// 1.1.2
// DSeverity
//   enum: the dj_cli_severity values: what a diagnostic names itself.
struct DSeverity
{
    // value
    //   enum: the severities, as the kit numbers them.
    enum value
    {
        error   = D_CLI_SEVERITY_ERROR,
        warning = D_CLI_SEVERITY_WARNING,
        note    = D_CLI_SEVERITY_NOTE
    };
};

// 1.2    Program flags
//------------------------------------------------------------------------------
// 1.2.1
// DProgramFlags
//   enum: the D_CLI_PROGRAM_* flags, combined with `|`: a program with
// commands; one that reads response files; one whose help keeps the
// argument parser's own layout; one that says an error without its word;
// one that takes a unique prefix of a long name for the name; and one whose
// commands that change a file write standard output unless given `-i`.
// djinterp's own programs set none of the last four.
struct DProgramFlags
{
    // value
    //   enum: the flags, as the kit numbers them.
    enum value
    {
        commands        = D_CLI_PROGRAM_COMMANDS,
        response_files  = D_CLI_PROGRAM_RESPONSE_FILES,
        parser_help     = D_CLI_PROGRAM_PARSER_HELP,
        plain_errors    = D_CLI_PROGRAM_PLAIN_ERRORS,
        abbreviations   = D_CLI_PROGRAM_ABBREVIATIONS,
        edits_to_output = D_CLI_PROGRAM_EDITS_TO_OUTPUT
    };
};

// 1.2.2
// DPluginVersions
//   enum: the dj_cli_plugin_versions values: what a program does with a
// module of another version of it - the build's choice, refuse it, or load
// it with a warning.
struct DPluginVersions
{
    // value
    //   enum: the choices, as the kit numbers them.
    enum value
    {
        build_default = D_CLI_PLUGIN_VERSIONS_DEFAULT,
        refuse        = D_CLI_PLUGIN_VERSIONS_REFUSE,
        warn          = D_CLI_PLUGIN_VERSIONS_WARN
    };
};

// 1.2.3
// DPluginPrivileged
//   enum: the dj_cli_plugin_privileged values: what a privileged run does
// with the plugin settings from its caller's sources - the build's choice,
// refuse them, or take them, said.
struct DPluginPrivileged
{
    // value
    //   enum: the choices, as the kit numbers them.
    enum value
    {
        build_default = D_CLI_PLUGIN_PRIVILEGED_DEFAULT,
        refuse        = D_CLI_PLUGIN_PRIVILEGED_REFUSE,
        trust         = D_CLI_PLUGIN_PRIVILEGED_TRUST
    };
};


//==============================================================================
// 2.  THE PROGRAM
//==============================================================================

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DProgram
//   class: a parser with the kit's conventions, and the commands' work.
// Every member that names a C call does what the call's contract says
// (cli_program.h, cli_plugin.h); kit() is the record those calls take. Like
// the parser it is, a program is neither copied nor moved.
class DProgram
    : public DArgParser
{
public:
    // making and releasing

    /**
     * @brief Makes a program; d_arg_parser_init, then d_cli_program_init.
     *
     * @param[in] _name         the program's own name, as diagnostics begin
     *                          and usage lines show it.
     * @param[in] _version      its version, as `--version` prints it after
     *                          the name; empty for none.
     * @param[in] _description  what it does, as its help begins.
     * @param[in] _flags        DProgramFlags values.
     * @post   made() says whether the kit's record was made; a program that
     *         was not ends every run with DExitStatus::trouble. The build is
     *         the one the constructor was compiled in.
     */
    DProgram(
        DCString         _name,
        DCString         _version,
        DCString         _description = DCString(),
        re_std::uint32_t _flags = 0u
    ) D_NOEXCEPT;

    /**
     * @brief Makes a module's program from the host that runs it;
     *        d_arg_parser_init under the host's command, then
     *        d_cli_program_init_plugin.
     *
     * @param[in] _host         the host, as the module's run function was
     *                          given it.
     * @param[in] _description  what the module does, as its help begins.
     * @param[in] _flags        DProgramFlags values.
     * @post   made() says whether the kit's record was made. The build is
     *         the module's, as the constructor was compiled in it.
     */
    explicit
    DProgram(
        const ::dj_cli_plugin_host& _host,
        DCString                    _description = DCString(),
        re_std::uint32_t            _flags = 0u
    ) D_NOEXCEPT;

    /**
     * @brief Lets go of the kit's record before the parser goes, freeing the
     *        copies of the commands' work.
     */
    ~DProgram();

    /**
     * @brief Says whether the program was made whole: the kit's record, its
     *        standard options, and every command's work kept.
     *
     * @return whether it was; a program that was not ends every run in trouble,
     *         and says why.
     */
    bool made() const D_NOEXCEPT;

    /**
     * @brief Adds a command under the root, its work a copy of a function
     *        object; d_cli_program_add_command.
     *
     * @note Making the copy throws what its copy constructor or `new` throws.
     *
     * @param[in] _name         the command's name.
     * @param[in] _description  its line in the help.
     * @param[in] _work         the work, copied.
     * @return the command, or a NULL handle when it could not be made.
     */
    template<typename Function>
    cli::DCommand add_command(
        DCString _name,
        DCString _description,
        Function _work
    );

    /**
     * @brief Adds a command under a command given, its work a copy of a
     *        function object; d_cli_program_add_command.
     *
     * @note The copy is held in a holder made with `new`, which the program
     *       frees with `delete` through release_context, or at once when the
     *       command could not be made; making it throws what the copy
     *       constructor or `new` throws.
     *
     * @param[in] _parent       the command it goes under.
     * @param[in] _name         the command's name.
     * @param[in] _description  its line in the help.
     * @param[in] _work         the work, copied.
     * @return the command, or a NULL handle when it could not be made.
     */
    template<typename Function>
    cli::DCommand add_command(
        cli::DCommand _parent,
        DCString     _name,
        DCString     _description,
        Function     _work
    );

    /**
     * @brief Adds a command under the root that only groups subcommands, with
     *        no work of its own; d_cli_program_add_command.
     *
     * @param[in] _name         the command's name.
     * @param[in] _description  its line in the help.
     * @return the command, or a NULL handle when it could not be made.
     */
    cli::DCommand add_command(
        DCString _name,
        DCString _description
    );

    /**
     * @brief Adds a command under a command given that only groups subcommands,
     *        with no work of its own; d_cli_program_add_command.
     *
     * @param[in] _parent       the command it goes under.
     * @param[in] _name         the command's name.
     * @param[in] _description  its line in the help.
     * @return the command, or a NULL handle when it could not be made.
     */
    cli::DCommand add_command(
        cli::DCommand _parent,
        DCString     _name,
        DCString     _description
    );

    /**
     * @brief Sets the root's own work, for a program of one command or a
     *        module; d_cli_program_set_main.
     *
     * @param[in] _work  the work, copied into a holder made with `new`, freed
     *                   as add_command's is.
     * @return the program; a failure - memory alone - leaves the root with no
     *         work.
     */
    template<typename Function>
    DProgram& set_main(
        Function _work
    );

    /**
     * @brief Adds a command under the root whose work is a module's;
     *        d_cli_program_add_plugin.
     *
     * @param[in] _name         the command's name, and the module's.
     * @param[in] _description  its line in the help.
     * @return the command, or a NULL handle when it could not be made.
     */
    cli::DCommand add_plugin(
        DCString _name,
        DCString _description
    );

    /**
     * @brief Adds a command under a command given whose work is a module's;
     *        d_cli_program_add_plugin.
     *
     * @param[in] _parent       the command it goes under.
     * @param[in] _name         the command's name, and the module's.
     * @param[in] _description  its line in the help.
     * @return the command, or a NULL handle when it could not be made.
     */
    cli::DCommand add_plugin(
        cli::DCommand _parent,
        DCString     _name,
        DCString     _description
    );

    /**
     * @brief Sets where a run looks for modules first, over the build's knob,
     *        for the program's runs; d_cli_program_set_plugin_path.
     *
     * @param[in] _path  the list, copied; empty for none.
     * @return the C call's status; a want of memory leaves the setting as it
     *         was.
     */
    DStatus plugin_path(
        DCString _path
    ) D_NOEXCEPT;

    /**
     * @brief Sets what a run does with a module of another version, over the
     *        build's knob, for the program's runs;
     *        d_cli_program_set_plugin_versions.
     *
     * @param[in] _versions  what it does.
     * @return the program.
     */
    DProgram& plugin_versions(
        cli::DPluginVersions::value _versions
    ) D_NOEXCEPT;

    /**
     * @brief Sets what a privileged run does with the plugin settings from the
     *        caller's sources; d_cli_program_set_plugin_privileged.
     *
     * @param[in] _privileged  what it does.
     * @return whether it was set: false where it came after the program's first
     *         parse, or the build takes no say.
     */
    bool plugin_privileged(
        cli::DPluginPrivileged::value _privileged
    ) D_NOEXCEPT;

    // running: d_cli_program_run, d_cli_program_parse and
    // d_cli_program_dispatch; reached() is the command the last parse
    // reached, the root when it reached none

    /**
     * @brief Runs the program on main's arguments: the parse, its ending, or
     *        the work of the command it reached; d_cli_program_run.
     *
     * @param[in] _argc  the argument count.
     * @param[in] _argv  the arguments, `_argv[0]` the program's path;
     *                   `char**` converts.
     * @return the status main returns.
     */
    int run(
        int                _argc,
        const char* const* _argv
    );

    /**
     * @brief Parses main's arguments, and ends a parse that called for an
     *        end; d_cli_program_parse.
     *
     * @param[in]  _argc         the argument count.
     * @param[in]  _argv         the arguments.
     * @param[out] _exit_status  receives the status to exit with when the
     *                           parse ended the run; untouched otherwise.
     * @return `true` when the program is to exit with `_exit_status`;
     *         `false` when it goes on.
     */
    bool parse_or_exit(
        int                _argc,
        const char* const* _argv,
        int&               _exit_status
    );

    /**
     * @brief Runs the work of the command the last parse reached;
     *        d_cli_program_dispatch.
     *
     * @return the work's status; DExitStatus::trouble for a command with no
     *         work, a usage error.
     */
    int dispatch();

    /**
     * @brief Says which command the last parse reached; d_cli_program_command.
     *
     * @return the command; a NULL handle before a parse.
     */
    cli::DCommand reached() const D_NOEXCEPT;

    /**
     * @brief Sets where results and diagnostics go, the parser's help and
     *        failure messages with them; d_cli_program_set_output.
     *
     * @note DArgParser's output(), which would leave the kit's own, is hidden.
     *
     * @param[in] _out  the sink for results, which must outlive its use.
     * @param[in] _err  the sink for diagnostics, which must outlive its use.
     * @return the program.
     */
    DProgram& output(
        ::dj_pack_sink _out,
        ::dj_pack_sink _err
    ) D_NOEXCEPT;

    /**
     * @brief Sets where results and diagnostics go, as streams; each through
     *        the face's stream_sink.
     *
     * @param[in,out] _out  the stream for results, which must outlive its use.
     * @param[in,out] _err  the stream for diagnostics, which must outlive its
     *                      use.
     * @return the program.
     */
    DProgram& output(
        std::ostream& _out,
        std::ostream& _err
    ) D_NOEXCEPT;

    /**
     * @brief Says the verbosity the last parse left, from -v and -q;
     *        d_cli_program_verbosity.
     *
     * @return the verbosity.
     */
    int verbosity() const D_NOEXCEPT;

    /**
     * @brief Says whether a stream takes colour, as the last parse left
     *        `--colour`; d_cli_program_colour.
     *
     * @param[in] _stream  the stream.
     * @return whether it does.
     */
    bool coloured(
        DStream::value _stream
    ) const D_NOEXCEPT;

    /**
     * @brief A command's full name, as a user types it: `bitwisedom gen`;
     *        d_cli_command_path.
     *
     * @param[in] _command  the command; a NULL handle for the root.
     * @return the name; std::bad_alloc, as std::string throws it, when it
     *         cannot be made.
     */
    std::string path_of(
        cli::DCommand _command
    ) const;

    /**
     * @brief Adds a line of the program's own, `KEY: VALUE`, after how the
     *        program was built in what `--version --verbose` says;
     *        d_cli_program_add_build.
     *
     * @param[in] _key    the line's key.
     * @param[in] _value  its value.
     * @return the C call's status; a want of memory is kept, as made() says.
     */
    DStatus add_build(
        DCString _key,
        DCString _value
    ) D_NOEXCEPT;

    /**
     * @brief Says a diagnostic as the program's, its message given whole -
     *        lower case, no full stop; d_cli_report.
     *
     * @note The message is written as `%.*s`, so that one holding `%` is
     *       written as it is, and one holding a NUL is cut there. It does not
     *       fail.
     *
     * @param[in] _severity  the severity.
     * @param[in] _message   the message.
     */
    void report(
        DSeverity::value _severity,
        const DText&      _message
    ) const D_NOEXCEPT;

    /**
     * @brief Says a diagnostic at a place in a file, as report does;
     *        d_cli_report_at.
     *
     * @param[in] _severity  the severity.
     * @param[in] _file      the file, or NULL for none.
     * @param[in] _line      its line, or 0 or less for none.
     * @param[in] _column    its column, or 0 or less for none.
     * @param[in] _message   the message.
     */
    void report_at(
        DSeverity::value _severity,
        DCString         _file,
        long             _line,
        long             _column,
        const DText&      _message
    ) const D_NOEXCEPT;

    /**
     * @brief Says a note at a level of verbosity, as report does; d_cli_note.
     *
     * @param[in] _level    the least verbosity it is said at.
     * @param[in] _message  the message.
     */
    void note(
        int         _level,
        const DText& _message
    ) const D_NOEXCEPT;

    /**
     * @brief Says a usage error over a command, as report does;
     *        d_cli_usage_error.
     *
     * @param[in] _command  the command whose help the error points to.
     * @param[in] _message  the message.
     * @return DExitStatus::trouble, for the work to return.
     */
    int usage_error(
        cli::DCommand _command,
        const DText&  _message
    ) const D_NOEXCEPT;

    /**
     * @brief Says a usage error over the program's own command, as report does.
     *
     * @param[in] _message  the message.
     * @return DExitStatus::trouble, for the work to return.
     */
    int usage_error(
        const DText& _message
    ) const D_NOEXCEPT;

    /**
     * @brief Says a file's failure; d_cli_file_error.
     *
     * @param[in] _doing   what was being done: "reading", "writing".
     * @param[in] _path    the file.
     * @param[in] _errnum  the errno value.
     * @return DExitStatus::trouble, for the work to return.
     */
    int file_error(
        DCString _doing,
        DCString _path,
        int      _errnum
    ) const D_NOEXCEPT;

    /**
     * @brief The kit's record, for the C calls.
     *
     * @return the record.
     */
    ::dj_cli_program& kit() D_NOEXCEPT;

    /**
     * @brief The kit's record, for the C calls.
     *
     * @return the record.
     */
    const ::dj_cli_program& kit() const D_NOEXCEPT;

private:
    D_DELETED_FN(DProgram(const DProgram& _other))
    D_DELETED_FN(DProgram& operator=(const DProgram& _other))

    ::dj_cli_program m_program;
};


//==============================================================================
// 3.  INTERNALS
//==============================================================================

// 3.1    A command's work
//------------------------------------------------------------------------------
NS_INTERNAL

    // the parser's own helpers, which the kit's work and names run through:
    // its guard against exceptions, their words, a context's release, and
    // a buffer that becomes a std::string
    using ::djinterp::parse::cli::internal::exception_words;
    using ::djinterp::parse::cli::internal::guard;
    using ::djinterp::parse::cli::internal::release_context;
    using ::djinterp::parse::cli::internal::DScratch;

    // 3.1.1
    // DWorkHolder
    //   class: a command's work as the program keeps it: the program, and a
    // copy of the function object.
    template<typename Function>
    class DWorkHolder
    {
    public:
        /**
         * @brief Keeps the program, and a copy of the function.
         *
         * @param[in,out] _program   the program, which outlives the holder.
         * @param[in]     _function  the function, copied.
         */
        DWorkHolder(
            DProgram&       _program,
            const Function& _function
        );

        /**
         * @brief Calls the function with the program and the command.
         *
         * @param[in,out] _command  the command the parse reached.
         * @return what the function returns, cast to an int: the status.
         */
        int run(
            ::dj_arg_command* _command
        );

    private:
        DProgram* m_program;
        Function  m_function;
    };

    // 3.1.2
    // DWorkCall
    //   class: the work work_function guards: the holder's function called
    // with the program and the command.
    template<typename Function>
    class DWorkCall
    {
    public:
        typedef int result_type;

        /**
         * @brief Takes the holder from the context the C program hands back,
         *        and the command.
         *
         * @param[in,out] _context  the context: the holder.
         * @param[in,out] _command  the command the parse reached.
         */
        DWorkCall(
            void*             _context,
            ::dj_arg_command* _command
        ) D_NOEXCEPT;

        /**
         * @brief Runs the holder's function, with the command.
         *
         * @return the status the function returns.
         */
        int operator()() const;

    private:
        DWorkHolder<Function>* m_holder;
        ::dj_arg_command*      m_command;
    };

    // 3.1.3
    // DWorkFailure
    //   class: guard's handler for a command's work: what was thrown, said
    // as the program's error, and trouble.
    class DWorkFailure
    {
    public:
        typedef int result_type;

        /**
         * @brief Keeps the program a failure is said through.
         *
         * @param[in] _program  the program.
         */
        explicit
        DWorkFailure(
            const ::dj_cli_program* _program
        ) D_NOEXCEPT;

        /**
         * @brief Says what was thrown, or that memory ran out, as the program's
         *        error.
         *
         * @note Out of memory first; then the words exception_words finds, or a
         *       sentence for a throw of no standard type.
         *
         * @param[in] _exception      what was thrown; NULL for a throw of no
         *                            standard type.
         * @param[in] _out_of_memory  whether memory ran out.
         * @return DExitStatus::trouble.
         */
        int operator()(
            const std::exception* _exception,
            bool                  _out_of_memory
        ) const;

    private:
        const ::dj_cli_program* m_program;
    };

    // 3.1.4
    /**
     * @brief Runs a command's work as a dj_cli_command_fn: DWorkCall, under the
     *        guard.
     *
     * @param[in,out] _program  the program.
     * @param[in,out] _command  the command the parse reached.
     * @param[in,out] _context  the holder, which the C program hands back.
     * @return the status the work returns - an int, or anything that converts
     *         to one; trouble for a throw, said as the program's error, where
     *         C++ exceptions are on.
     */
    template<typename Function>
    int
    work_function(
        ::dj_cli_program* _program,
        ::dj_arg_command* _command,
        void*             _context
    );

NS_END  // internal


//==============================================================================
// 4.  DEFINITIONS
//==============================================================================

// 4.1    Making and releasing
//------------------------------------------------------------------------------
/*
DProgram
  The parser first, as DArgParser makes it; then the kit's record over it,
before any definition of the program's, and the build the constructor is
compiled in.
*/
inline
DProgram::DProgram(
    DCString         _name,
    DCString         _version,
    DCString         _description,
    re_std::uint32_t _flags
) D_NOEXCEPT
    : DArgParser(_description,
                 _name),
      m_program()
{
    const ::dj_cli_build build = D_CLI_BUILD_INIT;

    (void)d_cli_program_init(&m_program,
                             this,
                             _name.get(),
                             _version.get(),
                             _flags);
    d_cli_program_set_build(&m_program,
                            &build);
}

/*
DProgram
  As the first, for a plugin host's command: the parser is named for the host's
command, and the record is made as a module's, over the host.
*/
inline
DProgram::DProgram(
    const ::dj_cli_plugin_host& _host,
    DCString                    _description,
    re_std::uint32_t            _flags
) D_NOEXCEPT
    : DArgParser(_description,
                 DCString(_host.command)),
      m_program()
{
    const ::dj_cli_build build = D_CLI_BUILD_INIT;

    (void)d_cli_program_init_plugin(&m_program,
                                    this,
                                    &_host,
                                    _flags);
    d_cli_program_set_build(&m_program,
                            &build);
}

/*
DProgram::~DProgram
  The record goes before the parser does, freeing the copies of the commands'
work.
*/
inline
DProgram::~DProgram()
{
    d_cli_program_release(&m_program);
}

/*
DProgram::made
  A record made has its name, and a status that says nothing failed since; a
failed one was released to nothing but why.
*/
inline
bool DProgram::made() const D_NOEXCEPT
{
    return ( (m_program.name != D_NULLPTR) &&
             (m_program.status == static_cast<int>(D_ARG_OK)) );
}

// 4.2    Commands
//------------------------------------------------------------------------------
/*
DProgram::add_command
  A top-level command: add_command under no parent.
*/
template<typename Function>
inline
cli::DCommand DProgram::add_command(
    DCString _name,
    DCString _description,
    Function _work
)
{
    return add_command(cli::DCommand(),
                       _name,
                       _description,
                       _work);
}

/*
DProgram::add_command
  The C call, with the work in a holder made with `new`; the program frees it
with `delete` through release_context, or at once when the command could not be
made.
*/
template<typename Function>
inline
cli::DCommand DProgram::add_command(
    cli::DCommand _parent,
    DCString     _name,
    DCString     _description,
    Function     _work
)
{
    return cli::DCommand(d_cli_program_add_command(
                            &m_program,
                            _parent.get(),
                            _name.get(),
                            _description.get(),
                            &internal::work_function<Function>,
                            new internal::DWorkHolder<Function>(*this,
                                                                _work),
                            &internal::release_context<
                                internal::DWorkHolder<Function> >));
}

/*
DProgram::add_command
  A top-level command with no work of its own: add_command under no parent.
*/
inline
cli::DCommand DProgram::add_command(
    DCString _name,
    DCString _description
)
{
    return add_command(cli::DCommand(),
                       _name,
                       _description);
}

/*
DProgram::add_command
  The C call: d_cli_program_add_command, with no work.
*/
inline
cli::DCommand DProgram::add_command(
    cli::DCommand _parent,
    DCString     _name,
    DCString     _description
)
{
    return cli::DCommand(d_cli_program_add_command(&m_program,
                                                   _parent.get(),
                                                   _name.get(),
                                                   _description.get(),
                                                   D_NULLPTR,
                                                   D_NULLPTR,
                                                   D_NULLPTR));
}

/*
DProgram::set_main
  The C call, d_cli_program_set_main, with the work in a holder made with `new`,
freed as add_command's is.
*/
template<typename Function>
inline
DProgram& DProgram::set_main(
    Function _work
)
{
    (void)d_cli_program_set_main(
              &m_program,
              &internal::work_function<Function>,
              new internal::DWorkHolder<Function>(*this,
                                                  _work),
              &internal::release_context<internal::DWorkHolder<Function> >);

    return *this;
}

/*
DProgram::add_plugin
  A top-level plugin command: add_plugin under no parent.
*/
inline
cli::DCommand DProgram::add_plugin(
    DCString _name,
    DCString _description
)
{
    return add_plugin(cli::DCommand(),
                      _name,
                      _description);
}

/*
DProgram::add_plugin
  The C call: d_cli_program_add_plugin.
*/
inline
cli::DCommand DProgram::add_plugin(
    cli::DCommand _parent,
    DCString     _name,
    DCString     _description
)
{
    return cli::DCommand(d_cli_program_add_plugin(&m_program,
                                                  _parent.get(),
                                                  _name.get(),
                                                  _description.get()));
}

// 4.3    Running
//------------------------------------------------------------------------------
/*
DProgram::run
  The C call: d_cli_program_run.
*/
inline
int DProgram::run(
    int                _argc,
    const char* const* _argv
)
{
    return d_cli_program_run(&m_program,
                             _argc,
                             _argv);
}

/*
DProgram::parse_or_exit
  The C call: d_cli_program_parse.
*/
inline
bool DProgram::parse_or_exit(
    int                _argc,
    const char* const* _argv,
    int&               _exit_status
)
{
    return d_cli_program_parse(&m_program,
                               _argc,
                               _argv,
                               &_exit_status);
}

/*
DProgram::dispatch
  The C call: d_cli_program_dispatch.
*/
inline
int DProgram::dispatch()
{
    return d_cli_program_dispatch(&m_program);
}

/*
DProgram::reached
  The C call: d_cli_program_command.
*/
inline
cli::DCommand DProgram::reached() const D_NOEXCEPT
{
    return cli::DCommand(d_cli_program_command(&m_program));
}

// 4.4    Settings and queries
//------------------------------------------------------------------------------
/*
DProgram::output
  The C call: d_cli_program_set_output.
*/
inline
DProgram& DProgram::output(
    ::dj_pack_sink _out,
    ::dj_pack_sink _err
) D_NOEXCEPT
{
    d_cli_program_set_output(&m_program,
                             _out,
                             _err);

    return *this;
}

/*
DProgram::output
  Each stream as a sink, through the face's stream_sink.
*/
inline
DProgram& DProgram::output(
    std::ostream& _out,
    std::ostream& _err
) D_NOEXCEPT
{
    return output(stream_sink(_out),
                  stream_sink(_err));
}

/*
DProgram::verbosity
  The C call: d_cli_program_verbosity.
*/
inline
int DProgram::verbosity() const D_NOEXCEPT
{
    return d_cli_program_verbosity(&m_program);
}

/*
DProgram::coloured
  The C call: d_cli_program_colour.
*/
inline
bool DProgram::coloured(
    DStream::value _stream
) const D_NOEXCEPT
{
    return d_cli_program_colour(&m_program,
                                static_cast<int>(_stream));
}

/*
DProgram::path_of
  The C call, d_cli_command_path, into a scratch buffer; no command is the
program's own.
*/
inline
std::string DProgram::path_of(
    cli::DCommand _command
) const
{
    internal::DScratch name;

    (void)d_cli_command_path((_command.get() != D_NULLPTR)
                             ? _command.get()
                             : &m_program.parser->command,
                             name.get());

    return name.str();
}

/*
DProgram::add_build
  The C call: d_cli_program_add_build.
*/
inline
DStatus DProgram::add_build(
    DCString _key,
    DCString _value
) D_NOEXCEPT
{
    return DStatus(d_cli_program_add_build(&m_program,
                                           _key.get(),
                                           _value.get()));
}

/*
DProgram::plugin_path
  The C call: d_cli_program_set_plugin_path.
*/
inline
DStatus DProgram::plugin_path(
    DCString _path
) D_NOEXCEPT
{
    return DStatus(d_cli_program_set_plugin_path(&m_program,
                                                 _path.get()));
}

/*
DProgram::plugin_versions
  The C call: d_cli_program_set_plugin_versions.
*/
inline
DProgram& DProgram::plugin_versions(
    cli::DPluginVersions::value _versions
) D_NOEXCEPT
{
    d_cli_program_set_plugin_versions(&m_program,
                                      static_cast<int>(_versions));

    return *this;
}

/*
DProgram::plugin_privileged
  The C call: d_cli_program_set_plugin_privileged.
*/
inline
bool DProgram::plugin_privileged(
    cli::DPluginPrivileged::value _privileged
) D_NOEXCEPT
{
    return d_cli_program_set_plugin_privileged(&m_program,
                                               static_cast<int>(_privileged));
}

/*
DProgram::kit
  The record itself.
*/
inline
::dj_cli_program& DProgram::kit() D_NOEXCEPT
{
    return m_program;
}

/*
DProgram::kit
  The record itself, to read.
*/
inline
const ::dj_cli_program& DProgram::kit() const D_NOEXCEPT
{
    return m_program;
}

// 4.5    Diagnostics
//------------------------------------------------------------------------------
/*
DProgram::report
  The C report, d_cli_report, with the message as `%.*s`, so that a message
holding `%` is written as it is, and one that holds a NUL is cut there.
*/
inline
void DProgram::report(
    DSeverity::value _severity,
    const DText&      _message
) const D_NOEXCEPT
{
    d_cli_report(&m_program,
                 static_cast<int>(_severity),
                 "%.*s",
                 static_cast<int>(_message.size()),
                 _message.data());

    return;
}

/*
DProgram::report_at
  As report, at a place in a file: d_cli_report_at.
*/
inline
void DProgram::report_at(
    DSeverity::value _severity,
    DCString         _file,
    long             _line,
    long             _column,
    const DText&      _message
) const D_NOEXCEPT
{
    d_cli_report_at(&m_program,
                    static_cast<int>(_severity),
                    _file.get(),
                    _line,
                    _column,
                    "%.*s",
                    static_cast<int>(_message.size()),
                    _message.data());

    return;
}

/*
DProgram::note
  As report, at a level of verbosity: d_cli_note.
*/
inline
void DProgram::note(
    int         _level,
    const DText& _message
) const D_NOEXCEPT
{
    d_cli_note(&m_program,
               _level,
               "%.*s",
               static_cast<int>(_message.size()),
               _message.data());

    return;
}

/*
DProgram::usage_error
  As report, as a usage error over a command: d_cli_usage_error, whose status it
returns.
*/
inline
int DProgram::usage_error(
    cli::DCommand _command,
    const DText&  _message
) const D_NOEXCEPT
{
    return d_cli_usage_error(&m_program,
                             _command.get(),
                             "%.*s",
                             static_cast<int>(_message.size()),
                             _message.data());
}

/*
DProgram::usage_error
  A usage error over the program's own command.
*/
inline
int DProgram::usage_error(
    const DText& _message
) const D_NOEXCEPT
{
    return usage_error(cli::DCommand(),
                       _message);
}

/*
DProgram::file_error
  The C call: d_cli_file_error.
*/
inline
int DProgram::file_error(
    DCString _doing,
    DCString _path,
    int      _errnum
) const D_NOEXCEPT
{
    return d_cli_file_error(&m_program,
                            _doing.get(),
                            _path.get(),
                            _errnum);
}

// 4.6    Internals
//------------------------------------------------------------------------------
/*
DWorkHolder::DWorkHolder<Function>
  Keeps the program, and a copy of the function.
*/
template<typename Function>
inline
internal::DWorkHolder<Function>::DWorkHolder(
    DProgram&       _program,
    const Function& _function
)
    : m_program(&_program),
      m_function(_function)
{}

/*
DWorkHolder::run
  The function, called with the program and the command; what it returns, cast
to an int, is the status.
*/
template<typename Function>
inline
int internal::DWorkHolder<Function>::run(
    ::dj_arg_command* _command
)
{
    return static_cast<int>(m_function(*m_program,
                                       cli::DCommand(_command)));
}

/*
DWorkCall::DWorkCall<Function>
  The context the C program hands back is the holder.
*/
template<typename Function>
inline
internal::DWorkCall<Function>::DWorkCall(
    void*             _context,
    ::dj_arg_command* _command
) D_NOEXCEPT
    : m_holder(static_cast<DWorkHolder<Function>*>(_context)),
      m_command(_command)
{}

/*
DWorkCall::operator()
  The holder's run, with the command.
*/
template<typename Function>
inline
int internal::DWorkCall<Function>::operator()() const
{
    return m_holder->run(m_command);
}

/*
DWorkFailure::DWorkFailure
  Keeps the program the failure is said through.
*/
inline
internal::DWorkFailure::DWorkFailure(
    const ::dj_cli_program* _program
) D_NOEXCEPT
    : m_program(_program)
{}

/*
DWorkFailure::operator()
  Out of memory first; then the words exception_words finds for what was thrown,
or a sentence for a throw of no standard type.
*/
inline
int internal::DWorkFailure::operator()(
    const std::exception* _exception,
    bool                  _out_of_memory
) const
{
    const char* const words = internal::exception_words(_exception);

    d_cli_report(m_program,
                 static_cast<int>(D_CLI_SEVERITY_ERROR),
                 "%s",
                 (_out_of_memory)
                 ? "out of memory"
                 : (words != D_NULLPTR)
                   ? words
                   : "the command ended with an exception of no standard "
                     "type");

    return D_CLI_EXIT_TROUBLE;
}

/*
work_function
  The work is called through the holder, which the C program hands back as the
context; what it returns - an int, or anything that converts to one, an
DExitStatus among them - is the status. A throw is caught by the guard where C++
exceptions are on, and said as the program's error.
*/
template<typename Function>
inline
int
internal::work_function(
    ::dj_cli_program* _program,
    ::dj_arg_command* _command,
    void*             _context
)
{
    return internal::guard(internal::DWorkCall<Function>(_context,
                                                         _command),
                           internal::DWorkFailure(_program));
}

}  // namespace cli
}  // namespace djinterp


#endif  // DJINTERP_TOOLS_CLI_PROGRAM_HPP
