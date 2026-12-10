/*******************************************************************************
* djinterp [cpp][tools]                                             cli_read.cpp
*
* The commands that read a sheet: gen, check, show, decode, eval, convert and
* examples.
*   Each is a request - the operands and options the parse filled in - and
* a function that does the work, the request owned by the work, so that it
* lives as long as the program does. A command whose answer has structure
* gives it as text a person reads, or with `--format=json` as JSON a script
* reads (GRAMMAR.html, R19); the JSON's keys only ever grow.
*   A command that answers a question says no with exit status 1: gen and
* check for a sheet with errors, decode for a value that sets bits no symbol
* names, eval for an expression that does not evaluate.
*   An option counts as given when it is on the command line at all: `--date=`
* is a date that is not one, never today's.
*
*
* path:      /src/djinterp/tools/bitwisedom/cli/cli_read.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.10.22
*******************************************************************************/
#include "./cli_internal.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::max
#include <cctype>     // std::isdigit
#include <cstddef>    // std::size_t
#include <memory>     // std::make_shared
#include <string>     // std::string
#include <utility>    // std::move
#include <vector>     // std::vector
// bitwisedom
#include <djinterp/tools/bitwisedom/bits.hpp>      // format_hex, runs_text
#include <djinterp/tools/bitwisedom/codegen.hpp>   // generate
#include <djinterp/tools/bitwisedom/examples.hpp>  // example_list
#include <djinterp/tools/bitwisedom/exchange.hpp>  // write_bitfield
#include <djinterp/tools/bitwisedom/expr.hpp>      // parse_expression
#include <djinterp/tools/bitwisedom/json.hpp>      // DJsonValue, write_json
#include <djinterp/tools/bitwisedom/resolve.hpp>   // resolve, wide_constant
#include <djinterp/tools/bitwisedom/selftest.hpp>  // self_test


namespace bitwisedom
{
namespace cmd
{

namespace
{

// LANGUAGES / FORMS / STYLES / WORDS / SHAPES
//   constants: the words of gen's and convert's choices, each in its
// enumeration's order.
const std::vector<std::string> LANGUAGES = { "c", "cpp" };
const std::vector<std::string> FORMS     = { "macros", "constants" };
const std::vector<std::string> STYLES    = { "djinterp", "plain" };
const std::vector<std::string> WORDS     = { "8", "16", "32", "64" };
const std::vector<std::string> SHAPES    = { "sheet", "bitfield", "export" };

// INDENT
//   constant: what a row of decode's or eval's table starts with, under the
// line it belongs to.
const char* const INDENT = "    ";

/**
 * @brief Writes bits as the command line writes a value: 0x and upper-case
 *        digits, as many as the sheet's width needs.
 *
 * @param[in] _bits   the bits.
 * @param[in] _width  the sheet's width.
 * @return the text.
 *
 * bits as the command line writes a value: 0x and upper-case digits, as many as
 * the sheet's width needs.
 */
std::string
hex_of(
    const DWide& _bits,
    int          _width
)
{
    return "0x" + format_hex(_bits,
                             (std::max(_width,
                                       1) + 3) / 4,
                             true);
}

/**
 * @brief Writes bits as 0b and binary digits, highest first, `_` every four
 *        from the lowest: a form the command line reads back.
 *
 * @param[in] _bits  the bits.
 * @return the text.
 *
 * bits as 0b and binary digits, highest first, `_` every four from the lowest -
 * a form the command line reads back.
 */
std::string
binary_of(
    const DWide& _bits
)
{
    const int   highest = std::max(_bits.highest(),
                                   0);
    std::string out     = "0b";

    // each bit, from the highest, in fours
    for (int i = highest; i >= 0; --i)
    {
        out += _bits.test(i) ? '1' : '0';
        out += ( (i > 0) &&
                 ((i % 4) == 0) ) ? "_" : "";
    }

    return out;
}

/**
 * @brief A row's kind as the command line names it.
 *
 * @param[in] _row  the row.
 * @return the word: group, bit, range, value, expression, literal or macro,
 *         and symbol for any other; a string literal, never `nullptr`.
 */
const char*
kind_word(
    const DResolvedRow& _row
)
{
    // a group
    if (_row.kind == DRowKind::group)
    {
        return "group";
    }

    // a symbol, by its definition
    switch (_row.def)
    {
        case DDefKind::bit:         return "bit";
        case DDefKind::range:       return "range";
        case DDefKind::field_value: return "value";
        case DDefKind::literal:     return "literal";
        case DDefKind::expression:  return "expression";
        case DDefKind::macro:       return "macro";
    }

    return "symbol";
}

/**
 * @brief Whether a date is a banner's.
 *
 * @param[in] _date  the date.
 * @return `true` if it is YYYY.MM.DD.
 */
bool
date_valid(
    const std::string& _date
)
{
    bool valid = (_date.size() == 10u);

    // four digits, a point, two, a point, two
    for (std::size_t i = 0;
         ( (valid) &&
           (i < _date.size()) );
         ++i)
    {
        const bool point = ( (i == 4u) ||
                             (i == 7u) );

        valid = point ? (_date[i] == '.')
                      : (std::isdigit(static_cast<unsigned char>(_date[i])) !=
                         0);
    }

    return valid;
}

/**
 * @brief Says the banner's date: --date's, checked, or today's.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _date     --date's; empty for none.
 * @param[out]    _out      receives the date.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. A date that is not one is
 *         a usage error.
 *
 * the banner's date: --date's, checked, or today's; a usage error, said, for
 * one that is not a date.
 */
int
date_given(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _date,
    std::string&       _out
)
{
    // no --date: today
    if (!given(_command,
               "--date"))
    {
        _out = today();

        return D_CLI_EXIT_OK;
    }

    _out = _date;

    return date_valid(_date)
           ? D_CLI_EXIT_OK
           : _program.usage_error(_command,
                                  "--date: '" + _date + "' is not a date "
                                  "written YYYY.MM.DD");
}

/**
 * @brief Takes a path's last part, as a header names itself.
 *
 * @param[in] _path  the path.
 * @return the part.
 *
 * a path's last part, as a header names itself.
 */
std::string
file_name_of(
    const std::string& _path
)
{
    const std::size_t slash = _path.find_last_of("/\\");

    return (slash == std::string::npos) ? _path : _path.substr(slash + 1u);
}

/**
 * @brief Writes a file whole, or says the error of not writing it.
 *
 * @param[in,out] _program  the program, which says the error.
 * @param[in]     _path     the file's path.
 * @param[in]     _text     what is written.
 * @param[out]    _status   trouble, when the file was not written.
 * @return `true` if the file was written.
 */
bool
write_or_say(
    kit::DProgram&     _program,
    const std::string& _path,
    const std::string& _text,
    int&               _status
)
{
    const int failed = kit::write_file(_path,
                                       _text);

    _status = (failed == 0) ? _status
                            : _program.file_error("write",
                                                  _path,
                                                  failed);

    return (failed == 0);
}

/**
 * @brief Whether --format asked for JSON.
 *
 * @param[in,out] _program  the program, which says a usage error.
 * @param[in]     _command  the command.
 * @param[in]     _format   the word given.
 * @param[out]    _json     whether it asked for JSON.
 * @return `true` if the word is one it takes; `false`, the usage error said, if
 *         not.
 */
bool
json_or_text(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _format,
    bool&              _json
)
{
    bool ok = true;

    _json = json_wanted(_program,
                        _command,
                        _format,
                        ok);

    return ok;
}

//------------------------------------------------------------------------------
// gen's settings
//------------------------------------------------------------------------------

/**
 * @brief Finds the place of an option's word among its words.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _option   the option's name.
 * @param[in]     _word     the word given.
 * @param[in]     _words    the words it takes.
 * @param[out]    _status   receives the usage error's status.
 * @return the place; -1 when the option was not given, and for a word it does
 *         not take, `_status` then the usage error said.
 *
 * The place of an option's word among its words; -1 when the option was not
 * given; and for a word it does not take, -1 with `_status` the usage error
 * said. Nothing is looked at once `_status` says a mistake was found.
 */
int
word_given(
    kit::DProgram&                  _program,
    kit::command                    _command,
    const char*                     _option,
    const std::string&              _word,
    const std::vector<std::string>& _words,
    int&                            _status
)
{
    // an earlier error, or the option not given
    if ( (_status != D_CLI_EXIT_OK) ||
         (!given(_command,
                 _option)) )
    {
        return -1;
    }

    const int index = choice_of(_word,
                                _words);

    _status = (index >= 0)
              ? _status
              : bad_word(_program,
                         _command,
                         _option,
                         _word,
                         _words);

    return index;
}

/**
 * @brief Applies the command line's generator settings over the sheet's, each
 *        word checked before any is applied.
 *
 * @note A C++ level then means a C++ header, as it always has.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @param[in,out] _gen      the settings.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The command line's generator settings over the sheet's, each word checked
 * before any is applied; then a C++ level means a C++ header, as it always has.
 */
int
apply_settings(
    kit::DProgram&     _program,
    kit::command       _command,
    const DGenRequest& _request,
    DGenSettings&      _gen
)
{
    const std::vector<std::string> levels = level_words();
    int                            status = D_CLI_EXIT_OK;
    const int                      lang   = word_given(_program,
                                                       _command,
                                                       "--lang",
                                                       _request.lang,
                                                       LANGUAGES,
                                                       status);
    const int                      form   = word_given(_program,
                                                       _command,
                                                       "--form",
                                                       _request.form,
                                                       FORMS,
                                                       status);
    const int                      style  = word_given(_program,
                                                       _command,
                                                       "--style",
                                                       _request.style,
                                                       STYLES,
                                                       status);
    const int                      level  = word_given(_program,
                                                       _command,
                                                       "--level",
                                                       _request.level,
                                                       levels,
                                                       status);
    const int                      word   = word_given(_program,
                                                       _command,
                                                       "--word",
                                                       _request.word,
                                                       WORDS,
                                                       status);

    // a setting refused
    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    _gen.lang  = (lang < 0)  ? _gen.lang
               : (lang == 1) ? DLanguage::cpp
                             : DLanguage::c;
    _gen.form  = (form < 0) ? _gen.form : static_cast<DGenForm>(form);
    _gen.style = (style < 0) ? _gen.style : static_cast<DGenStyle>(style);
    _gen.level = (level < 0) ? _gen.level : static_cast<DStandard>(level);
    _gen.word  = (word < 0) ? _gen.word : (8 << word);

    // a C++ level means a C++ header
    _gen.lang = is_cpp(_gen.level) ? DLanguage::cpp : _gen.lang;

    return D_CLI_EXIT_OK;
}

//------------------------------------------------------------------------------
// check
//------------------------------------------------------------------------------

// DCheckRequest
//   struct: what `check` was asked.
struct DCheckRequest
{
    std::vector<std::string> sheets;
    std::string              format = "text";
};

// DCounts
//   struct: a resolution's issues, counted by severity.
struct DCounts
{
    int errors   = 0;
    int warnings = 0;
    int notes    = 0;
};

/**
 * @brief Counts a resolution's issues.
 *
 * @param[in] _resolution  the sheet's resolution.
 * @return the counts.
 *
 * a resolution's issues, counted.
 */
DCounts
count_issues(
    const DResolution& _resolution
)
{
    DCounts made;

    // each issue, counted by its level
    for (const DIssue& each : _resolution.issues)
    {
        made.errors   += (each.level == DSeverity::error) ? 1 : 0;
        made.warnings += (each.level == DSeverity::warning) ? 1 : 0;
        made.notes    += (each.level == DSeverity::note) ? 1 : 0;
    }

    return made;
}

/**
 * @brief Writes an issue as JSON.
 *
 * @param[in] _resolution  the sheet's resolution.
 * @param[in] _issue       the issue.
 * @return the object.
 *
 * an issue as JSON.
 */
DJsonValue
issue_object(
    const DResolution& _resolution,
    const DIssue&      _issue
)
{
    const DResolvedRow* where = _resolution.find(_issue.row);
    DJsonValue          made  = DJsonValue::object();

    made.set("severity",
             DJsonValue::string((_issue.level == DSeverity::error)
                                ? "error"
                                : (_issue.level == DSeverity::warning)
                                  ? "warning"
                                  : "note"));
    made.set("row",
             DJsonValue::string((where != nullptr) ? shown_name(*where)
                                                   : std::string()));
    made.set("message",
             DJsonValue::string(_issue.message));

    return made;
}

/**
 * @brief Writes a sheet's issues as check's JSON gives them.
 *
 * @param[in] _operand     the sheet's name, as given.
 * @param[in] _resolution  the sheet's resolution.
 * @param[in] _found       its issues, counted.
 * @return the object.
 *
 * a sheet's issues as check's JSON gives them.
 */
DJsonValue
sheet_object(
    const std::string& _operand,
    const DResolution& _resolution,
    const DCounts&     _found
)
{
    DJsonValue made   = DJsonValue::object();
    DJsonValue issues = DJsonValue::array();

    // each issue, as JSON
    for (const DIssue& one : _resolution.issues)
    {
        issues.push(issue_object(_resolution,
                                 one));
    }

    made.set("sheet",
             DJsonValue::string(_operand));
    made.set("errors",
             DJsonValue::number(_found.errors));
    made.set("warnings",
             DJsonValue::number(_found.warnings));
    made.set("notes",
             DJsonValue::number(_found.notes));
    made.set("issues",
             std::move(issues));

    return made;
}

/**
 * @brief Checks one sheet: its issues as diagnostics and its line on the
 *        output, or its object added to the JSON.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _operand  the sheet's name, as given.
 * @param[in]     _json     whether JSON is written.
 * @param[in,out] _all      the JSON, added to.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_NO for a sheet with errors;
 *         D_CLI_EXIT_TROUBLE for one that cannot be read.
 *
 * One sheet: its issues as diagnostics and its line on the output, or its
 * object added to the JSON; trouble for one that cannot be read, no for one
 * with errors.
 */
int
check_one(
    kit::DProgram&     _program,
    const std::string& _operand,
    bool               _json,
    DJsonValue&        _all
)
{
    DSource read;

    // the sheet could not be read
    if (!read_source(_program,
                     _operand,
                     read))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution resolved = resolve(read.doc);
    const DCounts     found    = count_issues(resolved);

    // JSON: the sheet's object, with the others
    if (_json)
    {
        _all.push(sheet_object(_operand,
                               resolved,
                               found));
    }
    else
    {
        (void)report_issues(_program,
                            _operand,
                            resolved);
        emit(_program,
             _operand + ": " +
             ( resolved.issues.empty()
               ? std::string("no issues")
               : plural(found.errors,
                        "error") + ", " +
                 plural(found.warnings,
                        "warning") + ", " +
                 plural(found.notes,
                        "note") ) + "\n");
    }

    return (found.errors > 0) ? D_CLI_EXIT_NO : D_CLI_EXIT_OK;
}

/**
 * @brief Runs `check`: every sheet, one that cannot be read said and passed
 *        over.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return the worst of the answers: trouble first, then no.
 *
 * Every sheet, one that cannot be read said and passed over: trouble, the worst
 * of the answers, comes first, then no.
 */
int
run_check(
    kit::DProgram&       _program,
    kit::command         _command,
    const DCheckRequest& _request
)
{
    bool       json   = false;
    int        status = D_CLI_EXIT_OK;
    DJsonValue all    = DJsonValue::array();

    // a --format word it does not take
    if (!json_or_text(_program,
                      _command,
                      _request.format,
                      json))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    // each sheet, the worst status kept
    for (const std::string& each : _request.sheets)
    {
        status = std::max(status,
                          check_one(_program,
                                    each,
                                    json,
                                    all));
    }

    // JSON: one array of every sheet
    if (json)
    {
        emit(_program,
             write_json(all));
    }

    return status;
}

//------------------------------------------------------------------------------
// show
//------------------------------------------------------------------------------

// DShowRequest
//   struct: what `show` was asked.
struct DShowRequest
{
    std::string sheet;
    std::string format = "text";
};

/**
 * @brief Writes the integer C knows a row by, as the command line writes one.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _row    the resolved row.
 * @return the text: hex at the sheet's width; a wide sheet's as wide_constant
 *         gives it; "-" for none.
 *
 * the integer C knows a row by, as the command line writes one: in hex at the
 * sheet's width; a wide sheet's as wide_constant gives it; "-" for none.
 */
std::string
value_text(
    const DSheet&       _sheet,
    const DResolvedRow& _row
)
{
    // nothing to say
    if ( (_row.kind != DRowKind::symbol) ||
         (!_row.error.empty())           ||
         (!_row.has_value) )
    {
        return "-";
    }

    // a narrow sheet: the value is its bits
    if (!is_wide(_sheet.width))
    {
        return hex_of(_row.bits,
                      _sheet.width);
    }

    const DCConstant known = wide_constant(_row);

    return (!known.ok)      ? std::string("-")
         : (known.negative) ? format_signed(static_cast<DI64>(known.value))
                            : ("0x" + format_hex(known.value,
                                                 1,
                                                 true));
}

/**
 * @brief Writes the bits a row sets or lives in, as a person reads them.
 *
 * @param[in] _row  the resolved row.
 * @return the text.
 *
 * the bits a row sets or lives in, as a person reads them.
 */
std::string
bits_text(
    const DResolvedRow& _row
)
{
    // a group, a macro, or a symbol in error
    if ( (_row.kind != DRowKind::symbol) ||
         (_row.def == DDefKind::macro)   ||
         (!_row.error.empty()) )
    {
        return "-";
    }

    // a bit, a range, a value: where it lives
    return (_row.span_lsb >= 0)
           ? runs_text(DWide::run(_row.span_lsb,
                                  _row.span_width),
                       4)
           : runs_text(_row.bits,
                       4);
}

/**
 * @brief Writes a row as show's JSON gives it.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _row    the resolved row.
 * @return the object.
 *
 * a row as show's JSON gives it.
 */
DJsonValue
row_object(
    const DSheet&       _sheet,
    const DResolvedRow& _row
)
{
    DJsonValue made = DJsonValue::object();

    made.set("name",
             DJsonValue::string(shown_name(_row)));
    made.set("local",
             DJsonValue::string(_row.local));
    made.set("kind",
             DJsonValue::string(kind_word(_row)));
    made.set("depth",
             DJsonValue::number(_row.depth));
    made.set("lsb",
             DJsonValue::number(_row.span_lsb));
    made.set("width",
             DJsonValue::number(_row.span_width));
    made.set("bits",
             DJsonValue::string(_row.has_value
                                ? hex_of(_row.bits,
                                         _sheet.width)
                                : std::string()));
    made.set("value",
             DJsonValue::string(value_text(_sheet,
                                           _row)));
    made.set("error",
             DJsonValue::string(_row.error));

    return made;
}

/**
 * @brief Runs `show`: the rows in the sheet's own order, each indented under
 *        its group.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The rows in the sheet's own order, each indented under its group: its name,
 * kind, bits and value, and its error where it has one.
 */
int
run_show(
    kit::DProgram&      _program,
    kit::command        _command,
    const DShowRequest& _request
)
{
    bool    json = false;
    DSource read;

    // a --format word it does not take, or the sheet could not be read
    if ( (!json_or_text(_program,
                        _command,
                        _request.format,
                        json)) ||
         (!read_source(_program,
                       _request.sheet,
                       read)) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution                     resolved = resolve(read.doc);
    DJsonValue                            rows     = DJsonValue::array();
    std::vector<std::vector<std::string>> cells;

    // each row, as JSON
    for (const DResolvedRow& each : resolved.rows)
    {
        rows.push(row_object(read.doc,
                             each));
        cells.push_back({ std::string(static_cast<std::size_t>(each.depth) *
                                      2u,
                                      ' ') + shown_name(each),
                          kind_word(each),
                          bits_text(each),
                          value_text(read.doc,
                                     each) +
                          (each.error.empty() ? std::string()
                                              : "  error: " + each.error) });
    }

    emit(_program,
         json ? write_json(rows) : table(cells));

    return D_CLI_EXIT_OK;
}

//------------------------------------------------------------------------------
// decode
//------------------------------------------------------------------------------

// DDecodeRequest
//   struct: what `decode` was asked.
struct DDecodeRequest
{
    std::string              sheet;
    std::vector<std::string> values;
    std::string              format = "text";
};

// DDecoded
//   struct: what a value holds, as it is found: the table's lines; the
// JSON's bits set, fields and symbols equal to the whole; the bits a bit
// or a range names; and what no symbol names, the answer's no.
struct DDecoded
{
    std::vector<std::vector<std::string>> lines;
    DJsonValue                            bits = DJsonValue::array();

    DJsonValue                            fields = DJsonValue::array();

    DJsonValue                            equals = DJsonValue::array();

    DWide named;
    DWide unnamed;
};

/**
 * @brief Lists the names a range's values have where the field holds what it
 *        holds.
 *
 * @param[in] _resolution  the sheet's resolution.
 * @param[in] _range       the range.
 * @param[in] _field       what the field holds.
 * @return the names.
 *
 * The names a range's values have where the field holds what it holds.
 */
std::vector<std::string>
values_named(
    const DResolution&  _resolution,
    const DResolvedRow& _range,
    const DWide&        _field
)
{
    std::vector<std::string> names;

    // each value placed in the range
    for (const DResolvedRow& value : _resolution.rows)
    {
        // a value of the range, resolved, that the bits hold
        if ( (value.kind == DRowKind::symbol)     &&
             (value.def == DDefKind::field_value) &&
             (value.field == _range.id)           &&
             (value.error.empty())                &&
             (value.bits.slice(_range.span_lsb,
                               _range.span_width) == _field) )
        {
            names.push_back(value.full);
        }
    }

    return names;
}

/**
 * @brief Decodes a range's field in a value - a line and an object - unless it
 *        is zero and zero has no name.
 *
 * @param[in]     _resolution  the sheet's resolution.
 * @param[in]     _range       the range.
 * @param[in]     _value       the value.
 * @param[in,out] _made        what is found, added to.
 *
 * A range's field in the value - a line and an object - unless it is zero and
 * zero has no name, which says nothing.
 */
void
decode_range(
    const DResolution&  _resolution,
    const DResolvedRow& _range,
    const DWide&        _value,
    DDecoded&           _made
)
{
    const DWide                    field = _value.slice(_range.span_lsb,
                                                        _range.span_width);
    const std::vector<std::string> names = values_named(_resolution,
                                                        _range,
                                                        field);

    _made.named |= DWide::run(_range.span_lsb,
                              _range.span_width);

    // nothing set, and no value named
    if ( (!field.any()) &&
         (names.empty()) )
    {
        return;
    }

    DJsonValue  range = DJsonValue::object();
    DJsonValue  said  = DJsonValue::array();
    std::string text  = hex_of(field,
                               _range.span_width);

    // each value's name
    for (const std::string& name : names)
    {
        text += " " + name;
        said.push(DJsonValue::string(name));
    }

    _made.lines.push_back({ _range.full,
                            runs_text(DWide::run(_range.span_lsb,
                                                 _range.span_width),
                                      4),
                            text });
    range.set("name",
              DJsonValue::string(_range.full));
    range.set("value",
              DJsonValue::string(hex_of(field,
                                        _range.span_width)));
    range.set("names",
              std::move(said));
    _made.fields.push(std::move(range));

    return;
}

/**
 * @brief Decodes one symbol that resolved: a bit set, a range's field, or a
 *        literal or an expression the whole value is.
 *
 * @param[in]     _resolution  the sheet's resolution.
 * @param[in]     _row         the resolved row.
 * @param[in]     _value       the value.
 * @param[in,out] _made        what is found, added to.
 *
 * One symbol that resolved: a bit set, a range's field, or a literal or an
 * expression the whole value is.
 */
void
decode_row(
    const DResolution&  _resolution,
    const DResolvedRow& _row,
    const DWide&        _value,
    DDecoded&           _made
)
{
    // a bit
    if ( (_row.def == DDefKind::bit) &&
         (_row.span_lsb >= 0) )
    {
        _made.named.set(_row.span_lsb);

        // set
        if (_value.test(_row.span_lsb))
        {
            _made.lines.push_back({ _row.full,
                                    "bit " + std::to_string(_row.span_lsb),
                                    "set" });
            _made.bits.push(DJsonValue::string(_row.full));
        }
    }
    else if ( (_row.def == DDefKind::range) &&
              (_row.span_lsb >= 0)          &&
              (_row.span_width > 0) )
    {
        decode_range(_resolution,
                     _row,
                     _value,
                     _made);
    }
    else if ( ( (_row.def == DDefKind::literal) ||
                (_row.def == DDefKind::expression) ) &&
              (_row.has_value)                       &&
              (_row.bits == _value) )
    {
        _made.equals.push(DJsonValue::string(_row.full));
    }

    return;
}

/**
 * @brief Decodes a value: each symbol that resolved, then the symbols equal to
 *        the whole, and the bits no bit or range covers.
 *
 * @param[in] _resolution  the sheet's resolution.
 * @param[in] _value       the value.
 * @return what was found.
 *
 * Each symbol that resolved, decoded; then the symbols equal to the whole, and
 * the bits no bit or range covers.
 */
DDecoded
decode_value(
    const DResolution& _resolution,
    const DWide&       _value
)
{
    DDecoded made;

    // each symbol that resolved
    for (const DResolvedRow& each : _resolution.rows)
    {
        // its part of the value
        if ( (each.kind == DRowKind::symbol) &&
             (each.error.empty()) )
        {
            decode_row(_resolution,
                       each,
                       _value,
                       made);
        }
    }

    made.unnamed = _value;

    // each set bit no symbol named
    for (int at = _value.next(0); at >= 0; at = _value.next(at + 1))
    {
        made.unnamed.set(at,
                         (!made.named.test(at)));
    }

    // each symbol the whole value equals
    for (const DJsonValue& each : made.equals.items)
    {
        made.lines.push_back({ "=", each.text, "" });
    }

    // bits no symbol names
    if (made.unnamed.any())
    {
        made.lines.push_back({ "(no symbol)", runs_text(made.unnamed,
                                                        8),
                               "" });
    }

    return made;
}

/**
 * @brief Writes what decode_value found, as decode's JSON gives it.
 *
 * @param[in] _found  what was found.
 * @param[in] _value  the value.
 * @param[in] _width  the sheet's width.
 * @return the object.
 *
 * What decode_value found, as decode's JSON gives it.
 */
DJsonValue
decoded_object(
    const DDecoded& _found,
    const DWide&    _value,
    int             _width
)
{
    DJsonValue made = DJsonValue::object();

    made.set("value",
             DJsonValue::string(hex_of(_value,
                                       _width)));
    made.set("bits",
             _found.bits);
    made.set("fields",
             _found.fields);
    made.set("equals",
             _found.equals);
    made.set("unnamed",
             DJsonValue::string(_found.unnamed.any()
                                ? hex_of(_found.unnamed,
                                         _width)
                                : std::string()));

    return made;
}

/**
 * @brief Reads every VALUE before anything is decoded, so a mistake in the last
 *        is found before any output.
 *
 * @param[in,out] _program  the program, which says a usage error.
 * @param[in]     _command  the command.
 * @param[in]     _texts    the VALUE operands.
 * @param[out]    _values   the values.
 * @return `true` if every VALUE read; `false`, the usage error said, at the
 *         first that does not.
 */
bool
read_values(
    kit::DProgram&                  _program,
    kit::command                    _command,
    const std::vector<std::string>& _texts,
    std::vector<DWide>&             _values
)
{
    // each VALUE
    for (const std::string& each : _texts)
    {
        DWide       value;
        bool        negative = false;
        std::string error;

        // not a value
        if (!read_value(each,
                        value,
                        negative,
                        error))
        {
            (void)_program.usage_error(_command,
                                       error);

            return false;
        }

        _values.push_back(value);
    }

    return true;
}

/**
 * @brief Runs `decode`: each value decoded, as lines and tables or as JSON.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_NO, when any sets a bit no symbol names; or
 *         D_CLI_EXIT_TROUBLE, said.
 *
 * Each value decoded: its line and its table, each table row indented under it,
 * or all of them as JSON; the answer is no when any sets a bit no symbol names.
 */
int
run_decode(
    kit::DProgram&        _program,
    kit::command          _command,
    const DDecodeRequest& _request
)
{
    bool               json = false;
    DSource            read;
    std::vector<DWide> values;

    // a --format word it does not take, a VALUE that does not read, or the
    // sheet could not be read
    if ( (!json_or_text(_program,
                        _command,
                        _request.format,
                        json)) ||
         (!read_source(_program,
                       _request.sheet,
                       read))  ||
         (!read_values(_program,
                       _command,
                       _request.values,
                       values)) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution resolved = resolve(read.doc);
    DJsonValue        all      = DJsonValue::array();
    int               status   = D_CLI_EXIT_OK;

    // each value, decoded
    for (const DWide& each : values)
    {
        DDecoded found = decode_value(resolved,
                                      each);

        status = found.unnamed.any() ? D_CLI_EXIT_NO : status;
        all.push(decoded_object(found,
                                each,
                                read.doc.width));

        // each line, indented under its value
        for (std::vector<std::string>& line : found.lines)
        {
            line.front() = INDENT + line.front();
        }

        // text as it is found, so it comes in step with any diagnostic
        if (!json)
        {
            emit(_program,
                 hex_of(each,
                        read.doc.width) + "\n" +
                 table(found.lines));
        }
    }

    emit(_program,
         json ? write_json(all) : std::string());

    return status;
}

//------------------------------------------------------------------------------
// eval
//------------------------------------------------------------------------------

// DEvalRequest
//   struct: what `eval` was asked.
struct DEvalRequest
{
    std::string              sheet;
    std::vector<std::string> expressions;
    std::string              format = "text";
};

/**
 * @brief The bits a name in an expression stands for.
 *
 * @param[in]  _resolution  the sheet's resolution.
 * @param[in]  _name        the name: a macro name, or a symbol's own name where
 *                          one symbol has it, as row_named takes them.
 * @param[out] _value       the symbol's bits.
 * @param[out] _error       why the name stands for nothing.
 * @return `true` if the name is a symbol with a value; quietly `false`
 *         otherwise, the evaluator saying what went wrong.
 */
bool
symbol_bits(
    const DResolution& _resolution,
    const std::string& _name,
    DWide&             _value,
    std::string&       _error
)
{
    const auto          exact = _resolution.by_full.find(_name);
    const DResolvedRow* found = (exact != _resolution.by_full.end())
                                ? _resolution.find(exact->second)
                                : nullptr;
    int                 count = 0;

    // each symbol of the name
    for (const DResolvedRow& each : _resolution.rows)
    {
        // named so: kept while it is the only one
        if ( (found == nullptr)              &&
             (each.kind == DRowKind::symbol) &&
             (each.local == _name) )
        {
            ++count;
            found = (count == 1) ? &each : nullptr;
        }
    }

    _error = (count > 1)
             ? "'" + _name + "' names " + std::to_string(count) +
               " symbols; use the macro name"
           : (found == nullptr)
             ? "unknown name '" + _name + "'"
           : ( (!found->error.empty()) ||
               (!found->has_value) )
             ? found->full + " has no value"
             : std::string();
    _value = _error.empty() ? found->bits : _value;

    return _error.empty();
}

/**
 * @brief Parses and evaluates one expression over the sheet's symbols, within
 *        its width.
 *
 * @param[in,out] _program  the program, which says an error.
 * @param[in]     _text     the expression.
 * @param[in]     _lookup   the names' values.
 * @param[in]     _width    the sheet's width.
 * @param[out]    _object   the result, for the JSON.
 * @param[out]    _shown    the result as text: hex, decimal while it fits 64
 *                          bits, binary, and the bits it sets.
 * @return `true` if it evaluated; `false`, the error said, if not.
 */
bool
eval_one(
    kit::DProgram&     _program,
    const std::string& _text,
    const DWideLookup& _lookup,
    int                _width,
    DJsonValue&        _object,
    std::string&       _shown
)
{
    const DWideEvaluation found = evaluate_wide(parse_expression(_text),
                                                _lookup,
                                                _width);

    // not a value: the answer is no
    if (!found.ok)
    {
        _program.report(kit::DSeverity::error,
                        "'" + _text + "': " + found.error);

        return false;
    }

    // a shift went past the width: warned
    if (found.overshift)
    {
        _program.report(kit::DSeverity::warning,
                        "'" + _text + "': a shift past the sheet's width "
                        "gave zero");
    }

    const bool        narrow  = found.value.fits(64);
    const std::string decimal = narrow ? format_dec(found.value.low())
                                       : std::string("-");

    _object = DJsonValue::object();
    _object.set("expression",
                DJsonValue::string(_text));
    _object.set("hex",
                DJsonValue::string(hex_of(found.value,
                                          _width)));
    _object.set("decimal",
                DJsonValue::string(narrow ? decimal
                                          : std::string()));
    _object.set("binary",
                DJsonValue::string(binary_of(found.value)));
    _object.set("bits",
                DJsonValue::string(runs_text(found.value,
                                             8)));
    _shown = _text + "\n" +
             table({ { INDENT + std::string("hex"),
                       hex_of(found.value,
                              _width) },
                     { INDENT + std::string("decimal"), decimal },
                     { INDENT + std::string("binary"),
                       binary_of(found.value) },
                     { INDENT + std::string("bits"),
                       runs_text(found.value,
                                 8) } });

    return true;
}

/**
 * @brief Runs `eval`: each expression evaluated in turn, as text or as JSON.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_NO, when any does not evaluate; or
 *         D_CLI_EXIT_TROUBLE, said.
 *
 * Each expression evaluated in turn, its text written as it is found, or all of
 * them as JSON; the answer is no when any does not evaluate.
 */
int
run_eval(
    kit::DProgram&      _program,
    kit::command        _command,
    const DEvalRequest& _request
)
{
    bool    json = false;
    DSource read;

    // a --format word it does not take, or the sheet could not be read
    if ( (!json_or_text(_program,
                        _command,
                        _request.format,
                        json)) ||
         (!read_source(_program,
                       _request.sheet,
                       read)) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution resolved = resolve(read.doc);
    const DWideLookup lookup   = [&resolved](const std::string& _name,
                                             DWide&             _value,
                                             std::string&       _error)
    {
        return symbol_bits(resolved,
                           _name,
                           _value,
                           _error);
    };
    DJsonValue        all      = DJsonValue::array();
    int               status   = D_CLI_EXIT_OK;

    // each expression
    for (const std::string& each : _request.expressions)
    {
        DJsonValue  object;
        std::string shown;

        // it did not evaluate
        if (!eval_one(_program,
                      each,
                      lookup,
                      read.doc.width,
                      object,
                      shown))
        {
            status = D_CLI_EXIT_NO;

            continue;
        }

        all.push(std::move(object));
        emit(_program,
             json ? std::string() : shown);
    }

    emit(_program,
         json ? write_json(all) : std::string());

    return status;
}

//------------------------------------------------------------------------------
// convert
//------------------------------------------------------------------------------

// DConvertRequest
//   struct: what `convert` was asked.
struct DConvertRequest
{
    std::string sheet;
    std::string to  = "sheet";
    std::string out = "-";
    std::string date;
};

/**
 * @brief Runs `convert`: the sheet in another shape, whole, to a file or the
 *        output.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The sheet in another shape, whole, to a file or the output.
 */
int
run_convert(
    kit::DProgram&         _program,
    kit::command           _command,
    const DConvertRequest& _request
)
{
    const int   shape  = choice_of(_request.to,
                                   SHAPES);
    std::string date;
    DSource     read;
    int         status = D_CLI_EXIT_OK;

    // a shape it does not take
    if (shape < 0)
    {
        return bad_word(_program,
                        _command,
                        "--to",
                        _request.to,
                        SHAPES);
    }

    // a --date it does not take, or the sheet could not be read
    if ( (date_given(_program,
                     _command,
                     _request.date,
                     date) !=
          D_CLI_EXIT_OK) ||
         (!read_source(_program,
                       _request.sheet,
                       read)) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    (void)write_or_say(_program,
                       _request.out,
                       sheet_text(read.doc,
                                  static_cast<DJsonShape>(shape),
                                  date),
                       status);

    return status;
}

//------------------------------------------------------------------------------
// examples
//------------------------------------------------------------------------------

// DExamplesRequest
//   struct: what `examples` was asked.
struct DExamplesRequest
{
    std::string format = "text";
};

/**
 * @brief Writes every example as examples' JSON gives them.
 *
 * @param[in] _all  the examples.
 * @return the JSON.
 *
 * Every example, as examples' JSON gives them.
 */
DJsonValue
examples_object(
    const std::vector<DExampleInfo>& _all
)
{
    DJsonValue list = DJsonValue::array();

    // each example, as JSON
    for (const DExampleInfo& each : _all)
    {
        DJsonValue made = DJsonValue::object();

        made.set("name",
                 DJsonValue::string(each.name));
        made.set("title",
                 DJsonValue::string(each.title));
        made.set("shelf",
                 DJsonValue::string(each.shelf));
        made.set("width",
                 DJsonValue::number(each.width));
        list.push(std::move(made));
    }

    return list;
}

/**
 * @brief Writes the examples by shelf, as the File menu lists them.
 *
 * @param[in] _all  the examples.
 * @return the text.
 *
 * The examples by shelf, each shelf as the File menu lists it, in the order the
 * first of each comes: a heading, then a line for each, its width
 * right-aligned - one table, so every shelf's columns line up.
 */
std::string
examples_text(
    const std::vector<DExampleInfo>& _all
)
{
    std::vector<std::string>              shelves;
    std::vector<std::vector<std::string>> cells;

    // each example's shelf, once
    for (const DExampleInfo& each : _all)
    {
        // a shelf not yet listed
        if (choice_of(each.shelf,
                      shelves) < 0)
        {
            shelves.push_back(each.shelf);
        }
    }

    // each shelf, with its examples
    for (const std::string& shelf : shelves)
    {
        cells.push_back({ shelf + ":" });

        // each example
        for (const DExampleInfo& each : _all)
        {
            const std::string bits = std::to_string(each.width);

            // on the shelf
            if (each.shelf == shelf)
            {
                cells.push_back({ "  " + each.name,
                                  std::string((bits.size() < 5u)
                                              ? (5u - bits.size())
                                              : 0u,
                                              ' ') + bits + " bits",
                                  each.title });
            }
        }
    }

    return table(cells);
}

/**
 * @brief Runs `examples`: the built-in examples, as text or as JSON.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The built-in examples, as text or as JSON.
 */
int
run_examples(
    kit::DProgram&          _program,
    kit::command            _command,
    const DExamplesRequest& _request
)
{
    bool json = false;

    // a --format word it does not take
    if (!json_or_text(_program,
                      _command,
                      _request.format,
                      json))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    emit(_program,
         json ? write_json(examples_object(example_list()))
              : examples_text(example_list()));

    return D_CLI_EXIT_OK;
}

//------------------------------------------------------------------------------
// gen
//------------------------------------------------------------------------------

/**
 * @brief Writes the files beside the header that were asked for: the bitfield
 *        and the export.
 *
 * @param[in,out] _program   the program, which says an error.
 * @param[in]     _command   the command.
 * @param[in]     _request   what gen was asked.
 * @param[in]     _read      the sheet, as it was read.
 * @param[in]     _resolved  the sheet's resolution.
 * @param[in]     _header    the header written.
 * @param[out]    _status    trouble, at the first file not written.
 * @return `true` if every file asked for was written.
 */
bool
gen_files(
    kit::DProgram&     _program,
    kit::command       _command,
    const DGenRequest& _request,
    const DSource&     _read,
    const DResolution& _resolved,
    const DGenerated&  _header,
    int&               _status
)
{
    return ( ( (!given(_command,
                       "--bitfield")) ||
               (write_or_say(_program,
                             _request.bitfield,
                             write_bitfield(_read.doc),
                             _status)) ) &&
             ( (!given(_command,
                       "--export")) ||
               (write_or_say(_program,
                             _request.everything,
                             write_export(_read.doc,
                                          _resolved,
                                          _header),
                             _status)) ) );
}

/**
 * @brief Writes the header, to its file or the output, then the self-test,
 *        which includes the header by its file's name.
 *
 * @param[in,out] _program   the program, which says a failure.
 * @param[in]     _command   the command.
 * @param[in]     _request   the request, as parsed.
 * @param[in]     _read      the sheet read, and where it came from.
 * @param[in]     _resolved  its resolution.
 * @param[in]     _header    the header made.
 * @param[in]     _status    the status so far.
 * @return `_status`; or D_CLI_EXIT_TROUBLE, said.
 *
 * The header, to its file or the output - the output only when no JSON file was
 * asked for alone - then the self-test, which includes the header by its file's
 * name.
 */
int
gen_write(
    kit::DProgram&     _program,
    kit::command       _command,
    const DGenRequest& _request,
    const DSource&     _read,
    const DResolution& _resolved,
    const DGenerated&  _header,
    int                _status
)
{
    const bool to_file    = given(_command,
                                  "--out");
    const bool json_alone = ( (given(_command,
                                     "--bitfield")) ||
                              (given(_command,
                                     "--export")) );
    int        status     = _status;

    // no file and not only JSON: the header on the output
    if ( (!to_file) &&
         (!json_alone) )
    {
        emit(_program,
             _header.text);
    }

    // a file asked for, and not written
    if ( (to_file) &&
         (!write_or_say(_program,
                        _request.out,
                        _header.text,
                        status)) )
    {
        return status;
    }

    // a self-test asked for: written
    if (given(_command,
              "--self-test"))
    {
        (void)write_or_say(_program,
                           _request.self_test,
                           self_test(_read.doc,
                                     _resolved,
                                     _read.doc.gen.file_name),
                           status);
    }

    return status;
}

}  // anonymous namespace

/*
add_gen_options
  The options bitwisedom-gen took, each bound to the request, and described
as help and the grammar say them.
*/
void
add_gen_options(
    kit::command _command,
    DGenRequest& _request
)
{
    _command.add_option("-o,--out",
                        _request.out,
                        "write the header to FILE; standard output by "
                        "default")
            .type_name("FILE");
    _command.add_option("--self-test",
                        _request.self_test,
                        "write the header's self-test to FILE: it compiles "
                        "only if every macro has the sheet's value")
            .type_name("FILE");
    _command.add_option("--bitfield",
                        _request.bitfield,
                        "write the sheet as a bitfield to FILE as well")
            .type_name("FILE");
    _command.add_option("--export",
                        _request.everything,
                        "write everything about the sheet to FILE as well")
            .type_name("FILE");
    _command.add_option("--lang",
                        _request.lang,
                        "the header's language: c or cpp")
            .type_name("LANG")
            .default_str("the sheet's");
    _command.add_option("--form",
                        _request.form,
                        "macros, or C++ constants")
            .type_name("FORM")
            .default_str("the sheet's");
    _command.add_option("--style",
                        _request.style,
                        "the header's style: djinterp or plain")
            .type_name("STYLE")
            .default_str("the sheet's");
    _command.add_option("--level",
                        _request.level,
                        "the language level: " + word_list(level_words()))
            .type_name("LEVEL")
            .default_str("the sheet's");
    _command.add_option("--word",
                        _request.word,
                        "a wide sheet's array words: 8, 16, 32 or 64 bits")
            .type_name("BITS")
            .default_str("the sheet's");
    _command.add_option("--date",
                        _request.date,
                        "the banner's date, so a build writes the same bytes "
                        "every day")
            .type_name("YYYY.MM.DD")
            .default_str("today's");
    _command.add_flag("--check",
                      _request.check,
                      "report the sheet's issues; write nothing");

    return;
}

/*
run_gen
  bitwisedom-gen's work, step for step: the date, the sheet, the settings
over it, its issues; then the files, the header named for the file it goes
to.
*/
int
run_gen(
    kit::DProgram&     _program,
    kit::command       _command,
    const DGenRequest& _request
)
{
    const std::string operand = given(_command,
                                      "--example")
                                ? ("example:" + _request.example)
                                : _request.sheet;
    std::string       date;
    DSource           read;

    // a --date it does not take, or the sheet could not be read
    if ( (date_given(_program,
                     _command,
                     _request.date,
                     date) !=
          D_CLI_EXIT_OK)      ||
         (!read_source(_program,
                       operand,
                       read)) ||
         (apply_settings(_program,
                         _command,
                         _request,
                         read.doc.gen) !=
          D_CLI_EXIT_OK) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution resolved = resolve(read.doc);
    int               status   = (report_issues(_program,
                                                operand,
                                                resolved) > 0)
                                 ? D_CLI_EXIT_NO
                                 : D_CLI_EXIT_OK;

    // the issues alone
    if (_request.check)
    {
        return status;
    }

    // the header is named for the file it is written to
    if ( (given(_command,
                "--out")) &&
         (!kit::is_standard(_request.out)) )
    {
        read.doc.gen.file_name = file_name_of(_request.out);
    }

    const DGenerated header = generate(read.doc,
                                       resolved,
                                       date);

    report_lines(_program,
                 static_cast<int>(kit::DSeverity::note),
                 operand,
                 header.notes);

    return gen_files(_program,
                     _command,
                     _request,
                     read,
                     resolved,
                     header,
                     status)
           ? gen_write(_program,
                       _command,
                       _request,
                       read,
                       resolved,
                       header,
                       status)
           : status;
}

namespace
{

/**
 * @brief Defines `gen` and `check`.
 *
 * @param[in,out] _program  the program.
 *
 * gen and check.
 */
void
define_gen_check(
    kit::DProgram& _program
)
{
    const auto   gens = std::make_shared<DGenRequest>();
    kit::command gen  = _program.add_command(
        "gen",
        "write a sheet's header, in C or C++",
        [gens](kit::DProgram& _p, kit::command _c)
        {
            return run_gen(_p,
                           _c,
                           *gens);
        });

    gen.group(reading);
    gen.add_option("SHEET",
                   gens->sheet,
                   "the sheet: a sheet file, a bitfield or an export; "
                   "example:NAME for a built-in example; - for standard "
                   "input")
       .required();
    add_gen_options(gen,
                    *gens);

    const auto   checks = std::make_shared<DCheckRequest>();
    kit::command check  = _program.add_command(
        "check",
        "report every issue of every sheet; write nothing else",
        [checks](kit::DProgram& _p, kit::command _c)
        {
            return run_check(_p,
                             _c,
                             *checks);
        });

    check.group(reading);
    check.add_option("SHEET",
                     checks->sheets,
                     "the sheets, as gen reads one")
         .required();
    add_format(check,
               checks->format);

    return;
}

/**
 * @brief Defines `show` and `decode`.
 *
 * @param[in,out] _program  the program.
 *
 * show and decode.
 */
void
define_show_decode(
    kit::DProgram& _program
)
{
    const auto   shows = std::make_shared<DShowRequest>();
    kit::command show  = _program.add_command(
        "show",
        "list every row as it resolves: name, kind, bits and value",
        [shows](kit::DProgram& _p, kit::command _c)
        {
            return run_show(_p,
                            _c,
                            *shows);
        });

    show.group(reading);
    show.add_option("SHEET",
                    shows->sheet,
                    "the sheet, as gen reads one")
        .required();
    add_format(show,
               shows->format);

    const auto   decodes = std::make_shared<DDecodeRequest>();
    kit::command decode  = _program.add_command(
        "decode",
        "say what values hold: each bit set, each field's value and its name",
        [decodes](kit::DProgram& _p, kit::command _c)
        {
            return run_decode(_p,
                              _c,
                              *decodes);
        });

    decode.group(reading);
    decode.add_option("SHEET",
                      decodes->sheet,
                      "the sheet, as gen reads one")
          .required();
    decode.add_option("VALUE",
                      decodes->values,
                      "a value: 42, 0x2A, 0o52 or 0b101010, `_` between "
                      "digits")
          .required();
    add_format(decode,
               decodes->format);

    return;
}

/**
 * @brief Defines `eval` and `convert`.
 *
 * @param[in,out] _program  the program.
 *
 * eval and convert.
 */
void
define_eval_convert(
    kit::DProgram& _program
)
{
    const auto   evals = std::make_shared<DEvalRequest>();
    kit::command eval  = _program.add_command(
        "eval",
        "evaluate C expressions over a sheet's symbols, every way",
        [evals](kit::DProgram& _p, kit::command _c)
        {
            return run_eval(_p,
                            _c,
                            *evals);
        });

    eval.group(reading);
    eval.add_option("SHEET",
                    evals->sheet,
                    "the sheet, as gen reads one")
        .required();
    eval.add_option("EXPRESSION",
                    evals->expressions,
                    "an expression, quoted as the shell needs it")
        .required();
    add_format(eval,
               evals->format);

    const auto   converts = std::make_shared<DConvertRequest>();
    kit::command convert  = _program.add_command(
        "convert",
        "write a sheet in another shape: a sheet file, a bitfield or an "
        "export",
        [converts](kit::DProgram& _p, kit::command _c)
        {
            return run_convert(_p,
                               _c,
                               *converts);
        });

    convert.group(reading);
    convert.add_option("SHEET",
                       converts->sheet,
                       "the sheet, as gen reads one")
           .required();
    convert.add_option("--to",
                       converts->to,
                       "the shape: sheet, bitfield or export")
           .type_name("SHAPE")
           .default_str("sheet");
    convert.add_option("-o,--out",
                       converts->out,
                       "write it to FILE")
           .type_name("FILE")
           .default_str("standard output");
    convert.add_option("--date",
                       converts->date,
                       "an export's header's date")
           .type_name("YYYY.MM.DD")
           .default_str("today's");

    return;
}

/**
 * @brief Defines `examples`.
 *
 * @param[in,out] _program  the program.
 *
 * examples.
 */
void
define_examples(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DExamplesRequest>();
    kit::command made    = _program.add_command(
        "examples",
        "list the built-in examples, by shelf",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_examples(_p,
                                _c,
                                *request);
        });

    made.group(reading);
    add_format(made,
               request->format);

    return;
}

}  // anonymous namespace

/*
add_read_commands
  Each command with its request, owned by its work, so it lives as long as
the program and every option bound to it.
*/
void
add_read_commands(
    kit::DProgram& _program
)
{
    define_gen_check(_program);
    define_show_decode(_program);
    define_eval_convert(_program);
    define_examples(_program);

    return;
}

}  // namespace cmd
}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
