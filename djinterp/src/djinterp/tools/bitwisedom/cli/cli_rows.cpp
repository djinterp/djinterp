/*******************************************************************************
* djinterp [cpp][tools]                                             cli_rows.cpp
*
* The commands that rearrange a sheet's rows or change the rest of it:
* duplicate, remove, rename, move, sort, set, get and op.
*   set and get take a setting by its registry name, the window's, or by its
* path in a sheet file, as --keys says - by default as the build says
* (D_CFG_BITWISEDOM_KEYS), a name where the registry has one and a path for
* the rest (ruling cli-taken 16); without --keys, as the setting
* `bitwisedom.keys` says, from the user's file, the environment or the
* command line (cli.hpp, 3).
*   Each reads its sheet, finds every row it names before it changes
* anything - a name no row has stops it, nothing written - makes the
* change with the model's own edits, the window's, and stores the sheet as
* every changing command does (cli_internal.hpp): a change that would give
* the sheet an error it does not have is refused unless forced.
*   op previews an operation as a table, its result; with --apply the sheet
* is the result, and the table is said about the work, to standard error,
* with -v or -n.
*
*
* path:      /src/djinterp/tools/bitwisedom/cli/cli_rows.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.11.25
*******************************************************************************/
#include "./cli_internal.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::find
#include <cctype>     // std::isalnum, std::tolower
#include <cstddef>    // std::size_t
#include <memory>     // std::make_shared
#include <string>     // std::string
#include <vector>     // std::vector
// bitwisedom
#include <djinterp/tools/bitwisedom/bits.hpp>      // format_hex
#include <djinterp/tools/bitwisedom/cli.hpp>       // keys_setting
#include <djinterp/tools/bitwisedom/edit.hpp>      // duplicate_rows
#include <djinterp/tools/bitwisedom/json.hpp>      // DJsonValue
#include <djinterp/tools/bitwisedom/ops.hpp>       // preview_op, apply_op_to
#include <djinterp/tools/bitwisedom/rename.hpp>    // rename_row
#include <djinterp/tools/bitwisedom/settings.hpp>  // sheet_settings,
                                                   // sheet_file_value
// djinterp
#include <djinterp/config/tools/bitwisedom/cfg_bitwisedom.h>  // D_INTERNAL_


                                                   // BITWISEDOM_KEYS

namespace bitwisedom
{
namespace cmd
{

namespace
{

// SORT_SETTING
//   constant: the setting whose words name the keys rows sort by.
const char* const SORT_SETTING = "grid.sort_by";

/**
 * @brief Every ROW operand's row, by id, each once, in the order named.
 *
 * @param[in,out] _program     the program, which says a usage error.
 * @param[in]     _command     the command.
 * @param[in]     _resolution  the sheet's resolution, which the names are
 *                             looked up in.
 * @param[in]     _names       the ROW operands.
 * @param[out]    _ids         the rows' ids.
 * @param[out]    _said        the rows' names, as a message lists them.
 * @return `true` if every operand named a row; `false`, the usage error said,
 *         at the first that names none.
 */
bool
rows_named(
    kit::DProgram&                  _program,
    kit::command                    _command,
    const DResolution&              _resolution,
    const std::vector<std::string>& _names,
    std::vector<int>&               _ids,
    std::string&                    _said
)
{
    // each ROW operand
    for (const std::string& each : _names)
    {
        const int id = row_named(_program,
                                 _command,
                                 _resolution,
                                 each,
                                 std::string());

        // it names no row
        if (id == 0)
        {
            return false;
        }

        // named twice, counted once
        if (std::find(_ids.begin(),
                      _ids.end(),
                      id) != _ids.end())
        {
            continue;
        }

        _ids.push_back(id);
        _said += (_said.empty() ? "" : ", ") +
                 shown_name(*_resolution.find(id));
    }

    return true;
}

// DRowsRequest
//   struct: what duplicate and remove were asked: the sheet and its rows.
struct DRowsRequest
{
    std::string              sheet;
    std::vector<std::string> rows;
    DDestination             where;
};

//------------------------------------------------------------------------------
// duplicate, remove
//------------------------------------------------------------------------------

/**
 * @brief Runs `duplicate`: every row found first, then each copied as the
 *        window's Duplicate copies it.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * Every row found first, then each copied as the window's Duplicate copies it:
 * just after it - a group's or a range's copy last in it - named as it is with
 * _COPY after, made unique.
 */
int
run_duplicate(
    kit::DProgram&      _program,
    kit::command        _command,
    const DRowsRequest& _request
)
{
    DSource read;

    // the sheet could not be read
    if (!read_source(_program,
                     _request.sheet,
                     read))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution before = resolve(read.doc);
    std::vector<int>  ids;
    std::string       said;

    // a ROW that names no row
    if (!rows_named(_program,
                    _command,
                    before,
                    _request.rows,
                    ids,
                    said))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const std::vector<int> copies = duplicate_rows(read.doc,
                                                   ids);
    const DResolution      after  = resolve(read.doc);
    std::string            named;

    // each copy, by its name
    for (const int each : copies)
    {
        const DResolvedRow* copy = after.find(each);

        named += (named.empty() ? "" : ", ") +
                 ((copy != nullptr) ? shown_name(*copy) : std::string("?"));
    }

    return store(_program,
                 _command,
                 read,
                 _request.where,
                 said + " duplicated as " + named,
                 before);
}

/**
 * @brief Runs `remove`: every row found first - one that is not stops it,
 *        nothing removed - then all of them, and everything in them.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * Every row found first - one that is not stops it, nothing removed - then all
 * of them, and everything in them.
 */
int
run_remove(
    kit::DProgram&      _program,
    kit::command        _command,
    const DRowsRequest& _request
)
{
    DSource read;

    // the sheet could not be read
    if (!read_source(_program,
                     _request.sheet,
                     read))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution before = resolve(read.doc);
    std::vector<int>  ids;
    std::string       said;

    // a ROW that names no row
    if (!rows_named(_program,
                    _command,
                    before,
                    _request.rows,
                    ids,
                    said))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    (void)remove_rows(read.doc,
                      ids);

    return store(_program,
                 _command,
                 read,
                 _request.where,
                 said + " removed",
                 before);
}

//------------------------------------------------------------------------------
// rename
//------------------------------------------------------------------------------

// DRenameRequest
//   struct: what `rename` was asked.
struct DRenameRequest
{
    std::string  sheet;
    std::string  row;
    std::string  name;
    DDestination where;
};

/**
 * @brief Runs `rename`: the model's rename, which rewrites every reference, or
 *        says why not.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The model's rename, which rewrites every reference, or says why not.
 */
int
run_rename(
    kit::DProgram&        _program,
    kit::command          _command,
    const DRenameRequest& _request
)
{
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

    const std::string old_name = shown_name(*before.find(id));
    const DRenamed    done     = rename_row(read.doc,
                                            id,
                                            _request.name);

    // the rename was refused: said
    if (!done.ok)
    {
        _program.report(kit::DSeverity::error,
                        done.error);

        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution   after = resolve(read.doc);
    const DResolvedRow* now   = after.find(id);

    return store(_program,
                 _command,
                 read,
                 _request.where,
                 old_name + " renamed " +
                 ((now != nullptr) ? shown_name(*now) : _request.name) +
                 "; " + plural(done.references,
                               "reference") +
                 " rewritten",
                 before);
}

//------------------------------------------------------------------------------
// move
//------------------------------------------------------------------------------

// DMoveRequest
//   struct: what `move` was asked: the row, and where - one of the five.
struct DMoveRequest
{
    std::string  sheet;
    std::string  row;
    bool         up   = false;
    bool         down = false;
    std::string  before;
    std::string  after;
    std::string  into;
    DDestination where;
};

/**
 * @brief A row's group, and its place among the group's rows.
 *
 * @param[in,out] _sheet   the sheet.
 * @param[in]     _id      the row's id.
 * @param[out]    _parent  its group's id.
 * @param[out]    _index   its place among the group's rows, from 0.
 * @return `true` if the row was found under a group.
 */
bool
place_in(
    DSheet& _sheet,
    int     _id,
    int&    _parent,
    int&    _index
)
{
    const DRow* parent = parent_of(_sheet,
                                   _id);

    // the row, among its group's
    for (std::size_t i = 0;
         ( (parent != nullptr) &&
           (i < parent->children.size()) );
         ++i)
    {
        // found
        if (parent->children[i].id == _id)
        {
            _parent = parent->id;
            _index  = static_cast<int>(i);

            return true;
        }
    }

    return false;
}

/**
 * @brief Moves a row before or after another, among its group's rows, or last
 *        in a group, as the window's tree drops a row.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @param[in]     _before   the sheet's resolution.
 * @param[in]     _id       the row's id.
 * @param[in,out] _sheet    the sheet.
 * @return where it went, as a note says it; "" - the error said - when it
 *         cannot go there.
 *
 * Before or after another row, among its group's rows, or last in a group: as
 * the window's tree drops a row. Returns where it went, as a note says it; "" -
 * the error said - when it could not go there.
 */
std::string
move_beside(
    kit::DProgram&      _program,
    kit::command        _command,
    const DMoveRequest& _request,
    const DResolution&  _before,
    int                 _id,
    DSheet&             _sheet
)
{
    const bool         into   = (!_request.into.empty());
    const bool         after  = (!_request.after.empty());
    const std::string& other  = into ? _request.into
                              : after ? _request.after
                                      : _request.before;
    const int          target = row_named(_program,
                                          _command,
                                          _before,
                                          other,
                                          into ? "--into"
                                          : after ? "--after"
                                                  : "--before");
    int                parent = target;
    int                index  = -1;

    // no row to go beside, and no group: nowhere to go
    if (target == 0)
    {
        return std::string();
    }

    // beside a row: in its group, before or after it
    if ( (!into) &&
         (place_in(_sheet,
                   target,
                   parent,
                   index)) )
    {
        index += after ? 1 : 0;
    }

    // it cannot go there: said
    if (!move_row(_sheet,
                  _id,
                  parent,
                  index))
    {
        _program.report(kit::DSeverity::error,
                        shown_name(*_before.find(_id)) + " cannot go there: " +
                        (into ? other + " holds no rows, or is it or in it"
                              : std::string("not beside itself, nor in "
                                            "itself")));

        return std::string();
    }

    return std::string(into ? "into " : after ? "after " : "before ") +
           other;
}

/**
 * @brief Runs `move`: one step up or down among its group's rows, or beside
 *        another row, or into a group.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * One step up or down among its group's rows, or beside another row, or into a
 * group.
 */
int
run_move(
    kit::DProgram&      _program,
    kit::command        _command,
    const DMoveRequest& _request
)
{
    const int asked = (_request.up ? 1 : 0) + (_request.down ? 1 : 0) +
                      (_request.before.empty() ? 0 : 1) +
                      (_request.after.empty() ? 0 : 1) +
                      (_request.into.empty() ? 0 : 1);
    DSource   read;

    // not exactly one of the ways
    if (asked != 1)
    {
        return _program.usage_error(_command,
                                    "say where, once: --up, --down, "
                                    "--before, --after or --into");
    }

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
    const bool        step   = ( (_request.up) ||
                                 (_request.down) );

    // the ROW names no row
    if (id == 0)
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const std::string name  = shown_name(*before.find(id));
    const bool        moved = ( (step) &&
                                (move_by(read.doc,
                                         id,
                                         _request.up ? -1 : 1)) );
    const std::string where = step ? (_request.up ? "up" : "down")
                                   : move_beside(_program,
                                                 _command,
                                                 _request,
                                                 before,
                                                 id,
                                                 read.doc);

    // a step that moved nothing: said
    if ( (step) &&
         (!moved) )
    {
        _program.report(kit::DSeverity::error,
                        name + " is already " +
                        (_request.up ? "first" : "last") +
                        " among its group's rows");
    }

    return ( ( (step) &&
               (!moved) ) ||
             (where.empty()) )
           ? D_CLI_EXIT_TROUBLE
           : store(_program,
                   _command,
                   read,
                   _request.where,
                   name + " moved " + where,
                   before);
}

//------------------------------------------------------------------------------
// sort
//------------------------------------------------------------------------------

// DSortRequest
//   struct: what `sort` was asked.
struct DSortRequest
{
    std::string  sheet;
    std::string  key;
    bool         descending = false;
    DDestination where;
};

/**
 * @brief Lists the keys rows sort by, as the setting names them, less the
 *        sheet's own order.
 *
 * @return the words.
 *
 * The keys rows sort by, as the setting names them, less the sheet's own order,
 * which is no sort.
 */
std::vector<std::string>
sort_words()
{
    const DSheetSetting*     setting = find_sheet_setting(SORT_SETTING);
    std::vector<std::string> out;

    // each sort key's word, the sheet's own order left out
    for (std::size_t i = 1;
         ( (setting != nullptr) &&
           (i < setting->words.size()) );
         ++i)
    {
        out.push_back(setting->words[i]);
    }

    return out;
}

/**
 * @brief Runs `sort`: the key given, or the order the window shows the rows in,
 *        and the model's sort_rows.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The key given - or, without one, the order the window shows the rows in, and
 * its way round - and the model's sort_rows.
 */
int
run_sort(
    kit::DProgram&      _program,
    kit::command        _command,
    const DSortRequest& _request
)
{
    const std::vector<std::string> words = sort_words();
    const int chosen = _request.key.empty() ? -1
                                            : choice_of(_request.key,
                                                        words);
    DSource read;

    // a KEY it does not take
    if ( (!_request.key.empty()) &&
         (chosen < 0) )
    {
        return bad_word(_program,
                        _command,
                        "KEY",
                        _request.key,
                        words);
    }

    // the sheet could not be read
    if (!read_source(_program,
                     _request.sheet,
                     read))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DSortKey key  = (chosen >= 0) ? static_cast<DSortKey>(chosen + 1)
                                        : read.doc.grid.sort_by;
    const bool     down = (chosen >= 0)
                          ? _request.descending
                          : ( (_request.descending) ||
                              (read.doc.grid.sort_descending) );

    // the sheet's own order is no sort
    if (key == DSortKey::sheet)
    {
        return _program.usage_error(_command,
                                    "the sheet shows its rows in its own "
                                    "order: name a KEY (" +
                                    word_list(words) + ")");
    }

    const DResolution before = resolve(read.doc);
    const int         groups = sort_rows(read.doc,
                                         key,
                                         down);

    const std::string& by = words[static_cast<std::size_t>(key) - 1u];

    return store(_program,
                 _command,
                 read,
                 _request.where,
                 "rows sorted by " + by +
                 (down ? ", descending" : "") +
                 ((groups == 0) ? " - they were in that order already"
                                : ""),
                 before);
}

//------------------------------------------------------------------------------
// set, get
//------------------------------------------------------------------------------

/**
 * @brief Lists the words of --keys, in the order of D_CFG_BITWISEDOM_KEYS_*: a
 *        registry name, a sheet file's path, or either.
 *
 * @return the words.
 *
 * function: the words of --keys, in the order of D_CFG_BITWISEDOM_KEYS_*: a
 * registry name, a sheet file's path, or either.
 */
const std::vector<std::string>&
keys_words()
{
    static const std::vector<std::string> words = { "names", "paths", "both" };

    return words;
}

// DSetRequest
//   struct: what `set` was asked: the sheet, the settings, what a KEY is -
// the build's choice until --keys says otherwise - and where the sheet goes.
struct DSetRequest
{
    std::string              sheet;
    std::vector<std::string> settings;
    std::string              keys =
        keys_words()[D_INTERNAL_BITWISEDOM_KEYS - 1];
    DDestination             where;
};

// DGetRequest
//   struct: what `get` was asked: the sheet, the KEYs, what a KEY is taken as,
// and the format.
struct DGetRequest
{
    std::string              sheet;
    std::vector<std::string> keys;
    std::string              which  =
        keys_words()[D_INTERNAL_BITWISEDOM_KEYS - 1];
    std::string              format = "text";
};

/**
 * @brief Reads what --keys asked for; where it was not given,
 *        `bitwisedom.keys`, which the kit has checked.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _word     --keys's word.
 * @param[out]    _status   receives a usage error's status.
 * @return D_CFG_BITWISEDOM_KEYS_* bits; 0, the usage error said, for a word
 *         --keys does not take.
 *
 * What --keys asked for, as D_CFG_BITWISEDOM_KEYS_* bits; where it was not
 * given, `bitwisedom.keys`, which the kit has checked; 0, the usage error said,
 * for a word --keys does not take.
 */
int
keys_taken(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _word,
    int&               _status
)
{
    const int setting = keys_setting();

    // the setting says, where --keys does not
    if ( (!given(_command,
                 "--keys"))                       &&
         (setting >= D_CFG_BITWISEDOM_KEYS_NAMES) &&
         (setting <= D_CFG_BITWISEDOM_KEYS_BOTH) )
    {
        return setting;
    }

    const int index = choice_of(_word,
                                keys_words());

    // a --keys word it does not take
    if (index < 0)
    {
        _status = bad_word(_program,
                           _command,
                           "--keys",
                           _word,
                           keys_words());

        return 0;
    }

    return index + 1;
}

/**
 * @brief Adds --keys=WHICH, on set and get.
 *
 * @param[in]  _command  the command.
 * @param[out] _which    receives --keys's word.
 *
 * --keys=WHICH, on set and get.
 */
void
add_keys(
    kit::command _command,
    std::string& _which
)
{
    _command.add_option("--keys",
                        _which,
                        "what a KEY is: names, as the window's Options "
                        "show; paths, as a sheet file holds; or both, a "
                        "name where there is one (default: the setting "
                        "bitwisedom.keys, " + _which + " unless set)")
            .type_name("WHICH");

    return;
}

/**
 * @brief Says the usage error of a KEY that names nothing a run takes, with the
 *        nearest that does.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _path     the KEY.
 * @param[in]     _keys     what a KEY may be, as D_CFG_BITWISEDOM_KEYS_* bits.
 * @param[in]     _sheet    the sheet, for its file's paths; nullptr before it
 *                          is read.
 * @return D_CLI_EXIT_TROUBLE.
 *
 * The usage error of a KEY that names nothing a run takes, with the nearest
 * that does: among the registry's names, and the sheet file's paths where the
 * sheet has been read.
 */
int
unknown_setting(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _path,
    int                _keys,
    const DSheet*      _sheet
)
{
    std::vector<std::string> known;

    // the setting names, where they are taken
    for (std::size_t i = 0;
         ( ((_keys & D_CFG_BITWISEDOM_KEYS_NAMES) != 0) &&
           (i < sheet_settings().size()) );
         ++i)
    {
        known.push_back(sheet_settings()[i].path);
    }

    // the file's paths, where they are taken and there is a sheet
    if ( ((_keys & D_CFG_BITWISEDOM_KEYS_PATHS) != 0) &&
         (_sheet != nullptr) )
    {
        const std::vector<std::string> paths = sheet_file_paths(*_sheet);

        known.insert(known.end(),
                     paths.begin(),
                     paths.end());
    }

    const bool        paths = (_keys == D_CFG_BITWISEDOM_KEYS_PATHS);
    const std::string near  = nearest(_path,
                                      known);
    const std::string what  = paths ? "' is not a path of a sheet file"
                                    : "' is not a setting";
    const std::string list  = paths ? "; 'bitwisedom get --keys=paths "
                                      "SHEET' lists them"
                                    : "; 'bitwisedom get' lists them";

    return _program.usage_error(_command,
                                "'" + _path + what +
                                (near.empty()
                                     ? list
                                     : "; did you mean '" + near + "'?"));
}

/**
 * @brief Writes a value a sheet file's path names, as get prints it and set
 *        says it.
 *
 * @param[in] _value  the value.
 * @return the text: a text as it is, anything else as JSON on one line.
 *
 * A value a sheet file's path names, as get prints it and set says it: a text
 * as it is, anything else as JSON on one line.
 */
std::string
path_text(
    const DJsonValue& _value
)
{
    return (_value.type == DJsonType::string) ? _value.text
                                              : compact_json(_value);
}

/**
 * @brief Writes one PATH=VALUE at a path of the sheet's file, and says it.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _path     the path.
 * @param[in]     _value    the value.
 * @param[in,out] _sheet    the sheet.
 * @param[in,out] _said     what was set, as said.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. A value the path's member
 *         does not take, or the sheet does not keep, is a usage error.
 *
 * One PATH=VALUE written at a path of the sheet's file, and said; a usage error
 * for a value the path's member does not take, or the sheet does not keep.
 */
int
set_path(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _path,
    const std::string& _value,
    DSheet&            _sheet,
    std::string&       _said
)
{
    std::string error;
    DJsonValue  now;

    // the file does not take the value there
    if (!set_sheet_file_value(_sheet,
                              _path,
                              _value,
                              error))
    {
        return _program.usage_error(_command,
                                    _path + ": " + error);
    }

    (void)sheet_file_value(_sheet,
                           _path,
                           now);
    _said += (_said.empty() ? "" : ", ") + _path + "=" + path_text(now);

    return D_CLI_EXIT_OK;
}

/**
 * @brief Applies one KEY=VALUE to the sheet in memory, and says it.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _setting  the KEY=VALUE.
 * @param[in]     _keys     what a KEY may be, as D_CFG_BITWISEDOM_KEYS_* bits.
 * @param[in,out] _sheet    the sheet.
 * @param[in,out] _said     what was set, as said.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. Anything else is a usage
 *         error.
 *
 * One KEY=VALUE applied to the sheet in memory, and said; a usage error for
 * anything else.
 */
int
set_one(
    kit::DProgram&     _program,
    kit::command       _command,
    const std::string& _setting,
    int                _keys,
    DSheet&            _sheet,
    std::string&       _said
)
{
    const std::size_t equals = _setting.find('=');

    // not KEY=VALUE
    if ( (equals == std::string::npos) ||
         (equals == 0u) )
    {
        return _program.usage_error(_command,
                                    "'" + _setting + "' is not KEY=VALUE");
    }

    const std::string    path  = _setting.substr(0,
                                                 equals);
    const std::string    value = _setting.substr(equals + 1u);
    const DSheetSetting* found = ((_keys & D_CFG_BITWISEDOM_KEYS_NAMES) != 0)
                                 ? find_sheet_setting(path)
                                 : nullptr;
    DJsonValue           held;
    std::string          error;

    // a path of the file, where the registry has no such name
    if ( (found == nullptr)                           &&
         ((_keys & D_CFG_BITWISEDOM_KEYS_PATHS) != 0) &&
         (sheet_file_value(_sheet,
                           path,
                           held)) )
    {
        return set_path(_program,
                        _command,
                        path,
                        value,
                        _sheet,
                        _said);
    }

    // no such setting
    if (found == nullptr)
    {
        return unknown_setting(_program,
                               _command,
                               path,
                               _keys,
                               &_sheet);
    }

    // a choice's word: the words it takes, and the one meant
    if ( (!found->words.empty()) &&
         (choice_of(value,
                    found->words) < 0) )
    {
        return bad_word(_program,
                        _command,
                        path,
                        value,
                        found->words);
    }

    // the setting does not take the value
    if (!set_setting(_sheet,
                     *found,
                     value,
                     error))
    {
        return _program.usage_error(_command,
                                    path + ": " + error);
    }

    _said += (_said.empty() ? "" : ", ") + path + "=" +
             setting_text(*found,
                          _sheet);

    return D_CLI_EXIT_OK;
}

/**
 * @brief Runs `set`: each KEY=VALUE applied in turn - the first mistake stops
 *        it, nothing written - then the sheet stored.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * Each KEY=VALUE applied in turn - the first mistake stops it, nothing
 * written - then the sheet stored.
 */
int
run_set(
    kit::DProgram&     _program,
    kit::command       _command,
    const DSetRequest& _request
)
{
    int       status = D_CLI_EXIT_TROUBLE;
    const int keys   = keys_taken(_program,
                                  _command,
                                  _request.keys,
                                  status);
    DSource   read;

    // --keys refused, or the sheet could not be read
    if ( (keys == 0) ||
         (!read_source(_program,
                       _request.sheet,
                       read)) )
    {
        return status;
    }

    const DResolution before = resolve(read.doc);
    std::string       said;

    status = D_CLI_EXIT_OK;

    // each KEY=VALUE, until one fails
    for (std::size_t i = 0;
         ( (status == D_CLI_EXIT_OK) &&
           (i < _request.settings.size()) );
         ++i)
    {
        status = set_one(_program,
                         _command,
                         _request.settings[i],
                         keys,
                         read.doc,
                         said);
    }

    return (status != D_CLI_EXIT_OK)
           ? status
           : store(_program,
                   _command,
                   read,
                   _request.where,
                   "set " + said,
                   before);
}

// DAskedKey
//   struct: one KEY get was asked for: its registry entry, or none for a
// path of the sheet's file.
struct DAskedKey
{
    std::string          key;
    const DSheetSetting* setting = nullptr;
};

/**
 * @brief The settings the KEYs name.
 *
 * @param[in,out] _program  the program, which says a usage error.
 * @param[in]     _command  the command.
 * @param[in]     _keys     the KEYs; none for every setting.
 * @param[in]     _taken    what a KEY is taken as: D_CFG_BITWISEDOM_KEYS_*
 *                          bits.
 * @param[out]    _asked    each KEY, with its registry entry, or none for a
 *                          path of the file.
 * @param[out]    _status   the usage error's status, at a KEY that is nothing
 *                          taken.
 * @return `true` if every KEY named something; `false`, the usage error said,
 *         at one that is no setting where paths are not taken either.
 *
 * Every registry name is known before anything is read: without a KEY, every
 * setting, or every path of the file that holds a value where only paths are
 * taken.
 */
bool
settings_asked(
    kit::DProgram&                  _program,
    kit::command                    _command,
    const std::vector<std::string>& _keys,
    int                             _taken,
    std::vector<DAskedKey>&         _asked,
    int&                            _status
)
{
    // each KEY
    for (const std::string& each : _keys)
    {
        DAskedKey one;

        one.key     = each;
        one.setting = ((_taken & D_CFG_BITWISEDOM_KEYS_NAMES) != 0)
                      ? find_sheet_setting(each)
                      : nullptr;

        // no setting, and paths not taken
        if ( (one.setting == nullptr) &&
             ((_taken & D_CFG_BITWISEDOM_KEYS_PATHS) == 0) )
        {
            _status = unknown_setting(_program,
                                      _command,
                                      each,
                                      _taken,
                                      nullptr);

            return false;
        }

        _asked.push_back(one);
    }

    // no KEY: every setting, where names are taken
    for (std::size_t i = 0;
         ( (_keys.empty())                               &&
           ((_taken & D_CFG_BITWISEDOM_KEYS_NAMES) != 0) &&
           (i < sheet_settings().size()) );
         ++i)
    {
        _asked.push_back(DAskedKey{ sheet_settings()[i].path,
                                    &sheet_settings()[i] });
    }

    return true;
}

/**
 * @brief Lists every path of a sheet's file that holds a value, not an array or
 *        an object.
 *
 * @param[in] _sheet  the sheet.
 * @return the paths, as get lists them.
 *
 * Every path of a sheet's file that holds a value, not an array or an object,
 * as get lists them where only paths are taken.
 */
std::vector<DAskedKey>
paths_listed(
    const DSheet& _sheet
)
{
    std::vector<DAskedKey> listed;

    // each path of the file
    for (const std::string& each : sheet_file_paths(_sheet))
    {
        DJsonValue value;

        // a value, not an array or an object
        if ( (sheet_file_value(_sheet,
                               each,
                               value))        &&
             (value.type != DJsonType::array) &&
             (value.type != DJsonType::object) )
        {
            listed.push_back(DAskedKey{ each, nullptr });
        }
    }

    return listed;
}

/**
 * @brief Runs `get`: the settings asked for, as KEY=VALUE lines, a value alone,
 *        or JSON.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The settings asked for as KEY=VALUE lines; one KEY alone, its value alone,
 * for a script to take; or as JSON. A KEY that is a path is looked for once the
 * sheet is read.
 */
int
run_get(
    kit::DProgram&     _program,
    kit::command       _command,
    const DGetRequest& _request
)
{
    bool                   ok     = false;
    const bool             json   = json_wanted(_program,
                                                _command,
                                                _request.format,
                                                ok);
    int                    status = D_CLI_EXIT_TROUBLE;
    const int              taken  = ok ? keys_taken(_program,
                                                    _command,
                                                    _request.which,
                                                    status)
                                       : 0;
    std::vector<DAskedKey> asked;
    DSource                read;

    // --keys refused, a KEY that names nothing, or the sheet could not be read
    if ( (taken == 0)              ||
         (!settings_asked(_program,
                          _command,
                          _request.keys,
                          taken,
                          asked,
                          status)) ||
         (!read_source(_program,
                       _request.sheet,
                       read)) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    asked = ( (_request.keys.empty()) &&
              (taken == D_CFG_BITWISEDOM_KEYS_PATHS) )
            ? paths_listed(read.doc)
            : asked;

    DJsonValue  made = DJsonValue::object();
    std::string text;

    // each KEY's value
    for (const DAskedKey& each : asked)
    {
        DJsonValue value;

        // a path the file does not hold
        if ( (each.setting == nullptr) &&
             (!sheet_file_value(read.doc,
                                each.key,
                                value)) )
        {
            return unknown_setting(_program,
                                   _command,
                                   each.key,
                                   taken,
                                   &read.doc);
        }

        const std::string shown = (each.setting != nullptr)
                                  ? setting_text(*each.setting,
                                                 read.doc)
                                  : path_text(value);

        made.set(each.key,
                 (each.setting != nullptr)
                     ? DJsonValue::string(shown)
                     : value);
        text += (_request.keys.size() == 1u)
                ? (shown + "\n")
                : (each.key + "=" + shown + "\n");
    }

    emit(_program,
         json ? write_json(made) : text);

    return D_CLI_EXIT_OK;
}

//------------------------------------------------------------------------------
// op
//------------------------------------------------------------------------------

// DOpRequest
//   struct: what `op` was asked.
struct DOpRequest
{
    std::string              sheet;
    std::string              operation;
    std::string              operand;
    std::vector<std::string> rows;
    bool                     probe = false;
    bool                     apply = false;
    DDestination             where;
};

/**
 * @brief Writes a name as a word: lower case, each run of anything else one
 *        `_`.
 *
 * @param[in] _name  the name.
 * @return the word.
 *
 * a name as a word: lower case, each run of anything else one `_`.
 */
std::string
word_of(
    const char* _name
)
{
    std::string word;
    bool        gap = false;

    // each character of the name
    for (const char* at = _name; *at != '\0'; ++at)
    {
        const unsigned char c = static_cast<unsigned char>(*at);

        // not a letter or a digit: a gap
        if (std::isalnum(c) == 0)
        {
            gap = true;

            continue;
        }

        word += ( (gap) &&
                  (!word.empty()) ) ? "_" : "";
        word += static_cast<char>(std::tolower(c));
        gap = false;
    }

    return word;
}

/**
 * @brief Lists the operations' words, in DOpKind's order: shift_left ...
 *        toggle_bit.
 *
 * @return the words.
 *
 * the operations' words, in DOpKind's order: shift_left ... toggle_bit.
 */
std::vector<std::string>
op_words()
{
    std::vector<std::string> out;

    // each operation's word
    for (int i = 0; i < OP_COUNT; ++i)
    {
        out.push_back(word_of(describe(static_cast<DOpKind>(i)).name));
    }

    return out;
}

/**
 * @brief Reads the operation by its word, and its operand, as the grammar
 *        writes an integer.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @param[out]    _op       receives the operation.
 * @param[out]    _operand  receives the operand.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said. A word it is not, an
 *         operand it lacks, or one it does not take, is a usage error.
 *
 * The operation by its word, and its operand, read as the grammar writes an
 * integer where it takes one; a usage error for a word it is not, an operand it
 * lacks, or one it does not take.
 */
int
op_operation(
    kit::DProgram&    _program,
    kit::command      _command,
    const DOpRequest& _request,
    DOpKind&          _op,
    DWide&            _operand
)
{
    const std::vector<std::string> words    = op_words();
    const int                      chosen   = choice_of(_request.operation,
                                                        words);
    bool                           negative = false;
    std::string                    error;

    // an operation it does not know
    if (chosen < 0)
    {
        return bad_word(_program,
                        _command,
                        "OPERATION",
                        _request.operation,
                        words);
    }

    _op = static_cast<DOpKind>(chosen);

    const DOpInfo info  = describe(_op);
    const bool    takes = (info.operand[0] != '\0');

    // an operand where none is taken, or none where one is
    if (takes == _request.operand.empty())
    {
        return _program.usage_error(_command,
                                    _request.operation +
                                    (takes ? " takes an OPERAND: a " +
                                             std::string(info.operand)
                                           : std::string(" takes no "
                                                         "OPERAND")));
    }

    return ( (!takes) ||
             (read_value(_request.operand,
                         _operand,
                         negative,
                         error)) )
           ? D_CLI_EXIT_OK
           : _program.usage_error(_command,
                                  "OPERAND: " + error);
}

/**
 * @brief Lays out each row's bits before and after, what it lost and gained,
 *        and how its definition is rewritten.
 *
 * @param[in] _preview     the preview.
 * @param[in] _resolution  the sheet's resolution.
 * @param[in] _width       the sheet's width.
 * @param[in] _probe       whether the probe's row is shown.
 * @return the table; the probe's, asked for, last.
 *
 * Each row's bits before and after, what it lost and gained, and how its
 * definition is rewritten; the probe's, asked for, last.
 */
std::string
op_table(
    const DOpPreview&  _preview,
    const DResolution& _resolution,
    int                _width,
    bool               _probe
)
{
    const int                             digits = (_width + 3) / 4;
    std::vector<std::vector<std::string>> cells;

    // each row the operation reaches
    for (const DOpRow& each : _preview.rows)
    {
        const DResolvedRow* found = _resolution.find(each.id);
        const std::string   lost  = (each.lost > 0)
                                    ? "lost " + std::to_string(each.lost)
                                    : std::string();
        const std::string   added = (each.gained > 0)
                                    ? "gained " + std::to_string(each.gained)
                                    : std::string();

        cells.push_back({ (found != nullptr) ? shown_name(*found)
                                             : std::string("?"),
                          "0x" + format_hex(each.before,
                                            digits,
                                            true),
                          "->",
                          "0x" + format_hex(each.after,
                                            digits,
                                            true),
                          lost + (( (lost.empty()) ||
                                    (added.empty()) ) ? ""
                                                      : ", ") +
                          added,
                          each.rewrite });
    }

    // the probe, as a row of its own
    if (_probe)
    {
        cells.push_back({ "(probe)",
                          "0x" + format_hex(_preview.probe_before,
                                            digits,
                                            true),
                          "->",
                          "0x" + format_hex(_preview.probe_after,
                                            digits,
                                            true),
                          "",
                          "" });
    }

    return table(cells);
}

/**
 * @brief Runs `op`: the operation previewed over the rows as a table; with
 *        --apply, each target's definition rewritten and the sheet stored.
 *
 * @param[in,out] _program  the program, which says a failure.
 * @param[in]     _command  the command.
 * @param[in]     _request  the request, as parsed.
 * @return D_CLI_EXIT_OK; or D_CLI_EXIT_TROUBLE, said.
 *
 * The operation previewed over the rows - the whole sheet when none are named -
 * as a table; with --apply, each target's definition rewritten and the sheet
 * stored, the table said about it.
 */
int
run_op(
    kit::DProgram&    _program,
    kit::command      _command,
    const DOpRequest& _request
)
{
    DOpKind   op     = DOpKind::shift_left;
    DWide     operand;
    DSource   read;
    const int status = op_operation(_program,
                                    _command,
                                    _request,
                                    op,
                                    operand);

    // the operation refused, or the sheet could not be read
    if ( (status != D_CLI_EXIT_OK) ||
         (!read_source(_program,
                       _request.sheet,
                       read)) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    const DResolution before = resolve(read.doc);
    std::vector<int>  targets;
    std::string       said;

    // a ROW that names no row
    if (!rows_named(_program,
                    _command,
                    before,
                    _request.rows,
                    targets,
                    said))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    // the whole sheet
    targets = targets.empty() ? std::vector<int>(1u,
                                                 0) : targets;

    const std::string shown = op_table(preview_op(read.doc,
                                                  before,
                                                  targets,
                                                  op,
                                                  operand,
                                                  _request.probe),
                                       before,
                                       read.doc.width,
                                       _request.probe);

    // a preview: shown, and nothing written
    if (!_request.apply)
    {
        emit(_program,
             shown);

        return D_CLI_EXIT_OK;
    }

    // the sheet is the result; the table is said about it
    if ( (_request.where.edit.dry_run()) ||
         (_program.verbosity() > 0) )
    {
        say(_program,
            shown);
    }

    const int changed = apply_op_to(read.doc,
                                    before,
                                    targets,
                                    op,
                                    operand,
                                    _request.probe);

    return store(_program,
                 _command,
                 read,
                 _request.where,
                 std::string(describe(op).name) + " applied to " +
                 plural(changed,
                        "row"),
                 before);
}

//------------------------------------------------------------------------------
// the commands
//------------------------------------------------------------------------------

/**
 * @brief Adds the ROW operands of duplicate and remove.
 *
 * @param[in]  _command  the command.
 * @param[out] _rows     receives the rows named.
 *
 * definition: the ROW operands of duplicate and remove.
 */
void
add_rows(
    kit::command              _command,
    std::vector<std::string>& _rows
)
{
    _command.add_option("ROW",
                        _rows,
                        "a row: its macro name, its own name where one row "
                        "has it, or a group's name")
            .required();

    return;
}

/**
 * @brief Defines `duplicate` and `remove`: rows named, copied or taken out.
 *
 * @param[in,out] _program  the program.
 *
 * duplicate and remove: rows named, copied or taken out.
 */
void
define_duplicate_remove(
    kit::DProgram& _program
)
{
    const auto   copies = std::make_shared<DRowsRequest>();
    kit::command copy   = _program.add_command(
        "duplicate",
        "copy rows, each just after itself, named as it is with _COPY after",
        [copies](kit::DProgram& _p, kit::command _c)
        {
            return run_duplicate(_p,
                                 _c,
                                 *copies);
        });

    copy.group(changing);
    add_sheet(_program,
              copy,
              copies->where,
              copies->sheet);
    add_rows(copy,
             copies->rows);
    add_destination(_program,
                    copy,
                    copies->where);

    const auto   gone   = std::make_shared<DRowsRequest>();
    kit::command remove = _program.add_command(
        "remove",
        "remove rows, and everything in them",
        [gone](kit::DProgram& _p, kit::command _c)
        {
            return run_remove(_p,
                              _c,
                              *gone);
        });

    remove.group(changing);
    add_sheet(_program,
              remove,
              gone->where,
              gone->sheet);
    add_rows(remove,
             gone->rows);
    add_destination(_program,
                    remove,
                    gone->where);

    return;
}

/**
 * @brief Defines `rename`: a row's own name, every reference following.
 *
 * @param[in,out] _program  the program.
 *
 * rename: a row's own name, every reference following.
 */
void
define_rename(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DRenameRequest>();
    kit::command made    = _program.add_command(
        "rename",
        "rename a row; every expression that names it follows",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_rename(_p,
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
                    "the row, as remove names one")
        .required();
    made.add_option("NAME",
                    request->name,
                    "its new name, its own, without the affixes")
        .required();
    add_destination(_program,
                    made,
                    request->where);

    return;
}

/**
 * @brief Defines `move`: one of five places.
 *
 * @param[in,out] _program  the program.
 *
 * move: one of five places.
 */
void
define_move(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DMoveRequest>();
    kit::command made    = _program.add_command(
        "move",
        "move a row: up, down, beside another, or into a group",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_move(_p,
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
                    "the row, as remove names one")
        .required();
    made.add_flag("--up",
                  request->up,
                  "one place up among its group's rows")
        .group("Where");
    made.add_flag("--down",
                  request->down,
                  "one place down among its group's rows")
        .group("Where");
    made.add_option("--before",
                    request->before,
                    "just before another row")
        .type_name("ROW")
        .group("Where");
    made.add_option("--after",
                    request->after,
                    "just after another row")
        .type_name("ROW")
        .group("Where");
    made.add_option("--into",
                    request->into,
                    "last in a group or a range")
        .type_name("ROW")
        .group("Where");
    add_destination(_program,
                    made,
                    request->where);

    return;
}

/**
 * @brief Defines `sort`: the order rows are shown in, made the sheet's own.
 *
 * @param[in,out] _program  the program.
 *
 * sort: the order rows are shown in, made the sheet's own.
 */
void
define_sort(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DSortRequest>();
    kit::command made    = _program.add_command(
        "sort",
        "put each group's rows in order, for the header to follow",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_sort(_p,
                            _c,
                            *request);
        });

    made.group(changing);
    add_sheet(_program,
              made,
              request->where,
              request->sheet);
    made.add_option("KEY",
                    request->key,
                    "what to sort by: " + word_list(sort_words()) +
                    "; groups first among their rows (default: the order "
                    "the window shows them in, " + SORT_SETTING + ")");
    made.add_flag("--descending",
                  request->descending,
                  "from the last to the first: Z to A, the largest first");
    add_destination(_program,
                    made,
                    request->where);

    return;
}

/**
 * @brief Defines `set` and `get`: the settings, by the names the window's
 *        Options show, or by the paths a sheet file holds.
 *
 * @param[in,out] _program  the program.
 *
 * set and get: the settings, by the names the window's Options show, or by the
 * paths a sheet file holds, as --keys says.
 */
void
define_set_get(
    kit::DProgram& _program
)
{
    const auto   sets = std::make_shared<DSetRequest>();
    kit::command set  = _program.add_command(
        "set",
        "change settings, by name or by a sheet file's path",
        [sets](kit::DProgram& _p, kit::command _c)
        {
            return run_set(_p,
                           _c,
                           *sets);
        });

    set.group(changing);
    add_sheet(_program,
              set,
              sets->where,
              sets->sheet);
    set.add_option("SETTING",
                   sets->settings,
                   "KEY=VALUE: gen.level=c11, grid.lines=false, probe=0x10")
       .required();
    add_keys(set,
             sets->keys);
    add_destination(_program,
                    set,
                    sets->where);

    const auto   gets = std::make_shared<DGetRequest>();
    kit::command get  = _program.add_command(
        "get",
        "print settings; every one, without a KEY",
        [gets](kit::DProgram& _p, kit::command _c)
        {
            return run_get(_p,
                           _c,
                           *gets);
        });

    get.group(changing);
    get.add_option("SHEET",
                   gets->sheet,
                   "the sheet, as gen reads one")
       .required();
    get.add_option("KEY",
                   gets->keys,
                   "a setting's name, or a path in a sheet file; one KEY "
                   "prints its value alone");
    add_keys(get,
             gets->which);
    add_format(get,
               gets->format);

    return;
}

/**
 * @brief Defines `op`: an operation over rows, previewed or applied.
 *
 * @param[in,out] _program  the program.
 *
 * op: an operation over rows, previewed or applied.
 */
void
define_op(
    kit::DProgram& _program
)
{
    const auto   request = std::make_shared<DOpRequest>();
    kit::command made    = _program.add_command(
        "op",
        "preview an operation over rows - a shift, a rotation, a byte "
        "swap, arithmetic; --apply applies it",
        [request](kit::DProgram& _p, kit::command _c)
        {
            return run_op(_p,
                          _c,
                          *request);
        });

    made.group(changing);
    add_sheet(_program,
              made,
              request->where,
              request->sheet);
    made.add_option("OPERATION",
                    request->operation,
                    word_list(op_words()))
        .required();
    made.add_option("OPERAND",
                    request->operand,
                    "the count, value or bit the operation takes");
    made.add_option("--row",
                    request->rows,
                    "a row to operate on, a group standing for every symbol "
                    "in it; the whole sheet when none is named")
        .type_name("ROW");
    made.add_flag("--probe",
                  request->probe,
                  "the probe value too");
    made.add_flag("--apply",
                  request->apply,
                  "rewrite each row's definition, and write the sheet back; "
                  "the table goes to standard error, with -v or -n");
    add_destination(_program,
                    made,
                    request->where);

    return;
}

}  // anonymous namespace

/*
add_row_commands
  duplicate, remove, rename, move, sort, set, get and op, in the order the
grammar lists them.
*/
void
add_row_commands(
    kit::DProgram& _program
)
{
    define_duplicate_remove(_program);
    define_rename(_program);
    define_move(_program);
    define_sort(_program);
    define_set_get(_program);
    define_op(_program);

    return;
}

}  // namespace cmd
}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
