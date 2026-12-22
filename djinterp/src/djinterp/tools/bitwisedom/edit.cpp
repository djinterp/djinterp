/*******************************************************************************
* djinterp [tools]                                                      edit.cpp
*
* Edits as the window and the command line make them alike.
*   A trial is the whole sheet copied, the row inserted or changed, and the
* copy resolved: what the row's name comes to depends on every group above
* it, so nothing short of resolving the copy says whether it is a C
* identifier and nobody else's. The copy is then the sheet to keep, so a
* row is never inserted twice.
*   A sort is the window's: display_order says where each row is shown, and
* each group's rows are put in that order.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/edit.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/edit.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::clamp, std::find, std::stable_sort
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <map>         // std::map
#include <string>      // std::string
#include <utility>     // std::move, std::swap
#include <vector>      // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/bits.hpp"  // format_dec
#include "../../../../inc/djinterp/tools/bitwisedom/resolve.hpp"  // resolve, is_identifier


namespace bitwisedom
{

namespace
{

// bases
//   constant: the names a new symbol takes, by its definition, in
// DDefKind's order.
const char* const bases[DEF_KIND_COUNT] = {
    "FLAG", "FIELD", "VALUE", "VALUE", "COMBINED", "MACRO" };

/**
 * @brief Judges the row tried in the copy, resolved.
 *
 * @param[in,out] _trial  the trial.
 *
 * The row judged in the copy, resolved: nowhere to be found is nowhere to put
 * it; a symbol's macro name must be a C identifier and no other symbol's. The
 * issues the copy finds with the row go with it.
 */
void
judge(
    DTrial& _trial
)
{
    const DResolvedRow* found = _trial.named.find(_trial.added);

    // each issue the resolution found
    for (const DIssue& each : _trial.named.issues)
    {
        // an issue of the new row's
        if (each.row == _trial.added)
        {
            _trial.issues.push_back(each);
        }
    }

    // nowhere to put it
    if ( (_trial.added == 0) ||
         (found == nullptr) )
    {
        _trial.refused = "there is no group or range to add it to";

        return;
    }

    // a group's name is in no macro name
    if (found->kind != DRowKind::symbol)
    {
        return;
    }

    // its full name is not a C identifier
    if (!is_identifier(found->full))
    {
        _trial.refused = "'" + found->full + "' is not a C identifier";

        return;
    }

    // each symbol, for one of the same name
    for (const DResolvedRow& each : _trial.named.rows)
    {
        // another symbol already has the name
        if ( (each.id != _trial.added)        &&
             (each.kind == DRowKind::symbol)  &&
             (each.full == found->full) )
        {
            _trial.refused = found->full + " is already another symbol's "
                             "name";

            break;
        }
    }

    return;
}

/**
 * @brief Says where each row is shown, by its id, with the grid sorting by a
 *        key.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _key         the key.
 * @param[in] _descending  whether the sort is descending.
 * @return each row's place, by its id.
 *
 * Where each row is shown, by its id, with the grid sorting by a key: the sheet
 * copied, its sort set, and display_order's places read off.
 */
std::map<int, std::size_t>
shown_places(
    const DSheet& _sheet,
    DSortKey      _key,
    bool          _descending
)
{
    DSheet shown = _sheet;

    shown.grid.sort_by         = _key;
    shown.grid.sort_descending = _descending;

    const DResolution              named = resolve(shown);
    const std::vector<std::size_t> order = display_order(shown,
                                                         named);
    std::map<int, std::size_t>     place;

    // each row's place in the order shown
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        place[named.rows[order[i]].id] = i;
    }

    return place;
}

/**
 * @brief Whether a row can be inserted under a parent.
 *
 * @param[in] _sheet   the sheet.
 * @param[in] _parent  the parent's id; 0 for the sheet's own rows.
 * @return `true` for the sheet itself, or for any row it has: a group or a
 *         range takes the row, and insert_row puts it beside a symbol.
 */
bool
holds_rows(
    const DSheet& _sheet,
    int           _parent
)
{
    return ( (_parent == 0) ||
             (find_row(_sheet,
                       _parent) != nullptr) );
}

}  // anonymous namespace

/*
unique_name
  Every row's own name gathered once, then the first of _base, _base_2,
_base_3 that none has.
*/
std::string
unique_name(
    const DSheet&      _sheet,
    const std::string& _base
)
{
    std::vector<std::string> taken;

    walk(_sheet,
         [&taken](const DRow& _row, const DRow&, int)
         {
             taken.push_back(_row.name);
         });

    std::string name  = _base;
    int         count = 1;

    // taken: the next number
    while (std::find(taken.begin(),
                     taken.end(),
                     name) != taken.end())
    {
        name = _base + "_" + format_dec(static_cast<DU64>(++count));
    }

    return name;
}

/*
fresh_name
  The kind's base, made unique.
*/
std::string
fresh_name(
    const DSheet& _sheet,
    DRowKind      _kind,
    DDefKind      _def
)
{
    const int index = std::clamp(static_cast<int>(_def),
                                 0,
                                 DEF_KIND_COUNT - 1);

    return unique_name(_sheet,
                       (_kind == DRowKind::group)
                           ? std::string("Group")
                           : std::string(bases[index]));
}

/*
range_choices
  The ranges, in the tree's order.
*/
std::vector<int>
range_choices(
    const DSheet& _sheet
)
{
    std::vector<int> ids;

    walk(_sheet,
         [&ids](const DRow& _row, const DRow&, int)
         {
             // a range
             if ( (_row.kind == DRowKind::symbol) &&
                  (_row.def == DDefKind::range) )
             {
                 ids.push_back(_row.id);
             }
         });

    return ids;
}

/*
container_choices
  The sheet's own rows, then each row that can contain others.
*/
std::vector<int>
container_choices(
    const DSheet& _sheet
)
{
    std::vector<int> ids = { 0 };

    walk(_sheet,
         [&ids](const DRow& _row, const DRow&, int)
         {
             // a row that can hold others
             if (can_contain(_row))
             {
                 ids.push_back(_row.id);
             }
         });

    return ids;
}

/*
place_bit
  next_free_bit, and where it finds none, the range's own lowest bit.
*/
int
place_bit(
    const DSheet& _sheet,
    int           _parent
)
{
    const int   free   = next_free_bit(_sheet,
                                       _parent);
    const DRow* holder = find_row(_sheet,
                                  _parent);

    // a bit free
    if (free >= 0)
    {
        return free;
    }

    return ( (holder != nullptr) &&
             (holder->kind == DRowKind::symbol) )
           ? holder->lsb
           : 0;
}

/*
try_insert
  The copy, the row in it, the copy resolved and the row judged.
*/
DTrial
try_insert(
    const DSheet& _sheet,
    int           _parent,
    int           _index,
    const DRow&   _row
)
{
    DTrial made;

    made.result = _sheet;
    made.added  = holds_rows(_sheet,
                             _parent)
                  ? insert_row(made.result,
                               _parent,
                               _index,
                               _row)
                  : 0;
    made.named  = resolve(made.result);
    judge(made);

    return made;
}

/*
try_insert
  The copy, the row inserted in it where the parent can take one, the copy
resolved and the row judged.
*/
DTrial
try_insert(
    const DSheet&          _sheet,
    int                    _parent,
    int                    _index,
    const DRow&            _row,
    const DColourSettings& _look
)
{
    DTrial made;

    made.result = _sheet;
    made.added  = holds_rows(_sheet,
                             _parent)
                  ? insert_row(made.result,
                               _parent,
                               _index,
                               _row)
                  : 0;
    made.named  = resolve(made.result,
                          _look);
    judge(made);

    return made;
}

/*
try_change
  The copy, the row's fields replaced in it - its id and its rows kept -
the copy resolved and the row judged.
*/
DTrial
try_change(
    const DSheet& _sheet,
    int           _id,
    const DRow&   _row
)
{
    DTrial made;

    made.result = _sheet;

    DRow* const target = (_id != 0) ? find_row(made.result,
                                               _id)
                                   : nullptr;

    // no such row: the sheet's own rows are not one
    if (target == nullptr)
    {
        made.named   = resolve(made.result);
        made.refused = "there is no such row to change";

        return made;
    }

    const std::string name = target->name;

    // a group stays a group, and a symbol a symbol
    if (_row.kind != target->kind)
    {
        made.named   = resolve(made.result);
        made.refused = name + " is a " +
                       ( (target->kind == DRowKind::group) ? "group"
                                                           : "symbol" ) +
                       ", and stays one";

        return made;
    }

    // the rows in it would be in nothing
    if ( (!target->children.empty()) &&
         (!can_contain(_row)) )
    {
        made.named   = resolve(made.result);
        made.refused = name + " holds rows: it stays a range until they are "
                       "moved out of it or removed";

        return made;
    }

    std::vector<DRow> held = std::move(target->children);

    *target          = _row;
    target->id       = _id;
    target->children = std::move(held);
    made.added       = _id;
    made.named       = resolve(made.result);
    judge(made);

    return made;
}

/*
duplicate_rows
  Each copy is inserted beside its row - insert_row puts a row given a
symbol's id just after it, and a group's at the end of it, as the window's
Duplicate always has.
*/
std::vector<int>
duplicate_rows(
    DSheet&                 _sheet,
    const std::vector<int>& _ids
)
{
    std::vector<int> copies;

    // each row, its copy just after it
    for (int id : _ids)
    {
        const DRow* found = find_row(_sheet,
                                     id);

        // gone, or never there
        if (found == nullptr)
        {
            continue;
        }

        DRow copy = *found;

        copy.name = unique_name(_sheet,
                                found->name + "_COPY");
        copies.push_back(insert_row(_sheet,
                                    id,
                                    -1,
                                    copy));
    }

    return copies;
}

/*
remove_rows
  Each row, then the rules over them alone, then the special rows settled.
*/
int
remove_rows(
    DSheet&                 _sheet,
    const std::vector<int>& _ids
)
{
    int removed = 0;

    // each row
    for (int id : _ids)
    {
        removed += remove_row(_sheet,
                              id)
                   ? 1
                   : 0;
    }

    (void)prune_rules(_sheet);
    (void)settle_specials(_sheet);

    return removed;
}

/*
move_by
  A swap with the sibling `_step` away, when there is one.
*/
bool
move_by(
    DSheet& _sheet,
    int     _id,
    int     _step
)
{
    DRow* const parent = parent_of(_sheet,
                                   _id);

    // no such row, or the root
    if (parent == nullptr)
    {
        return false;
    }

    // the row, among its parent's
    for (std::size_t i = 0; i < parent->children.size(); ++i)
    {
        // not the row
        if (parent->children[i].id != _id)
        {
            continue;
        }

        const long target = static_cast<long>(i) + _step;

        // past either end
        if ( (target < 0)                                            ||
             (target >= static_cast<long>(parent->children.size()))  ||
             (_step == 0) )
        {
            return false;
        }

        std::swap(parent->children[i],
                  parent->children[static_cast<std::size_t>(target)]);

        return true;
    }

    return false;
}

/*
sort_rows
  The sheet as the window would show it sorted by the key, each row's place
there by its id, and every group's rows - the sheet's own among them -
stably put in those places.
*/
int
sort_rows(
    DSheet&  _sheet,
    DSortKey _key,
    bool     _descending
)
{
    // the sheet's own order is the order already
    if (_key == DSortKey::sheet)
    {
        return 0;
    }

    const std::map<int, std::size_t> place = shown_places(_sheet,
                                                          _key,
                                                          _descending);

    // at: where a row is shown; a row the resolution does not have, last
    auto at = [&place](const DRow& _row) -> std::size_t
    {
        const auto found = place.find(_row.id);

        return (found == place.end()) ? place.size()
                                      : found->second;
    };

    int                        changed  = 0;
    std::function<void(DRow&)> in_order = [&](DRow& _row)
    {
        std::vector<int> before;

        // the order before
        for (const DRow& child : _row.children)
        {
            before.push_back(child.id);
        }

        std::stable_sort(_row.children.begin(),
                         _row.children.end(),
                         [&at](const DRow& _a,
                               const DRow& _b)
                         {
                             return (at(_a) < at(_b));
                         });

        // the order after, against it
        for (std::size_t i = 0; i < _row.children.size(); ++i)
        {
            // a row moved
            if (_row.children[i].id != before[i])
            {
                ++changed;

                break;
            }
        }

        // each child's rows, in turn
        for (DRow& child : _row.children)
        {
            in_order(child);
        }
    };

    in_order(_sheet.root);
    _sheet.grid.sort_by = DSortKey::sheet;

    return changed;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
