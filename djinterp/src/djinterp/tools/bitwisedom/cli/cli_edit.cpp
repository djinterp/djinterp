/*******************************************************************************
* djinterp [cpp][tools]                                             cli_edit.cpp
*
* The commands that make a sheet or a row: new, import, add and change.
*   A changing command reads its sheet, changes it in memory, and writes it
* back where it came from, in the shape it came in, whole or not at all
* (GRAMMAR.html, R20): the change is made by the model's own edits - those
* the window makes - so a row the window would refuse is refused here in
* the same words. Every operand is checked before anything is written, so
* a command that fails leaves the file as it was.
*   A row is defined as a bitfield's row is, by options: one definition -
* a bit, a range, a value in a range, a literal, an expression, a macro, or
* for add a group - and anything else a row may say. add takes exactly
* one definition; change takes one to replace the row's, or only the parts
* of its own - a range's width, a value's number, a macro's parameters -
* and keeps whatever it is not given. An option counts as given when it is
* on the command line at all, so `--note=` clears a note.
*
*
* path:      /src/djinterp/tools/bitwisedom/cli/cli_edit.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.10.25
*******************************************************************************/
#include "./cli_internal.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::make_shared
#include <string>   // std::string
#include <utility>  // std::move
#include <vector>   // std::vector
// bitwisedom
#include <djinterp/tools/bitwisedom/bits.hpp>     // runs_text, default_bias
#include <djinterp/tools/bitwisedom/cimport.hpp>  // import_code, merge_rows
#include <djinterp/tools/bitwisedom/edit.hpp>     // try_insert, try_change
#include <djinterp/tools/bitwisedom/persist.hpp>  // read_enum, enum_word


namespace bitwisedom
{
namespace cmd
{

namespace
{

// MODELS / NEW_SHAPES
//   constants: the data models' words, and the shapes a new sheet is
// written in.
const std::vector<std::string> MODELS     = { "lp64", "llp64", "ilp32" };
const std::vector<std::string> NEW_SHAPES = { "sheet", "bitfield" };

// NEXT
//   constant: what --bit and --lsb are, given alone: the next bit free.
const char* const NEXT = "next";

// DEFINITIONS
//   constant: the heading help lists the definitions' options under.
const char* const DEFINITIONS = "Definitions";

// KINDS
//   constant: the options that choose each definition, in DDefKind's order,
// then a group's: one or two names each, the second "" where there is none.
const char* const KINDS[][2] = {
    { "--bit",   ""            },
    { "--bits",  "--lsb"       },
    { "--field", ""            },
    { "--value", ""            },
    { "--expr",  "--expr-file" },
    { "--body",  "--body-file" },
    { "--group", ""            } };

// KIND_COUNT / GROUP
//   constants: how many definitions the options choose among, and a group's
// place among them, after DDefKind's.
const int KIND_COUNT = 7;
const int GROUP      = 6;

// DPart
//   struct: an option that gives a part of one definition - the width of a
// range, the number of a value - and the definition it is a part of.
struct DPart
{
    const char* option;
    DDefKind    kind;
};

// PARTS
//   constant: every part's option.
const DPart PARTS[] = {
    { "--width",    DDefKind::range       },
    { "--number",   DDefKind::field_value },
    { "--encoding", DDefKind::field_value },
    { "--bias",     DDefKind::field_value },
    { "--params",   DDefKind::macro       },
    { "--callable", DDefKind::macro       } };

// ROW_OPTIONS
//   constant: the options of what a row says besides its definition.
const char* const ROW_OPTIONS[] = {
    "--note", "--short", "--prefix", "--suffix", "--colour", "--emit",
    "--isolate", "--name-children", "--exclusive", "--radix", "--int-suffix",
    "--digits" };

// KIND_WORDS / KIND_OPTION
//   constants: each definition as a person names it, and the option that
// chooses it, in DDefKind's order.
const char* const KIND_WORDS[]  = { "a bit", "a range", "a value",
                                    "a literal", "an expression", "a macro" };
const char* const KIND_OPTION[] = { "--bit", "--lsb", "--field", "--value",
                                    "--expr", "--body" };

// ONE_DEFINITION
//   constant: the definitions, as a usage error lists them.
const char* const ONE_DEFINITION =
    "--bit, --bits or --lsb, --field, --value, --expr, --body";

//------------------------------------------------------------------------------
// words
//------------------------------------------------------------------------------

/**
 * @brief Lists each encoding's word, as a sheet file writes it, in DEncoding's
 *        order.
 *
 * @return the words.
 *
 * Each encoding's word, as a sheet file writes it, in DEncoding's order.
 */
std::vector<std::string>
encoding_words()
{
    std::vector<std::string> out;

    // each encoding's word
    for (int i = 0; i < ENCODING_COUNT; ++i)
    {
        out.push_back(enum_word(static_cast<DEncoding>(i)));
    }

    return out;
}

/**
 * @brief Lists each radix's word, inherit to shift, in DRadix's order.
 *
 * @return the words.
 *
 * Each radix's word, inherit to shift, in DRadix's order.
 */
std::vector<std::string>
radix_words()
{
    std::vector<std::string> out;

    // each radix's word
    for (int i = static_cast<int>(DRadix::inherit);
         i <= static_cast<int>(DRadix::shift);
         ++i)
    {
        out.push_back(enum_word(static_cast<DRadix>(i)));
    }

    return out;
}

/**
 * @brief Lists each integer suffix's word, inherit to ull, in DIntSuffix's
 *        order.
 *
 * @return the words.
 *
 * Each integer suffix's word, inherit to ull, in DIntSuffix's order.
 */
std::vector<std::string>
suffix_words()
{
    std::vector<std::string> out;

    // each suffix's word
    for (int i = static_cast<int>(DIntSuffix::inherit);
         i <= static_cast<int>(DIntSuffix::ull);
         ++i)
    {
        out.push_back(enum_word(static_cast<DIntSuffix>(i)));
    }

    return out;
}

//------------------------------------------------------------------------------
// new
//------------------------------------------------------------------------------

// DNewRequest
//   struct: what `new` was asked.
struct DNewRequest
{
    std::string title = "untitled";
    std::string width = "32";
    std::string prefix;
    std::string suffix;
    std::string to    = "sheet";
    std::string out   = "-";
};

/**
 * @brief Runs `new`: File > New's sheet under the title, width and affixes
 *        given.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * File > New's sheet - a full-width range named root, and in it one bit - under
 * the title, width and affixes given.
 */
int
run_new(
    kit::DProgram&     _program,
    kit::command       _command,
    const DNewRequest& _request
)
{
    DI64      width = 0;
    const int shape = choice_of(_request.to,
                                NEW_SHAPES);

    // a --width that is no width a sheet can have
    if ( (!read_number(_request.width,
                       width)) ||
         (width < 1)           ||
         (width > MAX_WIDTH) )
    {
        return _program.usage_error(_command,
                                    "--width: '" + _request.width + "' is "
                                    "not a width from 1 to " +
                                    std::to_string(MAX_WIDTH) + " bits");
    }

    // a shape it does not take
    if (shape < 0)
    {
        return bad_word(_program,
                        _command,
                        "--to",
                        _request.to,
                        NEW_SHAPES);
    }

    DSheet made = make_document(_request.title,
                                static_cast<int>(width));

    made.prefix = _request.prefix;
    made.suffix = _request.suffix;

    const int failed = kit::write_file(_request.out,
                                       sheet_text(made,
                                                  static_cast<DJsonShape>(
                                                      shape),
                                                  today()));

    return (failed == 0) ? D_CLI_EXIT_OK
                         : _program.file_error("write",
                                               _request.out,
                                               failed);
}

//------------------------------------------------------------------------------
// import
//------------------------------------------------------------------------------

// DImportRequest
//   struct: what `import` was asked.
struct DImportRequest
{
    std::vector<std::string> files;
    std::string              level = "c99";
    std::string              model;
    std::string              title;
    std::string              file_name;
    std::string              to    = "sheet";
    std::string              out   = "-";
};

/**
 * @brief Reads import's level, data model and shape, each word checked.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @param[out]    _options  receives the importer's options.
 * @param[out]    _shape    receives the shape's index.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The level, the data model and the shape, each word checked, as the importer's
 * options and the shape's index.
 */
int
import_settings(
    kit::DProgram&        _program,
    kit::command          _command,
    const DImportRequest& _request,
    DImportOptions&       _options,
    int&                  _shape
)
{
    const std::vector<std::string> levels = level_words();
    const int                      level  = choice_of(_request.level,
                                                      levels);
    const int                      model  = given(_command,
                                                  "--model")
                                            ? choice_of(_request.model,
                                                        MODELS)
                                            : static_cast<int>(
                                                  host_data_model());

    _shape = choice_of(_request.to,
                       NEW_SHAPES);

    // a --level it does not take
    if (level < 0)
    {
        return bad_word(_program,
                        _command,
                        "--level",
                        _request.level,
                        levels);
    }

    // a --data-model it does not take
    if (model < 0)
    {
        return bad_word(_program,
                        _command,
                        "--model",
                        _request.model,
                        MODELS);
    }

    // a shape it does not take
    if (_shape < 0)
    {
        return bad_word(_program,
                        _command,
                        "--to",
                        _request.to,
                        NEW_SHAPES);
    }

    _options.level     = static_cast<DStandard>(level);
    _options.model     = static_cast<DDataModel>(model);
    _options.title     = _request.title;
    _options.file_name = _request.file_name;

    return D_CLI_EXIT_OK;
}

/**
 * @brief Reads one file and imports it, every note at its line; the first makes
 *        the sheet, each after it is merged in.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _file     the file.
 * @param[in]     _options  the importer's options.
 * @param[in]     _first    whether it is the first.
 * @param[in,out] _made     the sheet.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. A file with no #define in
 *         it is trouble.
 *
 * One file read and imported, every note at its line; the first makes the
 * sheet, each after it merged in. A file with no #define in it is trouble, as
 * nothing came of it.
 */
int
import_one(
    kit::DProgram&        _program,
    const std::string&    _file,
    const DImportOptions& _options,
    bool                  _first,
    DSheet&               _made
)
{
    std::string text;
    const int   failed = kit::read_file(_file,
                                        text);

    // the file could not be read
    if (failed != 0)
    {
        return _program.file_error("read",
                                   _file,
                                   failed);
    }

    DImported read = import_code(text,
                                 _options);

    report_lines(_program,
                 static_cast<int>(kit::DSeverity::note),
                 _file,
                 read.notes);

    // nothing came of it
    if (!read.ok)
    {
        _program.report_at(kit::DSeverity::error,
                           _file,
                           0L,
                           0L,
                           "there is no #define in it");

        return D_CLI_EXIT_TROUBLE;
    }

    _program.note(1,
                  _file + ": " + plural(read.definitions,
                                        "definition") +
                  " read");

    // the first file: its sheet is the one made
    if (_first)
    {
        _made = std::move(read.result);

        return D_CLI_EXIT_OK;
    }

    const DMerged into = merge_rows(_made,
                                    0,
                                    read.result);

    report_lines(_program,
                 static_cast<int>(kit::DSeverity::note),
                 _file,
                 into.notes);

    return D_CLI_EXIT_OK;
}

/**
 * @brief Runs `import`: every file imported in turn, then the sheet written
 *        whole.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * Every file imported in turn, then the sheet written whole.
 */
int
run_import(
    kit::DProgram&        _program,
    kit::command          _command,
    const DImportRequest& _request
)
{
    DImportOptions options;
    int            shape  = 0;
    int            status = import_settings(_program,
                                            _command,
                                            _request,
                                            options,
                                            shape);
    DSheet         made;

    // each file, until one fails
    for (std::size_t i = 0;
         ( (status == D_CLI_EXIT_OK) &&
           (i < _request.files.size()) );
         ++i)
    {
        status = import_one(_program,
                            _request.files[i],
                            options,
                            (i == 0u),
                            made);
    }

    // a file not imported
    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    const int failed = kit::write_file(_request.out,
                                       sheet_text(made,
                                                  static_cast<DJsonShape>(
                                                      shape),
                                                  today()));

    return (failed == 0) ? D_CLI_EXIT_OK
                         : _program.file_error("write",
                                               _request.out,
                                               failed);
}

//------------------------------------------------------------------------------
// what a row is given
//------------------------------------------------------------------------------

// DDefinitionOptions
//   struct: a row's definition as add and change take it: the options that
// choose one, and the parts that go with them.
struct DDefinitionOptions
{
    std::string bit;
    std::string bits;
    std::string lsb;
    std::string width;
    std::string field;
    std::string number;
    std::string encoding;
    std::string bias;
    std::string value;
    std::string expr;
    std::string expr_file;
    std::string body;
    std::string body_file;
    std::string params;
    bool        callable = false;
    bool        group    = false;
};

// DRowOptions
//   struct: what any row may say besides its definition: its texts, its
// colour, how its literal is written, and its switches - each read only
// when it was given.
struct DRowOptions
{
    std::string note;
    std::string short_name;
    std::string prefix;
    std::string suffix;
    std::string colour;
    std::string radix_word;
    std::string suffix_word;
    std::string digits;
    bool        emit          = true;
    bool        isolate       = false;
    bool        name_children = false;
    bool        exclusive     = true;
};

/**
 * @brief Says which definition the options choose.
 *
 * @param[in] _command  the command.
 * @return its index in KINDS; -1 for none, and KIND_COUNT for more than one.
 *
 * Which definition the options choose: its index in KINDS; -1 for none, and
 * KIND_COUNT for more than one.
 */
int
chosen_kind(
    kit::command _command
)
{
    int found = -1;
    int count = 0;

    // each definition's options
    for (int i = 0; i < KIND_COUNT; ++i)
    {
        const bool named = ( (given(_command,
                                    KINDS[i][0])) ||
                             ( (KINDS[i][1][0] != '\0') &&
                               (given(_command,
                                      KINDS[i][1])) ) );

        found = named ? i : found;
        count += named ? 1 : 0;
    }

    return (count > 1) ? KIND_COUNT : found;
}

/**
 * @brief Checks that every part given belongs to the definition the row will
 *        have.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _kind     the definition.
 * @param[in]     _chosen   whether the options chose it.
 * @param[in]     _name     the row's name.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. A usage error for the
 *         first that does not says where it goes.
 *
 * Every part given belongs to the definition the row will have; a usage error
 * for the first that does not, which says where it goes - or, when no
 * definition was given, what the row is.
 */
int
parts_fit(
    kit::DProgram&     _program,
    kit::command       _command,
    DDefKind           _kind,
    bool               _chosen,
    const std::string& _name
)
{
    const int kind = static_cast<int>(_kind);

    // each part's option, given for another definition
    for (const DPart& each : PARTS)
    {
        // not given, or the chosen definition's
        if ( (!given(_command,
                     each.option)) ||
             (each.kind == _kind) )
        {
            continue;
        }

        const int owner = static_cast<int>(each.kind);

        return _program.usage_error(
                   _command,
                   _chosen
                       ? std::string(each.option) + " goes with " +
                         KIND_OPTION[owner]
                       : std::string(each.option) + " is " +
                         KIND_WORDS[owner] + "'s, and " + _name + " is " +
                         KIND_WORDS[kind]);
    }

    // a range's own bits give its width
    if ( (_kind == DDefKind::range) &&
         (given(_command,
                "--bits"))          &&
         (given(_command,
                "--width")) )
    {
        return _program.usage_error(_command,
                                    "--width goes with --lsb: --bits gives "
                                    "its own");
    }

    return D_CLI_EXIT_OK;
}

/**
 * @brief An option's text, or a file's, read whole.
 *
 * @param[in,out] _program  the program, which says the error.
 * @param[in]     _text     the text given, when no file is.
 * @param[in]     _file     the file to read it from, `-` for standard input;
 *                          empty for none.
 * @param[out]    _out      the text.
 * @param[out]    _status   trouble, when the file could not be read.
 * @return `true` if the text is had.
 *
 * A file lets text that the shells would take apart be given without quoting.
 */
bool
text_or_file(
    kit::DProgram&     _program,
    const std::string& _text,
    const std::string& _file,
    std::string&       _out,
    int&               _status
)
{
    // the text itself
    if (_file.empty())
    {
        _out = _text;

        return true;
    }

    std::string read;
    const int   failed = kit::read_file(_file,
                                        read);

    // the file could not be read
    if (failed != 0)
    {
        _status = _program.file_error("read",
                                      _file,
                                      failed);

        return false;
    }

    // one trailing newline is the file's, not the text's
    if ( (!read.empty()) &&
         (read.back() == '\n') )
    {
        read.pop_back();
        read.erase( ( (!read.empty()) &&
                      (read.back() == '\r') )
                        ? read.size() - 1u
                        : read.size() );
    }

    _out = read;

    return true;
}

/**
 * @brief Reads a RANGE as the grammar writes one.
 *
 * @param[in]  _text   the text: `4..6`, `6..4`, or one bit, `5`.
 * @param[out] _lsb    its lowest bit.
 * @param[out] _width  its width.
 * @return `true` if the text is a RANGE.
 */
bool
read_range(
    const std::string& _text,
    int&               _lsb,
    int&               _width
)
{
    const std::size_t dots = _text.find("..");
    DI64              low  = 0;
    DI64              high = 0;
    const bool        read = (dots == std::string::npos)
                             ? read_number(_text,
                                           low)
                             : ( (read_number(_text.substr(0,
                                                           dots),
                                              low)) &&
                                 (read_number(_text.substr(dots + 2u),
                                              high)) );

    high = (dots == std::string::npos) ? low : high;

    // either way round
    if (low > high)
    {
        const DI64 swap = low;

        low  = high;
        high = swap;
    }

    _lsb   = static_cast<int>(low);
    _width = static_cast<int>(high - low + 1);

    return ( (read)     &&
             (low >= 0) &&
             (high < MAX_WIDTH) );
}

//------------------------------------------------------------------------------
// definitions
//------------------------------------------------------------------------------

/**
 * @brief Defines a bit: --bit, alone the next bit free in the row's group.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in]     _sheet    the sheet.
 * @param[in]     _parent   the id of the row's group.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * --bit, alone the next bit free in the row's group.
 */
int
define_bit(
    kit::DProgram&            _program,
    kit::command              _command,
    const DDefinitionOptions& _options,
    const DSheet&             _sheet,
    int                       _parent,
    DRow&                     _row
)
{
    DI64 at = 0;

    // a --bit that is no bit of the sheet
    if ( (_options.bit != NEXT) &&
         ( (!read_number(_options.bit,
                         at)) ||
           (at < 0)           ||
           (at >= _sheet.width) ) )
    {
        return _program.usage_error(_command,
                                    "--bit: '" + _options.bit + "' is not a "
                                    "bit of the sheet's " +
                                    std::to_string(_sheet.width));
    }

    _row.def = DDefKind::bit;
    _row.bit = (_options.bit == NEXT) ? place_bit(_sheet,
                                                  _parent)
                                      : static_cast<int>(at);

    return D_CLI_EXIT_OK;
}

/**
 * @brief Reads --width, a range's part: one bit or more, inside the sheet from
 *        its lowest.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in]     _sheet    the sheet.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * --width, a range's part: one bit or more, inside the sheet from its lowest.
 */
int
range_width(
    kit::DProgram&            _program,
    kit::command              _command,
    const DDefinitionOptions& _options,
    const DSheet&             _sheet,
    DRow&                     _row
)
{
    DI64 width = _row.width;

    // a --width that is no width
    if ( (given(_command,
                "--width")) &&
         ( (!read_number(_options.width,
                         width)) ||
           (width < 1) ) )
    {
        return _program.usage_error(_command,
                                    "--width: '" + _options.width + "' is "
                                    "not a width of one bit or more");
    }

    _row.width = static_cast<int>(width);

    // past the sheet's highest bit
    if (_row.lsb + _row.width > _sheet.width)
    {
        return _program.usage_error(_command,
                                    "bits " + std::to_string(_row.lsb) +
                                    ".." +
                                    std::to_string(_row.lsb + _row.width -
                                                   1) +
                                    " run past the sheet's " +
                                    std::to_string(_sheet.width));
    }

    return D_CLI_EXIT_OK;
}

/**
 * @brief Defines a range: --bits, or --lsb and its width.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in]     _sheet    the sheet.
 * @param[in]     _parent   the id of the row's group.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * --bits, or --lsb - alone the next bit free - and its width: --width's, or the
 * row's own where it was a range already, or one bit.
 */
int
define_range(
    kit::DProgram&            _program,
    kit::command              _command,
    const DDefinitionOptions& _options,
    const DSheet&             _sheet,
    int                       _parent,
    DRow&                     _row
)
{
    const bool was = (_row.def == DDefKind::range);
    DI64       at  = 0;

    _row.def = DDefKind::range;

    // its bits
    if (given(_command,
              "--bits"))
    {
        // a --bits that is no RANGE
        if (!read_range(_options.bits,
                        _row.lsb,
                        _row.width))
        {
            return _program.usage_error(_command,
                                        "--bits: '" + _options.bits + "' is "
                                        "not a range of bits, such as 4..7");
        }

        return range_width(_program,
                           _command,
                           _options,
                           _sheet,
                           _row);
    }

    // a --lsb that is no bit
    if ( (_options.lsb != NEXT) &&
         ( (!read_number(_options.lsb,
                         at)) ||
           (at < 0) ) )
    {
        return _program.usage_error(_command,
                                    "--lsb: '" + _options.lsb + "' is not a "
                                    "bit");
    }

    _row.lsb   = (_options.lsb == NEXT) ? place_bit(_sheet,
                                                    _parent)
                                        : static_cast<int>(at);
    _row.width = was ? _row.width : 1;

    return range_width(_program,
                       _command,
                       _options,
                       _sheet,
                       _row);
}

/*
value_parts
  --number, --encoding and --bias, a value's parts: each given read, the
rest kept; offset binary with no bias takes its field's, as the window
gives it.
*/
int
value_parts(
    kit::DProgram&            _program,
    kit::command              _command,
    const DDefinitionOptions& _options,
    const DResolution&        _resolution,
    DRow&                     _row
)
{
    // a --number that is no number
    if ( (given(_command,
                "--number")) &&
         (!read_number(_options.number,
                       _row.number)) )
    {
        return _program.usage_error(_command,
                                    "--number: '" + _options.number + "' is "
                                    "not a number");
    }

    // an --encoding it does not take
    if ( (given(_command,
                "--encoding")) &&
         (!read_enum(_options.encoding,
                     _row.enc)) )
    {
        return bad_word(_program,
                        _command,
                        "--encoding",
                        _options.encoding,
                        encoding_words());
    }

    // a --bias that is no number
    if ( (given(_command,
                "--bias")) &&
         (!read_number(_options.bias,
                       _row.bias)) )
    {
        return _program.usage_error(_command,
                                    "--bias: '" + _options.bias + "' is not "
                                    "a number");
    }

    const DResolvedRow* range = _resolution.find(_row.field);

    // offset binary's bias, where none was given
    if ( (_row.enc == DEncoding::offset_binary) &&
         (_row.bias == 0)                       &&
         (!given(_command,
                 "--bias"))                     &&
         (range != nullptr) )
    {
        _row.bias = default_bias(range->span_width);
    }

    return D_CLI_EXIT_OK;
}

/**
 * @brief Defines a value: --field, a range and not the row itself, then its
 *        parts.
 *
 * @param[in,out] _program     the program, which says a failure.
 * @param[in]     _command     the command.
 * @param[in]     _options     the options given.
 * @param[in]     _resolution  the sheet's resolution.
 * @param[in,out] _row         the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * --field, a range and not the row itself; then its parts, a new value's
 * starting from 0, unsigned.
 */
int
define_value(
    kit::DProgram&            _program,
    kit::command              _command,
    const DDefinitionOptions& _options,
    const DResolution&        _resolution,
    DRow&                     _row
)
{
    const int field = row_named(_program,
                                _command,
                                _resolution,
                                _options.field,
                                "--field");

    // the --in names no row
    if (field == 0)
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolvedRow* range = _resolution.find(field);

    // the field is not a range, or is the value itself
    if ( (range == nullptr)                ||
         (range->kind != DRowKind::symbol) ||
         (range->def != DDefKind::range)   ||
         (field == _row.id) )
    {
        return _program.usage_error(_command,
                                    "--field: " + _options.field + " is not "
                                    "a range" +
                                    ((field == _row.id) ? " of its own"
                                                        : ""));
    }

    // a value anew: its number and encoding start over
    if (_row.def != DDefKind::field_value)
    {
        _row.number = 0;
        _row.enc    = DEncoding::unsigned_binary;
        _row.bias   = 0;
    }

    _row.def   = DDefKind::field_value;
    _row.field = field;

    return value_parts(_program,
                       _command,
                       _options,
                       _resolution,
                       _row);
}

/**
 * @brief Sets a macro's parts, --params and --callable: each given set, the
 *        rest kept.
 *
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in,out] _row      the row.
 *
 * --params and --callable, a macro's parts: each given set, the rest kept.
 */
void
macro_parts(
    kit::command              _command,
    const DDefinitionOptions& _options,
    DRow&                     _row
)
{
    _row.params   = given(_command,
                          "--params") ? _options.params
                                      : _row.params;
    _row.callable = given(_command,
                          "--callable") ? _options.callable
                                        : _row.callable;

    return;
}

/**
 * @brief Defines a literal, an expression or a macro.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in]     _kind     the definition chosen.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * A literal, an expression or a macro: what each is written as - the literal
 * read as the grammar writes an integer, the text from the option or its file -
 * and a macro's parts, a new macro's starting with none.
 */
int
define_text(
    kit::DProgram&            _program,
    kit::command              _command,
    const DDefinitionOptions& _options,
    DDefKind                  _kind,
    DRow&                     _row
)
{
    std::string error;
    int         status = D_CLI_EXIT_OK;
    const bool  was    = (_row.def == _kind);

    _row.def = _kind;

    // each kind's text
    switch (_kind)
    {
        case DDefKind::literal:
            return read_value(_options.value,
                              _row.literal,
                              _row.negative,
                              error)
                   ? D_CLI_EXIT_OK
                   : _program.usage_error(_command,
                                          "--value: " + error);

        case DDefKind::expression:
            return text_or_file(_program,
                                _options.expr,
                                _options.expr_file,
                                _row.expr,
                                status)
                   ? D_CLI_EXIT_OK
                   : status;

        default:
            break;
    }

    // a body that could not be read
    if (!text_or_file(_program,
                      _options.body,
                      _options.body_file,
                      _row.body,
                      status))
    {
        return status;
    }

    _row.params   = was ? _row.params : std::string();
    _row.callable = was ? _row.callable : false;
    macro_parts(_command,
                _options,
                _row);

    return D_CLI_EXIT_OK;
}

/**
 * @brief Defines the row as the options chose, with its parts; with none
 *        chosen, the parts alone, of the definition the row has.
 *
 * @param[in,out] _program     the program, which says a failure.
 * @param[in]     _command     the command.
 * @param[in]     _options     the options given.
 * @param[in]     _sheet       the sheet.
 * @param[in]     _resolution  the sheet's resolution.
 * @param[in]     _parent      the id of the row's group.
 * @param[in]     _kind        the definition chosen, as chosen_kind says it.
 * @param[in,out] _row         the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The definition the options chose, with its parts; - none chosen - the parts
 * alone, of the definition the row has.
 */
int
define(
    kit::DProgram&            _program,
    kit::command              _command,
    const DDefinitionOptions& _options,
    const DSheet&             _sheet,
    const DResolution&        _resolution,
    int                       _parent,
    int                       _kind,
    DRow&                     _row
)
{
    // each definition
    switch (_kind)
    {
        case 0:
            return define_bit(_program,
                              _command,
                              _options,
                              _sheet,
                              _parent,
                              _row);
        case 1:
            return define_range(_program,
                                _command,
                                _options,
                                _sheet,
                                _parent,
                                _row);
        case 2:
            return define_value(_program,
                                _command,
                                _options,
                                _resolution,
                                _row);
        case 3:
        case 4:
        case 5:
            return define_text(_program,
                               _command,
                               _options,
                               static_cast<DDefKind>(_kind),
                               _row);
        default:
            break;
    }

    // the parts of the row's own definition
    switch (_row.def)
    {
        case DDefKind::range:
            return range_width(_program,
                               _command,
                               _options,
                               _sheet,
                               _row);
        case DDefKind::field_value:
            return value_parts(_program,
                               _command,
                               _options,
                               _resolution,
                               _row);
        case DDefKind::macro:
            macro_parts(_command,
                        _options,
                        _row);
            break;
        default:
            break;
    }

    return D_CLI_EXIT_OK;
}

//------------------------------------------------------------------------------
// what else a row says
//------------------------------------------------------------------------------

/**
 * @brief Reads --colour: #RRGGBB, #RRGGBBAA; auto, a colour of the scheme's; or
 *        none, no fill.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _colour   the word given.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * --colour: #RRGGBB, #RRGGBBAA; auto, a colour of the scheme's; or none, no
 * fill.
 */
int
row_colour(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _colour,
    DRow&              _row
)
{
    // automatic, or no fill
    if ( (_colour == "auto") ||
         (_colour == "none") )
    {
        _row.colour      = 0;
        _row.transparent = (_colour == "none");

        return D_CLI_EXIT_OK;
    }

    DRgba read = 0;

    // not #RRGGBB or #RRGGBBAA
    if ( (_colour.empty())   ||
         (_colour[0] != '#') ||
         (!parse_rgba(_colour,
                      read)) )
    {
        return _program.usage_error(_command,
                                    "--colour: '" + _colour + "' is not "
                                    "#RRGGBB, #RRGGBBAA, auto or none");
    }

    _row.colour      = read;
    _row.transparent = false;

    return D_CLI_EXIT_OK;
}

/**
 * @brief Sets --emit, and a group's or a range's own: --isolate,
 *        --name-children and --exclusive.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. They are refused for a
 *         row that holds no rows.
 *
 * --emit, and a group's or a range's own: --isolate, --name-children and
 * --exclusive, refused for a row that holds no rows.
 */
int
row_switches(
    kit::DProgram&     _program,
    kit::command       _command,
    const DRowOptions& _options,
    DRow&              _row
)
{
    _row.emit = given(_command,
                      "--emit") ? _options.emit : _row.emit;

    // each of a group's switches
    for (const char* const each : { "--isolate", "--name-children",
                                    "--exclusive" })
    {
        // given to a row that holds none
        if ( (given(_command,
                    each)) &&
             (!can_contain(_row)) )
        {
            return _program.usage_error(_command,
                                        std::string(each) + " is a group's "
                                        "or a range's, and " + _row.name +
                                        " holds no rows");
        }
    }

    _row.isolate       = given(_command,
                               "--isolate") ? _options.isolate
                                            : _row.isolate;
    _row.name_children = given(_command,
                               "--name-children")
                         ? _options.name_children
                         : _row.name_children;
    _row.exclusive     = given(_command,
                               "--exclusive") ? _options.exclusive
                                              : _row.exclusive;

    return D_CLI_EXIT_OK;
}

/**
 * @brief Sets how a symbol's value is written: --radix, --int-suffix and
 *        --digits.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. They are refused for a
 *         group, which has none.
 *
 * --radix, --int-suffix and --digits: how a symbol's value is written, refused
 * for a group, which has none.
 */
int
row_form(
    kit::DProgram&     _program,
    kit::command       _command,
    const DRowOptions& _options,
    DRow&              _row
)
{
    DI64 digits = _row.digits;

    // each of a symbol's forms
    for (const char* const each : { "--radix", "--int-suffix", "--digits" })
    {
        // given to a group
        if ( (given(_command,
                    each)) &&
             (_row.kind == DRowKind::group) )
        {
            return _program.usage_error(_command,
                                        std::string(each) + ": " +
                                        _row.name + " is a group, which has "
                                        "no value to write");
        }
    }

    // a --radix it does not take
    if ( (given(_command,
                "--radix")) &&
         (!read_enum(_options.radix_word,
                     _row.fmt)) )
    {
        return bad_word(_program,
                        _command,
                        "--radix",
                        _options.radix_word,
                        radix_words());
    }

    // an --int-suffix it does not take
    if ( (given(_command,
                "--int-suffix")) &&
         (!read_enum(_options.suffix_word,
                     _row.suf)) )
    {
        return bad_word(_program,
                        _command,
                        "--int-suffix",
                        _options.suffix_word,
                        suffix_words());
    }

    // a --digits that is no count from 0 to 64
    if ( (given(_command,
                "--digits")) &&
         ( (!read_number(_options.digits,
                         digits)) ||
           (digits < 0)           ||
           (digits > 64) ) )
    {
        return _program.usage_error(_command,
                                    "--digits: '" + _options.digits + "' is "
                                    "not a count of digits from 0 to 64");
    }

    _row.digits = static_cast<int>(digits);

    return D_CLI_EXIT_OK;
}

/**
 * @brief Sets every option given of what a row says besides its definition; the
 *        rest left as the row has them.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _options  the options given.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * Every option given of what a row says besides its definition; the rest left
 * as the row has them.
 */
int
apply_row_options(
    kit::DProgram&     _program,
    kit::command       _command,
    const DRowOptions& _options,
    DRow&              _row
)
{
    _row.note       = given(_command,
                            "--note") ? _options.note : _row.note;
    _row.short_name = given(_command,
                            "--short") ? _options.short_name
                                       : _row.short_name;
    _row.prefix     = given(_command,
                            "--prefix") ? _options.prefix
                                        : _row.prefix;
    _row.suffix     = given(_command,
                            "--suffix") ? _options.suffix
                                        : _row.suffix;

    const int status = given(_command,
                             "--colour")
                       ? row_colour(_program,
                                    _command,
                                    _options.colour,
                                    _row)
                       : D_CLI_EXIT_OK;

    // an option refused
    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    const int switched = row_switches(_program,
                                      _command,
                                      _options,
                                      _row);

    return (switched != D_CLI_EXIT_OK)
           ? switched
           : row_form(_program,
                      _command,
                      _options,
                      _row);
}

//------------------------------------------------------------------------------
// add
//------------------------------------------------------------------------------

// DAddRequest
//   struct: what `add` was asked: the sheet, the row's name, its one
// definition, where it goes, and the rest of what a row may say.
struct DAddRequest
{
    std::string        sheet;
    std::string        name;
    DDefinitionOptions def;
    std::string        in;
    DRowOptions        rest;
    DDestination       where;
};

/**
 * @brief Reads --in: a group or a range, by name.
 *
 * @param[in,out] _program     the program, which says a failure.
 * @param[in]     _command     the command.
 * @param[in]     _in          the name given; empty for none.
 * @param[in]     _source      the sheet.
 * @param[in]     _resolution  the sheet's resolution.
 * @param[out]    _parent      receives its id; 0, the sheet's own rows, without
 *                             it.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * --in: a group or a range, by name; the sheet's own rows, 0, without it.
 */
int
add_parent(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _in,
    const DSource&     _source,
    const DResolution& _resolution,
    int&               _parent
)
{
    _parent = 0;

    // no --in: the sheet's own rows
    if (!given(_command,
               "--in"))
    {
        return D_CLI_EXIT_OK;
    }

    _parent = row_named(_program,
                        _command,
                        _resolution,
                        _in,
                        "--in");

    const DRow* holder = (_parent != 0) ? find_row(_source.doc,
                                                   _parent)
                                       : nullptr;

    // the --in names no row
    if (_parent == 0)
    {
        return D_CLI_EXIT_TROUBLE;
    }

    return ( (holder != nullptr) &&
             (can_contain(*holder)) )
           ? D_CLI_EXIT_OK
           : _program.usage_error(_command,
                                  "--in: " + _in + " holds no rows: name a "
                                  "group or a range");
}

/**
 * @brief Keeps a row tried in a copy: refused as the window refuses it, or the
 *        copy kept and stored, the row said with the bits it took.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in,out] _source   the sheet read, and where it came from.
 * @param[in]     _where    where the sheet is written.
 * @param[in,out] _tried    the trial.
 * @param[in]     _done     what was done, as said.
 * @param[in]     _before   the sheet's resolution before.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * A row tried in a copy: refused as the window refuses it, or the copy kept and
 * stored, the row said with the bits it took.
 */
int
keep_trial(
    kit::DProgram&      _program,
    kit::command        _command,
    DSource&            _source,
    const DDestination& _where,
    DTrial&             _tried,
    const std::string&  _done,
    const DResolution&  _before
)
{
    // refused as the window refuses it
    if (!_tried.refused.empty())
    {
        _program.report(kit::DSeverity::error,
                        _tried.refused);

        return D_CLI_EXIT_TROUBLE;
    }

    const DResolvedRow* now   = _tried.named.find(_tried.added);
    const DRow*         made  = find_row(_tried.result,
                                         _tried.added);
    const bool          span  = ( (now != nullptr)     &&
                                  (made != nullptr)    &&
                                  (now->span_lsb >= 0) &&
                                  (made->def != DDefKind::field_value) );
    const std::string   where = span ? ", at " +
                                       runs_text(DWide::run(now->span_lsb,
                                                            now->span_width),
                                                 4)
                                     : std::string();
    const std::string   name  = (now != nullptr) ? shown_name(*now)
                                                 : std::string();

    _source.doc = std::move(_tried.result);

    return store(_program,
                 _command,
                 _source,
                 _where,
                 name + " " + _done + where,
                 _before);
}

/**
 * @brief Runs `add`: one definition, a place to put it, the rest of what it
 *        says, and the row tried in a copy of the sheet.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * One definition, a place to put it, the rest of what it says, and the row
 * tried in a copy of the sheet.
 */
int
run_add(
    kit::DProgram&     _program,
    kit::command       _command,
    const DAddRequest& _request
)
{
    const int kind = chosen_kind(_command);

    // not one definition
    if ( (kind < 0) ||
         (kind == KIND_COUNT) )
    {
        return _program.usage_error(_command,
                                    std::string("give one definition: ") +
                                    ONE_DEFINITION + ", or --group");
    }

    DSource read;

    // the sheet could not be read
    if (!read_source(_program,
                     _request.sheet,
                     read))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution before = resolve(read.doc);
    int               parent = 0;
    int               status = add_parent(_program,
                                          _command,
                                          _request.in,
                                          read,
                                          before,
                                          parent);
    DRow              made;

    // a group has no parts: none fits it as none fits a bit
    made.name          = _request.name;
    made.kind          = (kind == GROUP) ? DRowKind::group : DRowKind::symbol;
    made.name_children = (kind == 1);
    status             = (status == D_CLI_EXIT_OK)
                         ? parts_fit(_program,
                                     _command,
                                     (kind == GROUP)
                                         ? DDefKind::bit
                                         : static_cast<DDefKind>(kind),
                                     true,
                                     _request.name)
                         : status;
    status             = ( (status == D_CLI_EXIT_OK) &&
                           (kind != GROUP) )
                         ? define(_program,
                                  _command,
                                  _request.def,
                                  read.doc,
                                  before,
                                  parent,
                                  kind,
                                  made)
                         : status;
    status             = (status == D_CLI_EXIT_OK)
                         ? apply_row_options(_program,
                                             _command,
                                             _request.rest,
                                             made)
                         : status;

    // a row option refused
    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    DTrial tried = try_insert(read.doc,
                              parent,
                              -1,
                              made);

    return keep_trial(_program,
                      _command,
                      read,
                      _request.where,
                      tried,
                      "added",
                      before);
}

//------------------------------------------------------------------------------
// change
//------------------------------------------------------------------------------

// DChangeRequest
//   struct: what `change` was asked: the sheet, the row, a definition or
// its parts, and the rest of what a row may say.
struct DChangeRequest
{
    std::string        sheet;
    std::string        row;
    DDefinitionOptions def;
    DRowOptions        rest;
    DDestination       where;
};

/**
 * @brief Whether the options give a change at all.
 *
 * @param[in] _command  the command.
 * @param[in] _kind     the definition chosen; negative for none.
 * @return `true` for a definition, a part of one, or anything else a row says.
 */
bool
anything_given(
    kit::command _command,
    int          _kind
)
{
    bool found = (_kind >= 0);

    // each definition's part
    for (const DPart& each : PARTS)
    {
        found = ( (found) ||
                  (given(_command,
                         each.option)) );
    }

    // each of a row's options
    for (const char* const each : ROW_OPTIONS)
    {
        found = ( (found) ||
                  (given(_command,
                         each)) );
    }

    return found;
}

/**
 * @brief Changes a row's definition: a symbol takes the definition given, or
 *        the parts of its own; a group has none to change.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @param[in,out] _source   the sheet read, and where it came from.
 * @param[in]     _before   the sheet's resolution before.
 * @param[in]     _kind     the definition chosen.
 * @param[in,out] _row      the row.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * A group has none to change; a symbol takes the definition given, or the parts
 * of its own.
 */
int
change_definition(
    kit::DProgram&        _program,
    kit::command          _command,
    const DChangeRequest& _request,
    DSource&              _source,
    const DResolution&    _before,
    int                   _kind,
    DRow&                 _row
)
{
    const DRow* const parent = parent_of(_source.doc,
                                         _row.id);
    bool              parts  = false;

    // a part of a definition given?
    for (const DPart& each : PARTS)
    {
        parts = ( (parts) ||
                  (given(_command,
                         each.option)) );
    }

    // a group has no definition
    if (_row.kind == DRowKind::group)
    {
        return ( (_kind < 0) &&
                 (!parts) )
               ? D_CLI_EXIT_OK
               : _program.usage_error(_command,
                                      _row.name + " is a group: it has no "
                                      "definition");
    }

    const int status = parts_fit(_program,
                                 _command,
                                 (_kind >= 0) ? static_cast<DDefKind>(_kind)
                                              : _row.def,
                                 (_kind >= 0),
                                 _request.row);

    return (status != D_CLI_EXIT_OK)
           ? status
           : define(_program,
                    _command,
                    _request.def,
                    _source.doc,
                    _before,
                    (parent != nullptr) ? parent->id : 0,
                    _kind,
                    _row);
}

/**
 * @brief Runs `change`: the row found, its fields changed in a copy of it, and
 *        the copy tried in its place.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The row found, its fields changed in a copy of it, and the copy tried in
 * place of the row - refused as the window refuses a name it cannot take.
 */
int
run_change(
    kit::DProgram&        _program,
    kit::command          _command,
    const DChangeRequest& _request
)
{
    const int kind = chosen_kind(_command);

    // more than one definition, or nothing to change
    if ( (kind == KIND_COUNT) ||
         (!anything_given(_command,
                          kind)) )
    {
        return _program.usage_error(_command,
                                    (kind == KIND_COUNT)
                                        ? std::string("give one definition "
                                                      "at most: ") +
                                          ONE_DEFINITION
                                        : std::string("say what to change: "
                                                      "a definition, a part "
                                                      "of one, --note, "
                                                      "--colour ..."));
    }

    DSource read;

    // the sheet could not be read
    if (!read_source(_program,
                     _request.sheet,
                     read))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution before = resolve(read.doc);
    const int         id     = row_named(_program,
                                         _command,
                                         before,
                                         _request.row,
                                         std::string());

    // the ROW names no row
    if (id == 0)
    {
        return D_CLI_EXIT_TROUBLE;
    }

    DRow changed = *find_row(read.doc,
                             id);
    int  status  = change_definition(_program,
                                     _command,
                                     _request,
                                     read,
                                     before,
                                     kind,
                                     changed);

    status = (status == D_CLI_EXIT_OK)
             ? apply_row_options(_program,
                                 _command,
                                 _request.rest,
                                 changed)
             : status;

    // a change refused
    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    DTrial tried = try_change(read.doc,
                              id,
                              changed);

    return keep_trial(_program,
                      _command,
                      read,
                      _request.where,
                      tried,
                      "changed",
                      before);
}

//------------------------------------------------------------------------------
// the commands' options
//------------------------------------------------------------------------------

/**
 * @brief Adds a bit's and a range's options.
 *
 * @param[in]     _command  the command.
 * @param[in,out] _options  the options they are bound to.
 * @param[in]     _adding   whether the command adds a row, rather than changing
 *                          one.
 *
 * A bit's and a range's options; a change keeps what a range already is.
 */
void
add_place_options(
    kit::command        _command,
    DDefinitionOptions& _options,
    bool                _adding
)
{
    _command.add_flag("--bit{next}",
                      _options.bit,
                      "a bit: bit N, or the next free")
            .type_name("N")
            .group(DEFINITIONS);
    _command.add_option("--bits",
                        _options.bits,
                        "a range: 4..7, 7..4, or one bit")
            .type_name("RANGE")
            .group(DEFINITIONS);
    _command.add_flag("--lsb{next}",
                      _options.lsb,
                      "a range from bit N, or the next free")
            .type_name("N")
            .group(DEFINITIONS);
    _command.add_option("--width",
                        _options.width,
                        _adding ? "the range's width, with --lsb"
                                : "a range's width, with --lsb or alone; "
                                  "a range made with --lsb keeps its own")
            .type_name("N")
            .default_str(_adding ? "1" : "")
            .group(DEFINITIONS);

    return;
}

/**
 * @brief Adds a value's options.
 *
 * @param[in]     _command  the command.
 * @param[in,out] _options  the options they are bound to.
 * @param[in]     _adding   whether the command adds a row, rather than changing
 *                          one.
 *
 * A value's options; a change keeps what a value already is.
 */
void
add_value_options(
    kit::command        _command,
    DDefinitionOptions& _options,
    bool                _adding
)
{
    _command.add_option("--field",
                        _options.field,
                        "a value in the range ROW")
            .type_name("ROW")
            .group(DEFINITIONS);
    _command.add_option("--number",
                        _options.number,
                        _adding ? "the value's number"
                                : "a value's number, with --field or alone")
            .type_name("N")
            .default_str(_adding ? "0" : "")
            .group(DEFINITIONS);
    _command.add_option("--encoding",
                        _options.encoding,
                        "how the number is held: " +
                        word_list(encoding_words()))
            .type_name("ENCODING")
            .default_str(_adding ? "unsigned" : "")
            .group(DEFINITIONS);
    _command.add_option("--bias",
                        _options.bias,
                        "offset binary's bias")
            .type_name("N")
            .default_str("half the field's range")
            .group(DEFINITIONS);

    return;
}

/**
 * @brief Adds a literal's, an expression's and a macro's options.
 *
 * @param[in]     _command  the command.
 * @param[in,out] _options  the options they are bound to.
 * @param[in]     _adding   whether the command adds a row, rather than changing
 *                          one.
 *
 * A literal's, an expression's and a macro's options; add's group.
 */
void
add_text_options(
    kit::command        _command,
    DDefinitionOptions& _options,
    bool                _adding
)
{
    _command.add_option("--value",
                        _options.value,
                        "a literal")
            .type_name("N")
            .group(DEFINITIONS);
    _command.add_option("--expr",
                        _options.expr,
                        "an expression over the sheet's symbols")
            .type_name("TEXT")
            .group(DEFINITIONS);
    _command.add_option("--expr-file",
                        _options.expr_file,
                        "the expression, read from FILE")
            .type_name("FILE")
            .group(DEFINITIONS);
    _command.add_option("--body",
                        _options.body,
                        "a macro's body")
            .type_name("TEXT")
            .group(DEFINITIONS);
    _command.add_option("--body-file",
                        _options.body_file,
                        "the body, read from FILE")
            .type_name("FILE")
            .group(DEFINITIONS);
    _command.add_option("--params",
                        _options.params,
                        "the macro's parameters: \"x, v\"")
            .type_name("TEXT")
            .group(DEFINITIONS);
    _command.add_flag("--callable,!--no-callable",
                      _options.callable,
                      "a function-like macro, even with no parameters; or "
                      "not")
            .group(DEFINITIONS);

    // add: its --group too
    if (_adding)
    {
        _command.add_flag("--group",
                          _options.group,
                          "a group")
                .group(DEFINITIONS);
    }

    return;
}

/**
 * @brief Adds what a row says besides its definition: its texts, colour and
 *        switches, and how its literal is written.
 *
 * @param[in]     _command  the command.
 * @param[in,out] _options  the options they are bound to.
 *
 * What a row says besides its definition: its texts, colour and switches, and
 * how its literal is written.
 */
void
add_row_options(
    kit::command _command,
    DRowOptions& _options
)
{
    _command.add_option("--note",
                        _options.note,
                        "its brief, in the header")
            .type_name("TEXT");
    _command.add_option("--short",
                        _options.short_name,
                        "the abbreviation the grid may show")
            .type_name("TEXT");
    _command.add_option("--prefix",
                        _options.prefix,
                        "what its name, and its rows', begin with")
            .type_name("TEXT");
    _command.add_option("--suffix",
                        _options.suffix,
                        "what its name, and its rows', end with")
            .type_name("TEXT");
    _command.add_option("--colour",
                        _options.colour,
                        "its colour: #RRGGBB, #RRGGBBAA, auto or none")
            .type_name("COLOUR");
    _command.add_flag("--emit,!--no-emit",
                      _options.emit,
                      "put it in the header, or keep it out");
    _command.add_flag("--isolate,!--no-isolate",
                      _options.isolate,
                      "a group's or a range's: ignore the affixes of the "
                      "groups around it, or not");
    _command.add_flag("--name-children,!--no-name-children",
                      _options.name_children,
                      "a group's or a range's: begin its rows' names with "
                      "its own, or not");
    _command.add_flag("--exclusive,!--no-exclusive",
                      _options.exclusive,
                      "a group's or a range's: warn when its rows' bits "
                      "overlap, or not");
    _command.add_option("--radix",
                        _options.radix_word,
                        "how its literal is written: " +
                        word_list(radix_words()))
            .type_name("RADIX");
    _command.add_option("--int-suffix",
                        _options.suffix_word,
                        "its literal's suffix: " + word_list(suffix_words()))
            .type_name("SUFFIX");
    _command.add_option("--digits",
                        _options.digits,
                        "the fewest digits its literal is written with")
            .type_name("N");

    return;
}

//------------------------------------------------------------------------------
// the commands
//------------------------------------------------------------------------------

/**
 * @brief Defines `new`: a sheet as File > New makes one.
 *
 * @param[in,out] _program  the program.
 *
 * new: a sheet as File > New makes one.
 */
void
define_new(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DNewRequest>();
    kit::command made    = _program.add_command(
        "new",
        "write a new sheet, as File > New makes one",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_new(_p,
                           _c,
                           *request);
        });

    made.group(changing);
    made.add_option("--title",
                    request->title,
                    "its title")
        .type_name("TEXT")
        .default_str("untitled");
    made.add_option("--width",
                    request->width,
                    "its width, in bits")
        .type_name("N")
        .default_str("32");
    made.add_option("--prefix",
                    request->prefix,
                    "what every macro name begins with")
        .type_name("TEXT");
    made.add_option("--suffix",
                    request->suffix,
                    "what every macro name ends with")
        .type_name("TEXT");
    made.add_option("--to",
                    request->to,
                    "its shape: sheet or bitfield")
        .type_name("SHAPE")
        .default_str("sheet");
    made.add_option("-o,--out",
                    request->out,
                    "write it to FILE")
        .type_name("FILE")
        .default_str("standard output");

    return;
}

/**
 * @brief Defines `import`: a sheet from C headers.
 *
 * @param[in,out] _program  the program.
 *
 * import: a sheet from C headers.
 */
void
define_import(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DImportRequest>();
    kit::command made    = _program.add_command(
        "import",
        "make a sheet from C: each #define a row, read as the preprocessor "
        "reads it",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_import(_p,
                              _c,
                              *request);
        });

    made.group(changing);
    made.add_option("FILE",
                    request->files,
                    "the headers, - for standard input; the first makes the "
                    "sheet, and each after it is merged in")
        .required();
    made.add_option("--level",
                    request->level,
                    "the language level to read them at")
        .type_name("LEVEL")
        .default_str("c99");
    made.add_option("--model",
                    request->model,
                    "the data model: " + word_list(MODELS))
        .type_name("MODEL")
        .default_str("this machine's");
    made.add_option("--title",
                    request->title,
                    "the sheet's title")
        .type_name("TEXT")
        .default_str("imported");
    made.add_option("--file-name",
                    request->file_name,
                    "the header the sheet writes")
        .type_name("NAME")
        .default_str("TITLE.h");
    made.add_option("--to",
                    request->to,
                    "its shape: sheet or bitfield")
        .type_name("SHAPE")
        .default_str("sheet");
    made.add_option("-o,--out",
                    request->out,
                    "write it to FILE")
        .type_name("FILE")
        .default_str("standard output");

    return;
}

/**
 * @brief Defines `add`: a row by a bitfield's keys.
 *
 * @param[in,out] _program  the program.
 *
 * add: a row by a bitfield's keys.
 */
void
define_add(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DAddRequest>();
    kit::command made    = _program.add_command(
        "add",
        "add a row, defined as a bitfield's row is",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_add(_p,
                           _c,
                           *request);
        });

    made.group(changing);
    add_sheet(_program,
              made,
              request->where,
              request->sheet);
    made.add_option("NAME",
                    request->name,
                    "its own name, without the affixes around it")
        .required();
    add_place_options(made,
                      request->def,
                      true);
    add_value_options(made,
                      request->def,
                      true);
    add_text_options(made,
                     request->def,
                     true);
    made.add_option("--in",
                    request->in,
                    "the group or range it goes in, last")
        .type_name("ROW")
        .default_str("the sheet's own rows");
    add_row_options(made,
                    request->rest);
    add_destination(_program,
                    made,
                    request->where);

    return;
}

/**
 * @brief Defines `change`: a row's definition, or anything else it says.
 *
 * @param[in,out] _program  the program.
 *
 * change: a row's definition, or anything else it says.
 */
void
define_change(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DChangeRequest>();
    kit::command made    = _program.add_command(
        "change",
        "change a row: its definition, or anything else the inspector shows",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_change(_p,
                              _c,
                              *request);
        });

    made.group(changing);
    add_sheet(_program,
              made,
              request->where,
              request->sheet);
    made.add_option("ROW",
                    request->row,
                    "the row: its macro name, its own name where one row "
                    "has it, or a group's name")
        .required();
    add_place_options(made,
                      request->def,
                      false);
    add_value_options(made,
                      request->def,
                      false);
    add_text_options(made,
                     request->def,
                     false);
    add_row_options(made,
                    request->rest);
    add_destination(_program,
                    made,
                    request->where);

    return;
}

}  // anonymous namespace

/*
add_edit_commands
  new, import, add and change, in the order the grammar lists them.
*/
void
add_edit_commands(
    kit::DProgram& _program
)
{
    define_new(_program);
    define_import(_program);
    define_add(_program);
    define_change(_program);

    return;
}

}  // namespace cmd
}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
