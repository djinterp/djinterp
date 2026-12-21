/*******************************************************************************
* djinterp [tools]                                                    rename.cpp
*
* Renaming a row, and everything that refers to it.
*   The sheet is resolved once, before the rename, and every reference is
* judged by that resolution: a name in a row means the symbol the row would
* have found by it. Each text is rewritten from its last reference to its
* first, so the offsets the scan found stay true while it is rewritten.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/rename.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/rename.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::find
#include <cctype>      // std::isalnum, std::isalpha, std::isdigit
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <string>      // std::string
#include <vector>      // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/cenv.hpp"     // read_params
#include "../../../../inc/djinterp/tools/bitwisedom/clex.hpp"     // lex_c
#include "../../../../inc/djinterp/tools/bitwisedom/resolve.hpp"  // resolve,
                                                                  // find_name


namespace bitwisedom
{

namespace
{

// DEdit
//   struct: one reference to rewrite: where it is, and what it becomes.
struct DEdit
{
    std::size_t at     = 0;
    std::size_t length = 0;
    std::string text;
};

/**
 * @brief Makes a text's edits, the last first.
 *
 * @param[in] _text   the text.
 * @param[in] _edits  the edits, in order.
 * @return the text.
 *
 * a text's edits made, the last first.
 */
std::string
rewrite(
    const std::string&        _text,
    const std::vector<DEdit>& _edits
)
{
    std::string out = _text;

    // the edits from the last, so an earlier edit's offset still holds
    for (std::size_t i = _edits.size(); i-- > 0; )
    {
        out.replace(_edits[i].at,
                    _edits[i].length,
                    _edits[i].text);
    }

    return out;
}

/**
 * @brief Trims the blanks around a name.
 *
 * @param[in] _text  the name.
 * @return the name.
 *
 * a name without the blanks around it.
 */
std::string
trimmed(
    const std::string& _text
)
{
    const std::size_t first = _text.find_first_not_of(" \t\r\n");

    // nothing but blanks
    if (first == std::string::npos)
    {
        return std::string();
    }

    const std::size_t last = _text.find_last_not_of(" \t\r\n");

    return _text.substr(first,
                        last - first + 1);
}

/**
 * @brief Finds an expression's names that mean the renamed row.
 *
 * @param[in] _text       the expression.
 * @param[in] _before     the resolution taken before the rename.
 * @param[in] _from       the id of the row the expression is.
 * @param[in] _id         the renamed row's id.
 * @param[in] _old_local  its old own name.
 * @param[in] _old_full   its old macro name.
 * @param[in] _new_local  its new own name.
 * @param[in] _new_full   its new macro name.
 * @return the edits.
 *
 * An expression's names that mean the renamed row: its macro name, or its own
 * name where the expression would find the row by it. The expression language
 * has no strings or comments, so a scan for names suffices; a number's letters
 * (0x1Fu) are skipped with the number.
 */
std::vector<DEdit>
expression_edits(
    const std::string& _text,
    const DResolution& _before,
    int                _from,
    int                _id,
    const std::string& _old_local,
    const std::string& _old_full,
    const std::string& _new_local,
    const std::string& _new_full
)
{
    std::vector<DEdit> out;
    std::size_t        at = 0;

    // each name in the text
    while (at < _text.size())
    {
        const unsigned char c = static_cast<unsigned char>(_text[at]);

        // not where a name starts
        if ( (!std::isalnum(c)) &&
             (_text[at] != '_') )
        {
            ++at;

            continue;
        }

        const std::size_t start = at;

        // the rest of the name
        while ( (at < _text.size()) &&
                ( (std::isalnum(static_cast<unsigned char>(_text[at])))  ||
                  (_text[at] == '_')                                     ||
                  ( (std::isdigit(c)) &&
                    (_text[at] == '\'') ) ) )
        {
            ++at;
        }

        // a number, not a name
        if (std::isdigit(c))
        {
            continue;
        }

        const std::string name = _text.substr(start,
                                              at - start);
        std::string       error;

        // the old full name, as it is spelled
        if (name == _old_full)
        {
            out.push_back(DEdit{ start, name.size(), _new_full });
        }
        else if ( (name == _old_local) &&
                  (find_name(_before,
                             name,
                             _from,
                             error) == _id) )
        {
            out.push_back(DEdit{ start, name.size(), _new_local });
        }
    }

    return out;
}

/**
 * @brief Finds a macro body's references to the renamed row.
 *
 * @param[in] _macro      the macro row.
 * @param[in] _level      the language level its body is lexed by.
 * @param[in] _before     the resolution taken before the rename.
 * @param[in] _id         the renamed row's id.
 * @param[in] _old_full   its old macro name.
 * @param[in] _new_local  its new own name.
 * @param[in] _new_full   its new macro name.
 * @return the edits.
 *
 * A macro body's references: an identifier that is the old macro name, and a
 * {placeholder} that names the row - but not one of the macro's own parameters,
 * which only share the spelling.
 */
std::vector<DEdit>
body_edits(
    const DRow&        _macro,
    DStandard          _level,
    const DResolution& _before,
    int                _id,
    const std::string& _old_full,
    const std::string& _new_local,
    const std::string& _new_full
)
{
    std::vector<DEdit> out;
    const DCLexed      scanned = lex_c(_macro.body,
                                       _level,
                                       true);
    const auto&        tokens  = scanned.tokens;
    DCMacro            shape;
    std::string        ignored;

    (void)read_params(_macro.params,
                      shape,
                      ignored);

    // each identifier in the body
    for (std::size_t i = 0; i < tokens.size(); ++i)
    {
        const DCToken& each = tokens[i];

        // a parameter's name, not the symbol's
        if ( (each.kind != DCClass::identifier)            ||
             (std::find(shape.params.begin(),
                        shape.params.end(),
                        each.text) != shape.params.end())  ||
             ( (shape.variadic) &&
               (each.text == shape.variadic_name) ) )
        {
            continue;
        }

        const bool placeholder = ( (i > 0)                  &&
                                   (tokens[i - 1].is("{"))  &&
                                   (i + 1 < tokens.size())  &&
                                   (tokens[i + 1].is("}")) );

        // a {NAME} placeholder: replaced when it names the row
        if (placeholder)
        {
            std::string error;

            // the placeholder names the row being renamed
            if (find_name(_before,
                          each.text,
                          _macro.id,
                          error) == _id)
            {
                out.push_back(DEdit{ each.offset,
                                     each.length,
                                     (each.text == _old_full) ? _new_full
                                                              : _new_local });
            }

            continue;
        }

        // the old macro name, as C spells it
        if (each.text == _old_full)
        {
            out.push_back(DEdit{ each.offset, each.length, _new_full });
        }
    }

    return out;
}

/**
 * @brief Visits every row below a group, depth first.
 *
 * @param[in,out] _group  the group.
 * @param[in]     _visit  called with each row.
 */
void
each_row(
    DRow&                             _group,
    const std::function<void(DRow&)>& _visit
)
{
    // the children, depth first
    for (DRow& child : _group.children)
    {
        _visit(child);
        each_row(child,
                 _visit);
    }

    return;
}

/**
 * @brief Rewrites every symbol row's references to the renamed row.
 *
 * @param[in,out] _sheet      the sheet.
 * @param[in]     _before     the resolution taken before the rename.
 * @param[in]     _id         the renamed row's id.
 * @param[in]     _old_local  its old own name.
 * @param[in]     _old_full   its old macro name.
 * @param[in]     _new_local  its new own name.
 * @param[in]     _new_full   its new macro name.
 * @param[in,out] _out        what the rename says it did.
 *
 * Every symbol row's references to the renamed row, judged by the resolution
 * taken before the rename: an expression's, or a macro body's, lexed by the
 * sheet's standard. A row that had any is counted, with its references.
 */
void
rewrite_references(
    DSheet&            _sheet,
    const DResolution& _before,
    int                _id,
    const std::string& _old_local,
    const std::string& _old_full,
    const std::string& _new_local,
    const std::string& _new_full,
    DRenamed&          _out
)
{
    const DStandard level = _sheet.gen.level;

    each_row(_sheet.root,
             [&](DRow& _each)
             {
                 // only symbols refer to others
                 if (_each.kind != DRowKind::symbol)
                 {
                     return;
                 }

                 std::vector<DEdit> edits;

                 // an expression's references, or a macro body's
                 if (_each.def == DDefKind::expression)
                 {
                     edits = expression_edits(_each.expr,
                                              _before,
                                              _each.id,
                                              _id,
                                              _old_local,
                                              _old_full,
                                              _new_local,
                                              _new_full);

                     // an expression names the row
                     if (!edits.empty())
                     {
                         _each.expr = rewrite(_each.expr,
                                              edits);
                     }
                 }
                 else if (_each.def == DDefKind::macro)
                 {
                     edits = body_edits(_each,
                                        level,
                                        _before,
                                        _id,
                                        _old_full,
                                        _new_local,
                                        _new_full);

                     // a macro's body names the row
                     if (!edits.empty())
                     {
                         _each.body = rewrite(_each.body,
                                              edits);
                     }
                 }

                 // the row was changed: count it
                 if (!edits.empty())
                 {
                     _out.references += static_cast<int>(edits.size());
                     _out.rows.push_back(_each.id);
                 }
             });

    return;
}

}  // anonymous namespace

/*
rename_row
  Nothing changes until every check has passed: the row is found, a group is
renamed at once (no macro name holds a group's), and a symbol's new full name is
checked against the resolution taken before the rename, so a clash with another
symbol is found by the names the sheet has now.
  Every symbol row is then visited once. An expression's references and a macro
body's are found through djinterp's lexer and rewritten from the last, so each
edit's offset still holds when it is made; the row itself is found again before
its name is set, as the visit holds references into the tree.
*/
DRenamed
rename_row(
    DSheet&            _sheet,
    int                _id,
    const std::string& _name
)
{
    DRenamed    out;
    DRow*       target = find_row(_sheet,
                                  _id);
    std::string name   = trimmed(_name);

    // no row, or the root
    if ( (target == nullptr) ||
         (_id == 0) )
    {
        out.error = "there is no such row to rename";

        return out;
    }

    // a group: no macro name holds its name
    if (target->kind == DRowKind::group)
    {
        // a group needs a name
        if (name.empty())
        {
            out.error = "a group needs a name";

            return out;
        }

        target->name = name;
        out.ok       = true;

        return out;
    }

    const DResolution   before = resolve(_sheet);
    const DResolvedRow* old    = before.find(_id);

    // the row has no resolved name
    if (old == nullptr)
    {
        out.error = "there is no such row to rename";

        return out;
    }

    const std::string old_local = target->name;
    const std::string old_full  = old->full;
    const std::string new_full  = old->prefix + name + old->suffix;

    // the same name: nothing to do
    if (name == old_local)
    {
        out.ok = true;

        return out;
    }

    // not a C identifier once its affixes are added
    if ( (name.empty()) ||
         (!is_identifier(new_full)) )
    {
        out.error = "'" + new_full + "' is not a C identifier";

        return out;
    }

    const auto taken = before.by_full.find(new_full);

    // another symbol already has the name
    if ( (taken != before.by_full.end()) &&
         (taken->second != _id) )
    {
        out.error = new_full + " is already another symbol's name";

        return out;
    }

    // every reference, by the resolution before the rename
    rewrite_references(_sheet,
                       before,
                       _id,
                       old_local,
                       old_full,
                       name,
                       new_full,
                       out);

    // the lookup above may have moved nothing, but find the row afresh
    target = find_row(_sheet,
                      _id);

    // the row, found afresh, takes its name
    if (target != nullptr)
    {
        target->name = name;
    }

    out.ok = true;

    return out;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
