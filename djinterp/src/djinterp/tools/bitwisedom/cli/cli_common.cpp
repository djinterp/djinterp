/*******************************************************************************
* djinterp [tools]                                                cli_common.cpp
*
* What the command line's sources share: sheets read and written back, rows
* and values as a command line names them, and output.
*   A file is read and written through the kit - `-` the standard stream,
* a write whole or not at all - and its text read and written by the
* model, so the command line holds no format of its own. An integer is read
* as the grammar writes one, then handed to the model's reader in the form
* that reader takes, so a leading zero is never octal here as it is in C.
*   A change is judged by what it did to the sheet's errors, row by row: one
* that gave a row an error it did not have is refused unless forced, and
* every issue it brought is said either way.
*   The window's SHEET operands are taken here too, by read_source's rules,
* so that `bitwisedom gui` refuses what the commands refuse, in their words
* - or, reporting, says so of each and hands the window every one, as
* ruling 25 has it by default (window_sheet_opens). An example is a named
* operand, `example:NAME`, read through the kit, which says so when a file
* has the operand's name too (ruling 11).
*   bitwisedom's djin is kept here too, so that the window's module, which
* links the commands, registers the same rows (cli.hpp, 3): `keys` and
* `sheets`, each a choice by the knob's own numbers.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/cli/cli_common.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./cli_internal.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::max, std::min
#include <cctype>     // std::isdigit, std::isxdigit, std::tolower
#include <cstddef>    // std::size_t
#include <cstdio>     // std::snprintf
#include <cstring>    // std::strlen
#include <ctime>      // std::time, std::time_t, std::tm
#include <map>        // std::map
#include <string>     // std::string, std::to_string
#include <utility>    // std::move
#include <vector>     // std::vector
// bitwisedom
#include "../../../../../inc/djinterp/tools/bitwisedom/bits.hpp"  // parse_wide
#include "../../../../../inc/djinterp/tools/bitwisedom/cimport.hpp"  // looks_like_sheet, import_code
#include "../../../../../inc/djinterp/tools/bitwisedom/cimport_options.hpp"  // DImportOptions
#include "../../../../../inc/djinterp/tools/bitwisedom/cli.hpp"  // window_sheet_of, window_sheet_opens
#include "../../../../../inc/djinterp/tools/bitwisedom/codegen.hpp"  // generate, standard_name
#include "../../../../../inc/djinterp/tools/bitwisedom/examples.hpp"  // example_names
#include "../../../../../inc/djinterp/tools/bitwisedom/exchange.hpp"  // read_json_sheet
#include "../../../../../inc/djinterp/tools/bitwisedom/persist.hpp"  // save_sheet
#include "../../../../../inc/djinterp/tools/bitwisedom/version.hpp"  // BITWISEDOM_PROGRAM
// djinterp
#include "../../../../../inc/djinterp/c/dtime.h"  // d_localtime
#include "../../../../../inc/djinterp/c/option/option_env.h"  // the djin's frame
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // the registry
#include "../../../../../inc/djinterp/config/tools/bitwisedom/cfg_bitwisedom.h"  // the knobs
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // int32_t,
                                                              // uint32_t,
                                                              // INT64_MAX,
                                                              // INT64_MIN


namespace bitwisedom
{
namespace cmd
{

namespace
{

// EXAMPLE_PREFIX / EXAMPLE_WHAT
//   constants: the prefix of a named operand that is a built-in example,
// without its colon (GRAMMAR.html, R13); and what one is, as the kit's
// warning of a file with its name says it.
const char* const EXAMPLE_PREFIX = "example";
const char* const EXAMPLE_WHAT   = "the built-in example";

// formats
//   constant: --format's words.
const std::vector<std::string> formats = { "text", "json" };

/**
 * @brief Counts the errors each row has.
 *
 * @param[in] _resolution  the sheet's resolution.
 * @return the counts, by id; the sheet's own under 0.
 *
 * how many errors each row has, by its id; the sheet's own under 0.
 */
std::map<int, int>
errors_by_row(
    const DResolution& _resolution
)
{
    std::map<int, int> out;

    // each issue, counted against its row when an error
    for (const DIssue& each : _resolution.issues)
    {
        out[each.row] += (each.level == DSeverity::error) ? 1 : 0;
    }

    return out;
}

/**
 * @brief Writes text to a sink, when it has a writer and there is text.
 *
 * @param[in] _sink  the sink.
 * @param[in] _text  the text.
 */
void
write_to(
    const ::dj_pack_sink& _sink,
    const std::string&    _text
)
{
    // a sink to write to, and something to write
    if ( (_sink.write != nullptr) &&
         (!_text.empty()) )
    {
        (void)_sink.write(_sink.context,
                          _text.data(),
                          _text.size());
    }

    return;
}

/**
 * @brief Counts the edits - a letter put in, taken out or changed - from one
 *        word to another, as the parser's suggestions count them.
 *
 * @param[in] _from  one word.
 * @param[in] _to    the other.
 * @return how many.
 */
std::size_t
distance(
    const std::string& _from,
    const std::string& _to
)
{
    std::vector<std::size_t> above(_to.size() + 1u);
    std::vector<std::size_t> here(_to.size() + 1u);

    // the first row: the distance from nothing
    for (std::size_t j = 0; j <= _to.size(); ++j)
    {
        above[j] = j;
    }

    // each character of the first word
    for (std::size_t i = 1; i <= _from.size(); ++i)
    {
        here[0] = i;

        // each of the second
        for (std::size_t j = 1; j <= _to.size(); ++j)
        {
            const std::size_t change = above[j - 1u] +
                                       ((_from[i - 1u] == _to[j - 1u]) ? 0u
                                                                       : 1u);

            here[j] = std::min(std::min(above[j] + 1u,
                                        here[j - 1u] + 1u),
                               change);
        }

        above.swap(here);
    }

    return above[_to.size()];
}

/**
 * @brief Splits a line of the model's that begins with where it is into the
 *        place and the rest.
 *
 * @param[in]  _line    the line.
 * @param[out] _row     receives its line; 0 for none.
 * @param[out] _column  receives its column; 0 for none.
 * @return the rest; a line that does not begin so, whole.
 *
 * A line of the model's that begins with where it is - "line 3: ...", "line 3,
 * column 7: ..." - split into the place and the rest; a line that does not
 * keeps its whole text, at no place.
 */
std::string
place_of(
    const std::string& _line,
    long&              _row,
    long&              _column
)
{
    _row    = 0;
    _column = 0;

    const std::string head = "line ";

    // no place
    if (_line.compare(0,
                      head.size(),
                      head) != 0)
    {
        return _line;
    }

    std::size_t at  = head.size();
    long        row = 0;

    // the row's digits
    while ( (at < _line.size()) &&
            (std::isdigit(static_cast<unsigned char>(_line[at]))) )
    {
        row = row * 10 + (_line[at++] - '0');
    }

    long column = 0;

    // a column after the line
    if (_line.compare(at,
                      9,
                      ", column ") == 0)
    {
        at += 9u;

        // the column's digits
        while ( (at < _line.size()) &&
                (std::isdigit(static_cast<unsigned char>(_line[at]))) )
        {
            column = column * 10 + (_line[at++] - '0');
        }
    }

    // the colon that ends the place
    if ( (row <= 0) ||
         (_line.compare(at,
                        2,
                        ": ") != 0) )
    {
        return _line;
    }

    _row    = row;
    _column = column;

    return _line.substr(at + 2u);
}

/**
 * @brief Says a digit's value in a base.
 *
 * @param[in] _digit  the digit.
 * @param[in] _base   the base.
 * @return the value; -1 when it is none of that base's.
 *
 * a digit's value in a base, -1 when it is none of that base's.
 */
int
digit_of(
    char _digit,
    int  _base
)
{
    const int lower = std::tolower(static_cast<unsigned char>(_digit));
    const int value = ( (lower >= '0') &&
                        (lower <= '9') )
                          ? (lower - '0')
                          : ( (lower >= 'a') &&
                              (lower <= 'z') )
                              ? (lower - 'a' + 10)
                              : 99;

    return (value < _base) ? value : -1;
}

/**
 * @brief Finds where an integer's digits start, past its sign and its base's
 *        prefix.
 *
 * @param[in]  _text    the integer, as written.
 * @param[out] _base    receives its base.
 * @param[out] _prefix  receives the prefix the model's reader takes for it.
 * @return where they start.
 *
 * Where an integer's digits start, past its sign and its base's prefix, and the
 * base, with the prefix the model's reader takes for it.
 */
std::size_t
base_of(
    const std::string& _text,
    int&               _base,
    std::string&       _prefix
)
{
    std::size_t at = ( (!_text.empty()) &&
                       ( (_text[0] == '-') ||
                         (_text[0] == '+') ) ) ? 1u : 0u;

    _base   = 10;
    _prefix = "";

    // a base's prefix
    if ( (_text.size() > at + 1u) &&
         (_text[at] == '0') )
    {
        const char mark = static_cast<char>(std::tolower(
                              static_cast<unsigned char>(_text[at + 1u])));

        _base   = (mark == 'x') ? 16 : (mark == 'o') ? 8 : (mark == 'b') ? 2
                                                                         : 10;
        _prefix = (_base == 16) ? "0x" : (_base == 8) ? "0o"
                : (_base == 2)  ? "0b" : "";
        at      += (_base != 10) ? 2u : 0u;
    }

    return at;
}

/**
 * @brief An integer's digits, from a place in its text, each of the base.
 *
 * @param[in]  _text    the text.
 * @param[in]  _at      where the digits begin.
 * @param[in]  _base    the base: 2, 8, 10 or 16.
 * @param[out] _digits  the digits, without their `_`s.
 * @param[out] _error   why, at the first character that is not a digit or a `_`
 *                      between two.
 * @return `true` if every character from `_at` is a digit of the base, a `_`
 *         only between two.
 */
bool
digits_of(
    const std::string& _text,
    std::size_t        _at,
    int                _base,
    std::string&       _digits,
    std::string&       _error
)
{
    // each character from `_at`
    for (std::size_t at = _at; at < _text.size(); ++at)
    {
        const char each  = _text[at];
        const bool apart = ( (each == '_')             &&
                             (!_digits.empty())        &&
                             (at + 1u < _text.size())  &&
                             (digit_of(_text[at + 1u],
                                       _base) >= 0) );

        // a digit of the base
        if ( (each != '_') &&
             (digit_of(each,
                       _base) >= 0) )
        {
            _digits += each;

            continue;
        }

        _error = apart ? std::string()
               : (each == '_')
                 ? "'" + _text + "' has a '_' that is not between two digits"
                 : "'" + _text + "' is not a number: '" +
                   std::string(1u,
                               each) + "' is not a " +
                   ( (_base == 16) ? "hexadecimal"
                   : (_base == 8)  ? "octal"
                   : (_base == 2)  ? "binary"
                                   : "decimal" ) + " digit";

        // a `_` not between two digits
        if (!apart)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Lists the rows a name is several rows' own name of, by their macro
 *        names, the first three, as a usage error lists them.
 *
 * @param[in] _named  the rows.
 * @return the text.
 */
std::string
which_rows(
    const std::vector<const DResolvedRow*>& _named
)
{
    std::string which;

    // the first three rows' names
    for (std::size_t i = 0;
         ( (i < _named.size()) &&
           (i < 3u) );
         ++i)
    {
        which += (i == 0u) ? "" : ", ";
        which += shown_name(*_named[i]);
    }

    return which + ((_named.size() > 3u) ? " and more" : "");
}

/**
 * @brief Finds an example's place in the list, by name, checked against it,
 *        since make_example gives the first for a name it does not know.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _name     the example's name.
 * @return the place; -1, said with the nearest and where the examples are
 *         listed, for a name it does not know.
 *
 * An example's place in the list, by name, checked against it, since
 * make_example gives the first for a name it does not know: one it does not
 * know said, with the nearest, and where the examples are listed - by
 * bitwisedom-gen's own option, for its users - and -1.
 */
int
example_place(
    kit::DProgram&     _program,
    const std::string& _name
)
{
    const std::vector<std::string> names   = example_names();
    const std::string              program = _program.kit().name;
    const int                      place   = choice_of(_name,
                                                       names);

    // the example is known
    if (place >= 0)
    {
        return place;
    }

    const std::string near = nearest(_name,
                                     names);

    _program.report(kit::DSeverity::error,
                    "'" + _name + "' is not a built-in example");

    // one is near enough: said
    if (!near.empty())
    {
        _program.report(kit::DSeverity::note,
                        "did you mean 'example:" + near + "'?");
    }

    _program.report(kit::DSeverity::note,
                    (program == BITWISEDOM_PROGRAM)
                        ? "'bitwisedom examples' lists them"
                        : "'" + program + " --list-examples' lists them");

    return -1;
}

/**
 * @brief Reads an example by its name, once example_place knows it.
 *
 * @param[in,out] _program  the program, which says the error.
 * @param[in]     _name     the example's name.
 * @param[out]    _source   the example's sheet, marked an example.
 * @return `true` if the example was known; `false`, the error said, if not.
 */
bool
read_example(
    kit::DProgram&     _program,
    const std::string& _name,
    DSource&           _source
)
{
    // no example of the name
    if (example_place(_program,
                      _name) < 0)
    {
        return false;
    }

    _source.doc     = make_example(_name);
    _source.example = true;

    return true;
}

}  // anonymous namespace

/*
read_source
  An example by name, read as the kit reads a named operand - a file of
its name said; otherwise the file, read whole, then any of the three
shapes, its notes and its error placed in it.
*/
bool
read_source(
    kit::DProgram&     _program,
    const std::string& _operand,
    DSource&           _source
)
{
    _source         = DSource();
    _source.operand = _operand;

    std::string name;

    // no room to look for a file of the example's name, said
    if (!kit::named_operand(_program,
                            _operand,
                            EXAMPLE_PREFIX,
                            EXAMPLE_WHAT,
                            name).ok())
    {
        return false;
    }

    // a built-in example
    if (!name.empty())
    {
        return read_example(_program,
                            name,
                            _source);
    }

    std::string text;
    const int   failed = kit::read_file(_operand,
                                        text);

    // nothing to read
    if (failed != 0)
    {
        (void)_program.file_error("read",
                                  _operand,
                                  failed);

        return false;
    }

    DJsonRead read = read_json_sheet(text);

    report_lines(_program,
                 static_cast<int>(kit::DSeverity::note),
                 _operand,
                 read.notes);

    // not a sheet, a bitfield or an export
    if (!read.ok)
    {
        report_lines(_program,
                     static_cast<int>(kit::DSeverity::error),
                     _operand,
                     std::vector<std::string>(1u,
                                              read.error));

        return false;
    }

    _source.doc   = std::move(read.result);
    _source.shape = read.shape;

    return true;
}

/*
add_destination
  The kit's two options, then `-f`, bound to the destination; a failure is
the program's to say when it runs.
*/
void
add_destination(
    kit::DProgram& _program,
    kit::DCommand   _command,
    DDestination&  _destination
)
{
    (void)_destination.edit.add_options(_program,
                                        _command,
                                        "the sheet");
    _command.add_flag("-f,--force",
                      _destination.force,
                      "write it even if the change gives the sheet errors");

    return;
}

/*
add_sheet
  The operand, as every changing command takes it: the kit's, its help
naming the sheet.
*/
void
add_sheet(
    kit::DProgram& _program,
    kit::DCommand   _command,
    DDestination&  _destination,
    std::string&   _sheet
)
{
    (void)_destination.edit.add_operand(_program,
                                        _command,
                                        "SHEET",
                                        "the sheet",
                                        _sheet);

    return;
}

/*
sheet_text
  The model's writer for the shape; an export with its header, as the
generator writes it on the date given.
*/
std::string
sheet_text(
    const DSheet&      _sheet,
    DJsonShape         _shape,
    const std::string& _date
)
{
    // each shape's writer
    switch (_shape)
    {
        case DJsonShape::bitfield:
            return write_bitfield(_sheet);

        case DJsonShape::everything:
        {
            const DResolution resolved = resolve(_sheet);

            return write_export(_sheet,
                                resolved,
                                generate(_sheet,
                                         resolved,
                                         _date));
        }

        case DJsonShape::sheet:
            break;
    }

    return save_sheet(_sheet);
}

/*
new_errors
  Each row's errors after, less those it had before, where it has more.
*/
int
new_errors(
    const DResolution& _before,
    const DResolution& _after
)
{
    const std::map<int, int> had   = errors_by_row(_before);
    int                      added = 0;

    // each row's errors, beyond what it had
    for (const auto& each : errors_by_row(_after))
    {
        const auto old = had.find(each.first);

        added += std::max(0,
                          each.second -
                          ( (old == had.end()) ? 0 : old->second ));
    }

    return added;
}

/*
store
  Where the kit's edit sends it - back where it came from unless told
otherwise, which an example has no such place for - written whole by the
kit; refused when it gives the sheet errors and was not forced; the change
said once it is done, or, in a dry run, instead.
*/
int
store(
    kit::DProgram&      _program,
    kit::DCommand        _command,
    const DSource&      _source,
    const DDestination& _destination,
    const std::string&  _change,
    const DResolution&  _before
)
{
    // a built-in example, with nowhere to go back to
    if ( (_destination.edit.target(_program) == kit::DEditPlace::back) &&
         (_source.example) )
    {
        return _program.usage_error(_command,
                                    _source.operand + " is built in: give "
                                    "-o FILE to write it, changed");
    }

    const DResolution after = resolve(_source.doc);
    const int         worse = new_errors(_before,
                                         after);

    // what the change brought
    report_new_issues(_program,
                      _source.operand,
                      _before,
                      after);

    // errors it did not have: refused, unless forced
    if ( (worse > 0) &&
         (!_destination.force) )
    {
        _program.report(kit::DSeverity::error,
                        "nothing was written: it would give the sheet " +
                        plural(worse,
                               "new error") +
                        "; --force writes it anyway");

        return D_CLI_EXIT_TROUBLE;
    }

    // nothing written
    if (_destination.edit.dry_run())
    {
        _program.report(kit::DSeverity::note,
                        _change + " (a dry run: nothing was written)");

        return D_CLI_EXIT_OK;
    }

    const int written = _destination.edit.write(_program,
                                                sheet_text(_source.doc,
                                                           _source.shape,
                                                           today()));

    // not written, and said
    if (written != D_CLI_EXIT_OK)
    {
        return written;
    }

    _program.note(1,
                  _change);

    return D_CLI_EXIT_OK;
}

/*
row_named
  A macro name first, as the model's lookup takes one; then a row's own
name, which must be one row's - a command line refuses to guess, where a
row's expression would take the nearest sibling's.
*/
int
row_named(
    kit::DProgram&     _program,
    kit::DCommand       _command,
    const DResolution& _resolution,
    const std::string& _name,
    const std::string& _option
)
{
    const auto exact = _resolution.by_full.find(_name);

    // a macro name
    if (exact != _resolution.by_full.end())
    {
        return exact->second;
    }

    std::vector<const DResolvedRow*> named;
    std::vector<std::string>         known;

    // each row of the name
    for (const DResolvedRow& each : _resolution.rows)
    {
        // named so
        if (each.local == _name)
        {
            named.push_back(&each);
        }

        known.push_back(each.local);

        // a symbol: its name is one that is known
        if (each.kind == DRowKind::symbol)
        {
            known.push_back(each.full);
        }
    }

    // one row's own name
    if (named.size() == 1u)
    {
        return named.front()->id;
    }

    const std::string place = (!_option.empty()) ? (_option + ": ") : "";

    // more than one row of the name
    if (named.size() > 1u)
    {
        (void)_program.usage_error(_command,
                                   place + "'" + _name + "' names " +
                                   std::to_string(named.size()) +
                                   " rows - " + which_rows(named) +
                                   " - name one by its macro name");

        return 0;
    }

    const std::string near = nearest(_name,
                                     known);

    (void)_program.usage_error(_command,
                               place + "no row is named '" + _name + "'" +
                               (near.empty()
                                    ? std::string()
                                    : "; did you mean '" + near + "'?"));

    return 0;
}

/*
shown_name
  A symbol by the name the header defines, a group by its own.
*/
std::string
shown_name(
    const DResolvedRow& _row
)
{
    return (_row.kind == DRowKind::symbol) ? _row.full
                                           : _row.local;
}

/*
read_value
  The grammar's integer checked here - its sign, its base's prefix, its
digits, its separators - then given to the model's reader in a form it
reads the same way: hexadecimal, octal and binary with their prefixes, and
decimal with its leading zeros gone, which C would read as octal.
*/
bool
read_value(
    const std::string& _text,
    DWide&             _value,
    bool&              _negative,
    std::string&       _error
)
{
    int               base = 10;
    std::string       prefix;
    std::string       digits;
    const std::size_t at   = base_of(_text,
                                     base,
                                     prefix);

    _negative = ( (!_text.empty()) &&
                  (_text[0] == '-') );

    // the base read first: an argument's order is the compiler's to choose
    if (!digits_of(_text,
                   at,
                   base,
                   digits,
                   _error))
    {
        return false;
    }

    // no digits at all
    if (digits.empty())
    {
        _error = "'" + _text + "' is not a number";

        return false;
    }

    // decimal: its leading zeros gone, so the reader does not see octal
    if (base == 10)
    {
        const std::size_t first = digits.find_first_not_of('0');

        digits = (first == std::string::npos) ? std::string("0")
                                              : digits.substr(first);
    }

    const DParsedWide read = parse_wide((_negative ? "-" : "") + prefix +
                                        digits);

    // not an integer
    if (!read.ok)
    {
        _error = "'" + _text + "': " + read.error;

        return false;
    }

    _value = read.value;

    return true;
}

/*
read_number
  read_value, then held to what 64 bits hold as a signed number.
*/
bool
read_number(
    const std::string& _text,
    DI64&              _value
)
{
    DWide       value;
    bool        negative = false;
    std::string error;

    // not a number at all
    if (!read_value(_text,
                    value,
                    negative,
                    error))
    {
        return false;
    }

    // past 63 bits, unless negative, whose bits are its 64-bit pattern
    if ( (!value.fits(64)) ||
         ( (!negative) &&
           (value.test(63)) ) )
    {
        return false;
    }

    _value = static_cast<DI64>(value.low());

    return true;
}

/*
choice_of
  A walk along the words, for the first that is the word given whole.
*/
int
choice_of(
    const std::string&              _word,
    const std::vector<std::string>& _words
)
{
    // each word
    for (std::size_t i = 0; i < _words.size(); ++i)
    {
        // the word given
        if (_words[i] == _word)
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

/*
word_list
  One pass, the joiner chosen by place: none before the first word, " or "
before the last, ", " before the rest.
*/
std::string
word_list(
    const std::vector<std::string>& _words
)
{
    std::string out;

    // each word, joined
    for (std::size_t i = 0; i < _words.size(); ++i)
    {
        out += (i == 0u)                    ? ""
             : (i + 1u == _words.size())   ? " or "
                                           : ", ";
        out += _words[i];
    }

    return out;
}

/*
nearest
  One pass over the words: the least distance kept, the first winning a tie; and
the words the mistyped one begins counted, since only a single such word is an
answer.
*/
std::string
nearest(
    const std::string&              _word,
    const std::vector<std::string>& _words
)
{
    const std::size_t most   = std::max<std::size_t>(1u,
                                                     _word.size() / 3u);
    std::size_t       best   = most + 1u;
    std::string       found;
    std::string       begun;
    std::size_t       begins = 0u;

    // each word, by its distance
    for (const std::string& each : _words)
    {
        const std::size_t edits = distance(_word,
                                           each);

        // nearer than the best so far
        if (edits < best)
        {
            best  = edits;
            found = each;
        }

        // a word the mistyped one begins, as an abbreviation would
        if ( (!_word.empty()) &&
             (each.compare(0,
                           _word.size(),
                           _word) == 0) )
        {
            begun  = each;
            begins += 1u;
        }
    }

    return (best <= most)  ? found
         : (begins == 1u)  ? begun
                           : std::string();
}

/*
bad_word
  The words the option takes, and the nearest, in one usage error.
*/
int
bad_word(
    kit::DProgram&                  _program,
    kit::DCommand                    _command,
    const std::string&              _option,
    const std::string&              _word,
    const std::vector<std::string>& _words
)
{
    const std::string near = nearest(_word,
                                     _words);

    return _program.usage_error(_command,
                                _option + ": '" + _word + "' is not " +
                                word_list(_words) +
                                (near.empty()
                                     ? std::string()
                                     : "; did you mean '" + near + "'?"));
}

/*
level_words
  Each standard's name in lower case, `+` as `p`: C++17 is cpp17.
*/
std::vector<std::string>
level_words()
{
    std::vector<std::string> out;

    // each language level
    for (int i = 0; i < STANDARD_COUNT; ++i)
    {
        std::string word;

        // its name, `+` spelled `p`
        for (const char* at = standard_name(static_cast<DStandard>(i));
             *at != '\0';
             ++at)
        {
            word += (*at == '+')
                    ? 'p'
                    : static_cast<char>(std::tolower(
                          static_cast<unsigned char>(*at)));
        }

        out.push_back(word);
    }

    return out;
}

/*
given
  The parser's count of the option, by whichever name finds it.
*/
bool
given(
    kit::DCommand       _command,
    const std::string& _option
)
{
    return (_command.count(_option) > 0u);
}

/*
table
  Each column as wide as its widest cell; the last cell of a line is left as
it is, and a line's trailing blanks go.
*/
std::string
table(
    const std::vector<std::vector<std::string>>& _rows
)
{
    std::vector<std::size_t> widths;

    // each row, for the columns' widths
    for (const std::vector<std::string>& each : _rows)
    {
        widths.resize(std::max(widths.size(),
                               each.size()),
                      0u);

        // each column's widest cell
        for (std::size_t i = 0; i < each.size(); ++i)
        {
            widths[i] = std::max(widths[i],
                                 each[i].size());
        }
    }

    std::string out;

    // each row, as a line
    for (const std::vector<std::string>& each : _rows)
    {
        std::string line;

        // each cell
        for (std::size_t i = 0; i < each.size(); ++i)
        {
            line += each[i];

            // a cell before another: padded to its column's width
            if (i + 1u < each.size())
            {
                line += std::string(widths[i] - each[i].size() + 2u,
                                    ' ');
            }
        }

        // no blanks at the end of a line
        line.erase(line.find_last_not_of(' ') + 1u);
        out += line + "\n";
    }

    return out;
}

/*
plural
  The noun with an s for every count but one.
*/
std::string
plural(
    long        _count,
    const char* _noun
)
{
    return std::to_string(_count) + " " + _noun +
           ((_count == 1) ? "" : "s");
}

/*
emit
  The program's output sink, which is standard output unless a test gave
the program another.
*/
void
emit(
    kit::DProgram&     _program,
    const std::string& _text
)
{
    write_to(_program.kit().out,
             _text);

    return;
}

/*
say
  The program's error sink, as emit writes its output's.
*/
void
say(
    kit::DProgram&     _program,
    const std::string& _text
)
{
    write_to(_program.kit().err,
             _text);

    return;
}

/*
add_format
  One option, --format, of type FORMAT, text when not given.
*/
void
add_format(
    kit::DCommand _command,
    std::string& _format
)
{
    _command.add_option("--format",
                        _format,
                        "the answer as text or as json")
            .type_name("FORMAT")
            .default_str("text");

    return;
}

/*
json_wanted
  The word looked up among formats, text and json; a word that is neither is
said as bad_word says one.
*/
bool
json_wanted(
    kit::DProgram&     _program,
    kit::DCommand       _command,
    const std::string& _format,
    bool&              _ok
)
{
    const int index = choice_of(_format,
                                formats);

    _ok = (index >= 0);

    // a word it does not take
    if (!_ok)
    {
        (void)bad_word(_program,
                       _command,
                       "--format",
                       _format,
                       formats);
    }

    return (index == 1);
}

/*
report_issues
  Each issue at the sheet, named for its row - a symbol by its macro name,
a group by its own - with the kit's severity for the model's.
*/
int
report_issues(
    kit::DProgram&     _program,
    const std::string& _operand,
    const DResolution& _resolution
)
{
    int errors = 0;

    // each issue, said at the sheet, named for its row
    for (const DIssue& each : _resolution.issues)
    {
        const DResolvedRow* where = _resolution.find(each.row);
        const std::string named = (where == nullptr)
                                  ? std::string()
                                  : ( (where->kind == DRowKind::symbol)
                                      ? where->full
                                      : where->local ) + ": ";
        const kit::DSeverity::value level =
            (each.level == DSeverity::error)   ? kit::DSeverity::error
          : (each.level == DSeverity::warning) ? kit::DSeverity::warning
                                              : kit::DSeverity::note;

        _program.report_at(level,
                           _operand,
                           0L,
                           0L,
                           named + each.message);
        errors += (each.level == DSeverity::error) ? 1 : 0;
    }

    return errors;
}

/*
report_new_issues
  An issue is the same before and after when its row, its severity and its
words are; ids survive every edit but a row's removal, so a moved or
renamed row's old issues are not new.
*/
void
report_new_issues(
    kit::DProgram&     _program,
    const std::string& _operand,
    const DResolution& _before,
    const DResolution& _after
)
{
    DResolution fresh = _after;

    fresh.issues.clear();

    // each issue after the change
    for (const DIssue& each : _after.issues)
    {
        bool seen = false;

        // had before it?
        for (const DIssue& old : _before.issues)
        {
            seen = ( (seen) ||
                     ( (old.row == each.row)      &&
                       (old.level == each.level)  &&
                       (old.message == each.message) ) );
        }

        // a new one
        if (!seen)
        {
            fresh.issues.push_back(each);
        }
    }

    (void)report_issues(_program,
                        _operand,
                        fresh);

    return;
}

/*
report_lines
  Each line at its place in the file, where it gives one.
*/
void
report_lines(
    kit::DProgram&                  _program,
    int                             _severity,
    const std::string&              _file,
    const std::vector<std::string>& _lines
)
{
    // each line, placed where it says it is
    for (const std::string& each : _lines)
    {
        long              row    = 0;
        long              column = 0;
        const std::string rest   = place_of(each,
                                            row,
                                            column);

        _program.report_at(static_cast<kit::DSeverity::value>(_severity),
                           _file,
                           row,
                           column,
                           rest);
    }

    return;
}

/*
today
  The local date, through dtime's d_localtime, which the C runtime's
localtime is not safe to stand in for; a build that must write the same
bytes every day gives the date itself.
*/
std::string
today()
{
    const std::time_t now   = std::time(nullptr);
    std::tm           held  = std::tm();
    const std::tm*    local = d_localtime(&now,
                                          &held);
    // filled before it is read
    char text[48];

    // no local time to be had
    if (local == nullptr)
    {
        return "2026.01.01";
    }

    (void)std::snprintf(text,
                        sizeof(text),
                        "%04d.%02d.%02d",
                        local->tm_year + 1900,
                        local->tm_mon + 1,
                        local->tm_mday);

    return text;
}

}  // namespace cmd

/*
window_sheet_of
  read_source's rules for what an operand is, kept here beside them: an
example by its place, checked as read_source checks one; a file read once,
to know that the window can read it, and said as read_source says one it
cannot; and `-` refused, since a window has no standard input to read.
*/
bool
window_sheet_of(
    cmd::kit::DProgram& _program,
    const std::string&  _operand,
    DWindowSheet&       _sheet
)
{
    std::string name;
    std::string text;

    _sheet = DWindowSheet();

    // standard input, which the window cannot read
    if (cmd::kit::is_standard(_operand))
    {
        (void)_program.usage_error("the window opens sheet files and "
                                   "examples, not standard input");

        return false;
    }

    // no room to look for a file of the example's name, said
    if (!cmd::kit::named_operand(_program,
                                 _operand,
                                 cmd::EXAMPLE_PREFIX,
                                 cmd::EXAMPLE_WHAT,
                                 name).ok())
    {
        return false;
    }

    // a built-in example, by its place
    if (!name.empty())
    {
        _sheet.example = cmd::example_place(_program,
                                            name);

        return (_sheet.example >= 0);
    }

    const int failed = cmd::kit::read_file(_operand,
                                           text);

    // a file the window could not read either
    if (failed != 0)
    {
        (void)_program.file_error("read",
                                  _operand,
                                  failed);

        return false;
    }

    _sheet.path = _operand;

    return true;
}

/*
window_sheet_opens
  Every operand handed over - an example the window knows by its place,
anything else as a file to open - and what the window will not open said:
read as File > Open reads it, a sheet's JSON by read_json_sheet, anything
else imported as code.
*/
bool
window_sheet_opens(
    cmd::kit::DProgram& _program,
    const std::string&  _operand,
    DWindowSheet&       _sheet
)
{
    std::string name;
    std::string text;

    _sheet      = DWindowSheet();
    _sheet.path = _operand;

    // standard input, which the window cannot read
    if (cmd::kit::is_standard(_operand))
    {
        _program.report(cmd::kit::DSeverity::error,
                        "'-' is standard input; the window opens sheet "
                        "files and examples");

        return false;
    }

    // no room to look for a file of the example's name, said
    if (!cmd::kit::named_operand(_program,
                                 _operand,
                                 cmd::EXAMPLE_PREFIX,
                                 cmd::EXAMPLE_WHAT,
                                 name).ok())
    {
        return false;
    }

    // a built-in example, by its place, where there is one
    if (!name.empty())
    {
        const int place = cmd::example_place(_program,
                                             name);

        _sheet.example = place;
        _sheet.path    = (place >= 0) ? std::string() : _operand;

        return (place >= 0);
    }

    const int failed = cmd::kit::read_file(_operand,
                                           text);

    // the file could not be read
    if (failed != 0)
    {
        (void)_program.file_error("read",
                                  _operand,
                                  failed);

        return false;
    }

    // JSON, as a sheet, a bitfield or an export; else code to import
    if (looks_like_sheet(text))
    {
        const DJsonRead read = read_json_sheet(text);

        cmd::report_lines(_program,
                          static_cast<int>(cmd::kit::DSeverity::error),
                          _operand,
                          read.ok ? std::vector<std::string>()
                                  : std::vector<std::string>(1u,
                                                             read.error));

        return read.ok;
    }

    const DImported in = import_code(text,
                                     DImportOptions());

    cmd::report_lines(_program,
                      static_cast<int>(cmd::kit::DSeverity::error),
                      _operand,
                      in.ok ? std::vector<std::string>()
                            : std::vector<std::string>(
                                  1u,
                                  "no #define to import"));

    return in.ok;
}

//------------------------------------------------------------------------------
// the djin
//------------------------------------------------------------------------------

namespace
{

// DJIN_NAME
//   constant: the djin's name, the first part of each of its settings'.
const char* const DJIN_NAME = "bitwisedom";

// djin_keys / djin_sheets
//   constants: the two rows' values by name, the knobs' own numbers
// (cfg_bitwisedom.h), so that a setting and its knob read alike.
const struct dj_option_env_name djin_keys[] =
{
    { "names", D_CFG_BITWISEDOM_KEYS_NAMES },
    { "paths", D_CFG_BITWISEDOM_KEYS_PATHS },
    { "both",  D_CFG_BITWISEDOM_KEYS_BOTH  }
};

const struct dj_option_env_name djin_sheets[] =
{
    { "refuse", D_CFG_BITWISEDOM_GUI_SHEETS_REFUSE },
    { "report", D_CFG_BITWISEDOM_GUI_SHEETS_REPORT }
};

// djin_rows
//   constant: the djin's rows, each a choice whose default is its knob.
const struct dj_option_env_var djin_rows[] =
{
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,
                     "keys",
                     djin_keys,
                     sizeof(djin_keys) / sizeof(djin_keys[0]),
                     nullptr,
                     0u,
                     nullptr,
                     D_INTERNAL_BITWISEDOM_KEYS,
                     INT64_MIN,
                     INT64_MAX,
                     0.0,
                     nullptr,
                     "D_CFG_BITWISEDOM_KEYS",
                     "what set and get take as a KEY: names, as the "
                     "window's Options show; paths, as a sheet file "
                     "holds; or both"),
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,
                     "sheets",
                     djin_sheets,
                     sizeof(djin_sheets) / sizeof(djin_sheets[0]),
                     nullptr,
                     0u,
                     nullptr,
                     D_INTERNAL_BITWISEDOM_GUI_SHEETS,
                     INT64_MIN,
                     INT64_MAX,
                     0.0,
                     nullptr,
                     "D_CFG_BITWISEDOM_GUI_SHEETS",
                     "what the window does with a SHEET it cannot open: "
                     "report it and open the rest, or refuse it")
};

// DDjinStorage
//   type: the storage the djin's frame points into, as D_OPTION_ENV_DECLARE
// makes it.
D_OPTION_ENV_DECLARE(DDjinStorage,
                     8u,
                     2u,
                     64u);

// DDjinFrame
//   struct: the djin's frame, its storage, and whether it is made.
struct DDjinFrame
{
    struct dj_option_env frame;
    DDjinStorage         storage;
    bool                 made = false;
};

/**
 * @brief The one frame of the djin, made on its first use.
 *
 * @return the frame.
 */
DDjinFrame&
djin()
{
    static DDjinFrame frame;

    return frame;
}

/**
 * @brief Reads a row of the djin's, as the registry holds it.
 *
 * @param[in] _row   the row's name.
 * @param[in] _knob  the build's knob.
 * @return its value; `_knob` where the djin is not registered, or the row not
 *         there.
 *
 * A row of the djin's, as the registry holds it; `_knob` where the djin is not
 * registered, or the row not there.
 */
int
setting_of(
    const char* _row,
    int         _knob
)
{
    const struct dj_option_env* const frame =
        d_option_env_registry_find(d_option_env_registry(),
                                   DJIN_NAME,
                                   std::strlen(DJIN_NAME));
    const struct dj_option_result     found = (frame != nullptr)
        ? d_option_env_find(frame,
                            _row,
                            std::strlen(_row))
        : d_option_fail(static_cast<int32_t>(D_OPTION_STATUS_KEY_ABSENT));

    return found.is_ok
           ? static_cast<int>(d_option_env_int(
                                  frame,
                                  D_OPTION_ENV_GLOBAL,
                                  static_cast<uint32_t>(found.payload.value)))
           : _knob;
}

}  // anonymous namespace

/*
register_djin
  One a module or an earlier call registered is kept. Otherwise the frame is
made once, its rows declared from djin_rows, and added to the registry.
*/
bool
register_djin()
{
    struct dj_option_env_registry* const registry = d_option_env_registry();
    DDjinFrame&                          made     = djin();

    // one a module or an earlier call registered, kept
    if (d_option_env_registry_find(registry,
                                   DJIN_NAME,
                                   std::strlen(DJIN_NAME)) != nullptr)
    {
        return true;
    }

    // the frame not yet made
    if (!made.made)
    {
        made.made =
            ( (D_OPTION_ENV_VIEW(&made.frame,
                                 made.storage).is_ok)   &&
              (d_option_env_set_name(&made.frame,
                                     DJIN_NAME).is_ok)  &&
              (d_option_env_declare_all(
                   &made.frame,
                   djin_rows,
                   static_cast<uint32_t>(sizeof(djin_rows) /
                                         sizeof(djin_rows[0]))).is_ok) );
    }

    return ( (made.made) &&
             (d_option_env_registry_add(registry,
                                        &made.frame).is_ok) );
}

/*
keys_setting
  setting_of, over the `keys` row and the knob.
*/
int
keys_setting()
{
    return setting_of("keys",
                      D_INTERNAL_BITWISEDOM_KEYS);
}

/*
sheets_setting
  setting_of, over the `sheets` row and the knob.
*/
int
sheets_setting()
{
    return setting_of("sheets",
                      D_INTERNAL_BITWISEDOM_GUI_SHEETS);
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
