/*******************************************************************************
* djinterp [tools]                                                  cli_edit.hpp
*
* The command-line kit's C++ face: commands that change a file.
*   `cli::edit` is the dj_cli_edit record a command keeps, with the C calls of
* cli_edit.h as its members: the operand - bound, if the command asks, to
* the std::string the command reads the file's name from - and the options
* for where the result goes, added each where the command's other
* definitions put it; then, after the parse, where the result goes, whether
* `-n` was given, and the result written there, whole or not at all. The
* rule is the program's: by default (A) the file is written back where it
* was read, and a program made with DProgramFlags::edits_to_output (B)
* writes standard output unless given `-i`.
*
* HOW TO USE
* ----------
*   Keep a cli::edit in the command. Declare its operand with add_operand where
* the command's operands are, and its options with add_options where its options
* are; in the command's work, ask target() and dry_run() where the result goes,
* and write it with write(). record() is the C record, for the calls of
* cli_edit.h.
*
* OPTIONS
* -------
*   `-o FILE`, `-n`, and `-i` where the program writes standard output by
* default, as the program's flags make it.
*
* CONFIGURATION
* -------------
*   DProgramFlags::edits_to_output, a program's flag (cli_program.hpp), chooses
* between the two defaults; nothing at build time.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/tools/cli/cli_edit.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.25
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Where the result goes
         1.  DEditPlace
2.  THE EDIT
    --------
    1.  The class
         1.  DEdit
3.  DEFINITIONS
    -----------
    1.  Making
    2.  Defining
    3.  Writing
*/

#ifndef DJINTERP_TOOLS_CLI_EDIT_HPP
#define DJINTERP_TOOLS_CLI_EDIT_HPP 1

// std
#include <string>  // std::string
// djinterp
#include "../../cpp/djinterp.hpp"                         // framework root
#include "../../modules/parse/cpp/cli/arg_parser/arg_parser.hpp"  // DCommand,
                                                                  // DOption,
                                                                  // DCString,
                                                                  // DText,
                                                                  // DStatus
#include "./c/cli_edit.h"                                 // dj_cli_edit, the C
                                                          // calls
#include "./cli_program.hpp"                              // DProgram


namespace djinterp
{
namespace cli
{


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Where the result goes
//------------------------------------------------------------------------------
// 1.1.1
// DEditPlace
//   enum: the dj_cli_edit_place values: back over the file read; to the file
// `-o` names; or to standard output.
struct DEditPlace
{
    // value
    //   enum: the places, as dj_cli_edit_place numbers them.
    enum value
    {
        back   = D_CLI_EDIT_BACK,
        out    = D_CLI_EDIT_OUT,
        output = D_CLI_EDIT_OUTPUT
    };
};


//==============================================================================
// 2.  THE EDIT
//==============================================================================

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DEdit
//   class: what a command that changes a file was given, and where its result
// goes. Every member that names a C call does what the call's contract says
// (cli_edit.h); record() is the record those calls take. A copy refers to
// the same options.
class DEdit
{
public:
    /**
     * @brief Makes an edit with nothing added (D_CLI_EDIT_INIT).
     */
    DEdit() D_NOEXCEPT;

    /**
     * @brief Adds the command's operand, the file it changes, required;
     *        d_cli_edit_add_operand.
     *
     * @param[in,out] _program  the program, whose flags choose the rule.
     * @param[in]     _command  the command.
     * @param[in]     _name     the operand's name: `SHEET`.
     * @param[in]     _what     what the command changes: "the sheet".
     * @return the operand; a NULL handle when it could not be added, the
     *         program's run then saying why.
     */
    cli::DOption add_operand(
        DProgram&    _program,
        cli::DCommand _command,
        DCString     _name,
        DCString     _what
    ) D_NOEXCEPT;

    /**
     * @brief Adds the command's operand, as above, bound to the string the
     *        file's name is read into, as CLI11's add_option(name,
     *        variable) binds one.
     *
     * @param[in,out] _program  the program.
     * @param[in]     _command  the command.
     * @param[in]     _name     the operand's name.
     * @param[in]     _what     what the command changes.
     * @param[out]    _file     the string, which must outlive the parse.
     * @return the operand, or a NULL handle, as above.
     */
    cli::DOption add_operand(
        DProgram&    _program,
        cli::DCommand _command,
        DCString     _name,
        DCString     _what,
        std::string& _file
    );

    /**
     * @brief Adds the command's options for where its result goes - `-o FILE`
     *        and `-n`, and for B `-i` - where the command's other options are
     *        added; d_cli_edit_add_options.
     *
     * @param[in,out] _program  the program, whose flags choose the rule; the
     *                          want of memory is kept in its status.
     * @param[in]     _command  the command.
     * @param[in]     _what     what the command changes, as its help names it.
     * @return the C call's status: ok; or the first failure.
     */
    cli::DStatus add_options(
        DProgram&    _program,
        cli::DCommand _command,
        DCString     _what
    ) D_NOEXCEPT;

    /**
     * @brief Says, after a parse, where the result goes, `-n` aside;
     *        d_cli_edit_target.
     *
     * @param[in] _program  the program.
     * @return the place.
     */
    DEditPlace::value target(
        const DProgram& _program
    ) const D_NOEXCEPT;

    /**
     * @brief Says, after a parse, whether `-n` was given; d_cli_edit_dry_run.
     *
     * @return whether it was.
     */
    bool dry_run() const D_NOEXCEPT;

    /**
     * @brief Writes the result where it goes: nothing after `-n`, a file
     *        whole or not at all, or standard output through the program's
     *        own output; d_cli_edit_write.
     *
     * @param[in] _program  the program, which says a failure.
     * @param[in] _data     the bytes; a std::string converts.
     * @return DExitStatus::ok, or DExitStatus::trouble, said, the file as it
     *         was.
     */
    int write(
        const DProgram& _program,
        const DText&     _data
    ) const D_NOEXCEPT;

    /**
     * @brief The record, for the C calls.
     *
     * @return the record.
     */
    ::dj_cli_edit& record() D_NOEXCEPT;

    /**
     * @brief The record, for the C calls.
     *
     * @return the record.
     */
    const ::dj_cli_edit& record() const D_NOEXCEPT;

private:
    ::dj_cli_edit m_edit;
};


//==============================================================================
// 3.  DEFINITIONS
//==============================================================================

// 3.1    Making
//------------------------------------------------------------------------------
/*
DEdit
  D_CLI_EDIT_INIT, field by field, as C++98 initializes no member with a braced
list.
*/
inline
DEdit::DEdit() D_NOEXCEPT
{
    m_edit.operand  = D_NULLPTR;
    m_edit.out      = D_NULLPTR;
    m_edit.dry_run  = D_NULLPTR;
    m_edit.in_place = D_NULLPTR;
}

// 3.2    Defining
//------------------------------------------------------------------------------
/*
DEdit::add_operand
  The C call, d_cli_edit_add_operand, on the program's record.
*/
inline
cli::DOption DEdit::add_operand(
    DProgram&    _program,
    cli::DCommand _command,
    DCString     _name,
    DCString     _what
) D_NOEXCEPT
{
    return cli::DOption(d_cli_edit_add_operand(&_program.kit(),
                                               _command.get(),
                                               &m_edit,
                                               _name.get(),
                                               _what.get()));
}

/*
DEdit::add_operand
  As the first, the operand then bound to the string once it is made.
*/
inline
cli::DOption DEdit::add_operand(
    DProgram&    _program,
    cli::DCommand _command,
    DCString     _name,
    DCString     _what,
    std::string& _file
)
{
    cli::DOption operand = add_operand(_program,
                                       _command,
                                       _name,
                                       _what);

    // the string the name is read into
    if (operand.valid())
    {
        operand.bind(_file);
    }

    return operand;
}

/*
DEdit::add_options
  The C call: d_cli_edit_add_options, on the program's record.
*/
inline
cli::DStatus DEdit::add_options(
    DProgram&    _program,
    cli::DCommand _command,
    DCString     _what
) D_NOEXCEPT
{
    return cli::DStatus(d_cli_edit_add_options(&_program.kit(),
                                               _command.get(),
                                               &m_edit,
                                               _what.get()));
}

// 3.3    Writing
//------------------------------------------------------------------------------
/*
DEdit::target
  The C call: d_cli_edit_target, on the record.
*/
inline
DEditPlace::value DEdit::target(
    const DProgram& _program
) const D_NOEXCEPT
{
    return static_cast<DEditPlace::value>(
               d_cli_edit_target(&_program.kit(),
                                 &m_edit));
}

/*
DEdit::dry_run
  The C call: d_cli_edit_dry_run, on the record.
*/
inline
bool DEdit::dry_run() const D_NOEXCEPT
{
    return d_cli_edit_dry_run(&m_edit);
}

/*
DEdit::write
  The C call: d_cli_edit_write, on the record.
*/
inline
int DEdit::write(
    const DProgram& _program,
    const DText&     _data
) const D_NOEXCEPT
{
    return d_cli_edit_write(&_program.kit(),
                            &m_edit,
                            _data.data(),
                            _data.size());
}

/*
DEdit::record
  The record itself.
*/
inline
::dj_cli_edit& DEdit::record() D_NOEXCEPT
{
    return m_edit;
}

/*
DEdit::record
  The record itself, to read.
*/
inline
const ::dj_cli_edit& DEdit::record() const D_NOEXCEPT
{
    return m_edit;
}

}  // namespace cli
}  // namespace djinterp


#endif  // DJINTERP_TOOLS_CLI_EDIT_HPP
