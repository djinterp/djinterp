/*******************************************************************************
* djinterp [tools]                                              cli_internal.hpp
*
* What the command line's sources share: sheets read and written back, rows
* and values as a command line names them, and output.
*   A SHEET operand is a path, `-` for standard input, or `example:NAME` for
* a built-in example (GRAMMAR.html, R13); read, it is any of the three JSON
* shapes exchange.hpp reads, and remembers which, so that a changed sheet is
* written back in the shape it came in. A changed sheet goes back where it
* came from, whole or not at all; `-o FILE` sends it elsewhere, standard
* input's goes to standard output, and an example, which has nowhere to go
* back to, must be given `-o` - the kit's rule A (cli_edit.hpp), whose
* operand and options every changing command takes.
*   A change that would give the sheet an error it does not have - an
* expression naming a row that is gone, a value with no range - is refused,
* and nothing written, unless `-f` says to write it anyway: the window can
* undo a change, and a command line cannot.
*   Every diagnostic about a sheet is placed at it - `uart.json: error:
* UART_CR_EN: ...` - and one about a place in its text at that place -
* `uart.json:3:7: error: ...` - as compilers place theirs.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/cli/cli_internal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHEETS IN AND OUT
    -----------------
    1.  Reading one
         1.  DSource
         2.  read_source
    2.  Where it goes
         1.  DDestination
         2.  add_destination
         3.  add_sheet
    3.  Writing it
         1.  sheet_text
         2.  new_errors
         3.  store
2.  ROWS AND VALUES
    ---------------
    1.  Rows
         1.  row_named
         2.  shown_name
    2.  Numbers
         1.  read_value
             read_number
    3.  Words
         1.  choice_of / word_list / nearest
         2.  bad_word
         3.  level_words
    4.  Options
         1.  given
3.  OUTPUT
    ------
    1.  Text
         1.  emit / say
         2.  table
         3.  plural
    2.  Formats
         1.  add_format
             json_wanted
    3.  Diagnostics
         1.  report_issues
         2.  report_new_issues
         3.  report_lines
    4.  Dates
         1.  today
4.  COMMANDS
    --------
    1.  Headings
         1.  READING
             CHANGING
    2.  gen
         1.  DGenRequest
         2.  add_gen_options
         3.  run_gen
    3.  The commands
         1.  add_read_commands
             add_edit_commands
             add_row_commands
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_CLI_CLI_INTERNAL_HPP
#define DJINTERP_TOOLS_BITWISEDOM_CLI_CLI_INTERNAL_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/tools/cli/cli.hpp"  // the command-line kit
// bitwisedom
#include "../../../../../inc/djinterp/tools/bitwisedom/exchange.hpp"  // DJsonShape
#include "../../../../../inc/djinterp/tools/bitwisedom/resolve.hpp"  // DResolution
#include "../../../../../inc/djinterp/tools/bitwisedom/sheet.hpp"  // DSheet,
                                                                   // DWide


namespace bitwisedom
{
namespace cmd
{

// kit
//   namespace: djinterp's command-line kit, its C++ face.
namespace kit = ::djinterp::cli;


//==============================================================================
// 1.  SHEETS IN AND OUT
//==============================================================================

// 1.1    Reading one
//------------------------------------------------------------------------------
// 1.1.1
// DSource
//   struct: a SHEET operand, read: the operand as given, the sheet, the shape
// its JSON came in, and whether it is a built-in example.
struct DSource
{
    std::string operand;
    DSheet      doc;
    DJsonShape  shape   = DJsonShape::sheet;
    bool        example = false;
};

// 1.1.2
// read_source
/**
 * @brief Reads a SHEET operand.
 *
 * @param[in]  _program  the program, which says what went wrong.
 * @param[in]  _operand  the operand: a path, `-`, or `example:NAME`.
 * @param[out] _source   the sheet, when it was read.
 * @return `true` if it was read; `false`, having said why at the operand.
 */
D_NODISCARD
bool
read_source(
    kit::DProgram&     _program,
    const std::string& _operand,
    DSource&           _source
);

// 1.2    Where it goes
//------------------------------------------------------------------------------
// 1.2.1
// DDestination
//   struct: where a changed sheet goes, as the kit's edit keeps it: back
// where it came from, `-o FILE` elsewhere, `-n` nowhere; and `-f`, there
// even with errors the change gave it.
struct DDestination
{
    kit::DEdit edit;
    bool       force = false;
};

// 1.2.2
// add_destination
/**
 * @brief Adds a changing command's `-o, --out=FILE` and `-n, --dry-run`, the
 *        kit's, and `-f, --force`, bound to a destination.
 *
 * @note A failure is the program's to say when it runs.
 *
 * @param[in,out] _program      the program.
 * @param[in]     _command      the command.
 * @param[in,out] _destination  the destination the options are bound to.
 */
void
add_destination(
    kit::DProgram& _program,
    kit::DCommand   _command,
    DDestination&  _destination
);

// 1.2.3
// add_sheet
/**
 * @brief Adds a changing command's SHEET operand, required: the sheet written
 *        back where it was read.
 *
 * @param[in,out] _program      the program.
 * @param[in]     _command      the command.
 * @param[in,out] _destination  the destination, whose edit keeps the operand.
 * @param[out]    _sheet        receives the sheet's name, which must outlive
 *                              the parse.
 */
void
add_sheet(
    kit::DProgram& _program,
    kit::DCommand   _command,
    DDestination&  _destination,
    std::string&   _sheet
);

// 1.3    Writing it
//------------------------------------------------------------------------------
// 1.3.1
// sheet_text
/**
 * @brief Writes a sheet as the text of a shape: a sheet file, a bitfield, or an
 *        export.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _shape  the shape.
 * @param[in] _date   the date an export's header is written with.
 * @return the text, as the model's writer for the shape writes it.
 */
D_NODISCARD
std::string
sheet_text(
    const DSheet&      _sheet,
    DJsonShape         _shape,
    const std::string& _date
);

// 1.3.2
// new_errors
/**
 * @brief Counts the errors a change gave a sheet: for each row, those it has
 *        beyond what it had.
 *
 * @param[in] _before  the resolution before the change.
 * @param[in] _after   the resolution after it.
 * @return how many; an error reworded, its bits moved, is not one, and one a
 *         removed row took with it is not counted against another.
 */
D_NODISCARD
int
new_errors(
    const DResolution& _before,
    const DResolution& _after
);

// 1.3.3
// store
/**
 * @brief Writes a changed sheet where it goes, and says what changed.
 *
 * @note The issues the change brought are said, always. A change that gave
 *       the sheet errors (new_errors) is refused, nothing written, unless
 *       `-f` was given - in a dry run too, which says what a real run would.
 *       The change is said as a note at `-v`, or, with `-n`, always, the
 *       file left as it was.
 *
 * @param[in] _program      the program.
 * @param[in] _command      the command, for a usage error.
 * @param[in] _source       the sheet as it was read, now changed.
 * @param[in] _destination  where it goes.
 * @param[in] _change       what changed, as a note says it.
 * @param[in] _before       the sheet's resolution before the change.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_TROUBLE, said, when it was refused or
 *         could not be written.
 */
D_NODISCARD
int
store(
    kit::DProgram&      _program,
    kit::DCommand        _command,
    const DSource&      _source,
    const DDestination& _destination,
    const std::string&  _change,
    const DResolution&  _before
);


//==============================================================================
// 2.  ROWS AND VALUES
//==============================================================================

// 2.1    Rows
//------------------------------------------------------------------------------
// 2.1.1
// row_named
/**
 * @brief Finds the row a ROW operand names: a symbol's macro name, a row's
 *        own name where one row has it, or a group's name.
 *
 * @param[in] _program     the program.
 * @param[in] _command     the command, for the usage error.
 * @param[in] _resolution  the sheet's resolution.
 * @param[in] _name        the name.
 * @param[in] _option      what gave the name - `--in`, `ROW` - for the
 *                         error.
 * @return the row's id; 0, the error said, when none or several have it.
 */
D_NODISCARD
int
row_named(
    kit::DProgram&     _program,
    kit::DCommand       _command,
    const DResolution& _resolution,
    const std::string& _name,
    const std::string& _option
);

// 2.1.2
// shown_name
/**
 * @brief Names a row as a person names it: a symbol by its macro name, a group
 *        by its own.
 *
 * @param[in] _row  the row.
 * @return the name.
 */
D_NODISCARD
std::string
shown_name(
    const DResolvedRow& _row
);

// 2.2    Numbers
//------------------------------------------------------------------------------
// 2.2.1
// read_value / read_number
/**
 * @brief Reads an integer as the grammar writes one (GRAMMAR.html, section 4),
 *        of any width.
 *
 * @param[in]  _text      the text: decimal unless 0x, 0o or 0b says otherwise,
 *                        a leading zero not octal, `_` between digits, `-`
 *                        before a negative one.
 * @param[out] _value     the value; a negative one as its 64-bit two's
 *                        complement.
 * @param[out] _negative  whether it was written negative.
 * @param[out] _error     why the text is not an integer.
 * @return `true` if the text is an integer.
 */
D_NODISCARD
bool
read_value(
    const std::string& _text,
    DWide&             _value,
    bool&              _negative,
    std::string&       _error
);

/**
 * @brief Reads an integer as read_value does, held in 64 bits, signed.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  the value.
 * @return `true` if the text is an integer that fits.
 */
D_NODISCARD
bool
read_number(
    const std::string& _text,
    DI64&              _value
);

// 2.3    Words
//------------------------------------------------------------------------------
// 2.3.1
// choice_of / word_list / nearest
/**
 * @brief Finds a word's place among a choice's words.
 *
 * @param[in] _word   the word, whole.
 * @param[in] _words  the choice's words.
 * @return its place; -1 for none.
 */
D_NODISCARD
int
choice_of(
    const std::string&              _word,
    const std::vector<std::string>& _words
);

/**
 * @brief Writes words as a list says them: "c or cpp".
 *
 * @param[in] _words  the words.
 * @return the text: each word after the first after ", ", the last after " or
 *         ".
 */
D_NODISCARD
std::string
word_list(
    const std::vector<std::string>& _words
);

/**
 * @brief Finds the word a mistyped one most likely meant.
 *
 * @param[in] _word   the word typed.
 * @param[in] _words  the choice's words.
 * @return the word at the least edit distance, if no more than a third of the
 *         word's length (at least 1); else the one word the typed one begins,
 *         as an abbreviation; else "".
 */
D_NODISCARD
std::string
nearest(
    const std::string&              _word,
    const std::vector<std::string>& _words
);

// 2.3.2
// bad_word
/**
 * @brief Says the usage error of an option given a word it does not take: the
 *        words it does, and the one meant, where one is near enough.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  the command.
 * @param[in]     _option   the option.
 * @param[in]     _word     the word given.
 * @param[in]     _words    the words it takes.
 * @return D_CLI_EXIT_TROUBLE, for the work to return.
 */
D_NODISCARD
int
bad_word(
    kit::DProgram&                  _program,
    kit::DCommand                    _command,
    const std::string&              _option,
    const std::string&              _word,
    const std::vector<std::string>& _words
);

// 2.3.3
// level_words
/**
 * @brief Lists the language levels' words, as the sheet file writes them: c99
 *        ... cpp23, in standard's order.
 *
 * @return the words: each standard's name in lower case, `+` as `p`.
 */
D_NODISCARD
std::vector<std::string>
level_words();

// 2.4    Options
//------------------------------------------------------------------------------
// 2.4.1
// given
/**
 * @brief Says whether an option was given in the last parse, by any of its
 *        names: `--emit` for `--emit` and `--no-emit` alike.
 *
 * @param[in] _command  the command.
 * @param[in] _option   one of the option's names.
 * @return whether it was.
 */
D_NODISCARD
bool
given(
    kit::DCommand       _command,
    const std::string& _option
);


//==============================================================================
// 3.  OUTPUT
//==============================================================================

// 3.1    Text
//------------------------------------------------------------------------------
// 3.1.1
// emit / say
/**
 * @brief Writes text to the program's output, its results' stream.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _text     the text.
 */
void
emit(
    kit::DProgram&     _program,
    const std::string& _text
);

/**
 * @brief Writes text to the program's errors' stream, where what is said about
 *        the work goes (GRAMMAR.html, R17).
 *
 * @param[in,out] _program  the program.
 * @param[in]     _text     the text.
 */
void
say(
    kit::DProgram&     _program,
    const std::string& _text
);

// 3.1.2
// table
/**
 * @brief Lays rows of columns out as text a person reads: each column as wide
 *        as its widest cell, two spaces between, no blanks at a line's end.
 *
 * @param[in] _rows  the rows.
 * @return the text.
 */
D_NODISCARD
std::string
table(
    const std::vector<std::vector<std::string>>& _rows
);

// 3.1.3
// plural
/**
 * @brief Writes a count and its noun: "1 error", "2 errors".
 *
 * @param[in] _count  the count.
 * @param[in] _noun   the noun, singular.
 * @return the text.
 */
D_NODISCARD
std::string
plural(
    long        _count,
    const char* _noun
);

// 3.2    Formats
//------------------------------------------------------------------------------
// 3.2.1
// add_format / json_wanted
/**
 * @brief Adds `--format=text|json`: the text a person reads, or the JSON a
 *        script reads.
 *
 * @param[in]  _command  the command.
 * @param[out] _format   receives the format; text when not given.
 */
void
add_format(
    kit::DCommand _command,
    std::string& _format
);

/**
 * @brief Whether a command's `--format` asked for JSON.
 *
 * @param[in,out] _program  the program, which says a usage error.
 * @param[in]     _command  the command.
 * @param[in]     _format   the word given.
 * @param[out]    _ok       `false`, the usage error said, for a word it does
 *                          not take.
 * @return `true` for json.
 */
D_NODISCARD
bool
json_wanted(
    kit::DProgram&     _program,
    kit::DCommand       _command,
    const std::string& _format,
    bool&              _ok
);

// 3.3    Diagnostics
//------------------------------------------------------------------------------
// 3.3.1
// report_issues
/**
 * @brief Says a sheet's issues, each at the sheet and named for its row:
 *        `uart.json: warning: UART_CR_EN: ...`.
 *
 * @param[in,out] _program     the program.
 * @param[in]     _operand     the sheet's name, as given.
 * @param[in]     _resolution  the sheet's resolution.
 * @return how many are errors.
 */
int
report_issues(
    kit::DProgram&     _program,
    const std::string& _operand,
    const DResolution& _resolution
);

// 3.3.2
// report_new_issues
/**
 * @brief Says the issues a change brought - those the sheet has after it and
 *        did not before - as report_issues says them.
 *
 * @note A row removed that an expression named is heard of when it happens. An
 *       issue is the same before and after when its row, its severity and its
 *       words are.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _operand  the sheet's name, as given.
 * @param[in]     _before   the resolution before the change.
 * @param[in]     _after    the resolution after it.
 */
void
report_new_issues(
    kit::DProgram&     _program,
    const std::string& _operand,
    const DResolution& _before,
    const DResolution& _after
);

// 3.3.3
// report_lines
/**
 * @brief Says lines of the model's - a read's notes, an import's - each where
 *        it says it is: `line 3: ...` at line 3 of the file.
 *
 * @param[in,out] _program   the program.
 * @param[in]     _severity  their severity.
 * @param[in]     _file      the file.
 * @param[in]     _lines     the lines.
 */
void
report_lines(
    kit::DProgram&                  _program,
    int                             _severity,
    const std::string&              _file,
    const std::vector<std::string>& _lines
);

// 3.4    Dates
//------------------------------------------------------------------------------
// 3.4.1
// today
/**
 * @brief Says the local date as a banner writes it, YYYY.MM.DD, through dtime's
 *        d_localtime.
 *
 * @return the date.
 */
D_NODISCARD
std::string
today();


//==============================================================================
// 4.  COMMANDS
//==============================================================================

// 4.1    Headings
//------------------------------------------------------------------------------
// 4.1.1
// READING / CHANGING
//   constants: the headings help lists the commands under.
inline constexpr const char* reading  = "Reading a sheet";
inline constexpr const char* changing = "Making and changing a sheet";

// 4.2    gen
//------------------------------------------------------------------------------
// 4.2.1
// DGenRequest
//   struct: what `gen` was asked: the sheet, the files to write, the
// generator's settings over the sheet's, the banner's date, and whether
// only to check. `example` is bitwisedom-gen's `--example NAME`.
struct DGenRequest
{
    std::string sheet;
    std::string example;
    std::string out;
    std::string self_test;
    std::string bitfield;
    std::string everything;
    std::string lang;
    std::string form;
    std::string style;
    std::string level;
    std::string word;
    std::string date;
    bool        check = false;
};

// 4.2.2
// add_gen_options
/**
 * @brief Adds gen's options, as bitwisedom-gen always took them, each bound to
 *        a request.
 *
 * @param[in]     _command  the command.
 * @param[in,out] _request  the request they are bound to.
 */
void
add_gen_options(
    kit::DCommand _command,
    DGenRequest& _request
);

// 4.2.3
// run_gen
/**
 * @brief Does gen's work.
 *
 * @param[in] _program  the program.
 * @param[in] _command  the command, for its usage errors.
 * @param[in] _request  what was asked.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_NO when the sheet has errors, the
 *         header written without them; D_CLI_EXIT_TROUBLE.
 */
D_NODISCARD
int
run_gen(
    kit::DProgram&     _program,
    kit::DCommand       _command,
    const DGenRequest& _request
);

// 4.3    The commands
//------------------------------------------------------------------------------
// 4.3.1
// add_read_commands / add_edit_commands / add_row_commands
/**
 * @brief Adds the commands that read a sheet, each with its work.
 *
 * @param[in,out] _program  the program.
 */
void
add_read_commands(
    kit::DProgram& _program
);

/**
 * @brief Adds the commands that make a sheet or a row - new, import, add and
 *        change - each with its work, in the order the grammar lists them.
 *
 * @param[in,out] _program  the program.
 */
void
add_edit_commands(
    kit::DProgram& _program
);

/**
 * @brief Adds the commands that rearrange a sheet's rows or change the rest of
 *        it - duplicate, remove, rename, move, sort, set, get and op - each
 *        with its work, in the order the grammar lists them.
 *
 * @param[in,out] _program  the program.
 */
void
add_row_commands(
    kit::DProgram& _program
);

}  // namespace cmd
}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_CLI_CLI_INTERNAL_HPP
