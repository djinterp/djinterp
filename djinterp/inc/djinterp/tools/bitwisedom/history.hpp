/*******************************************************************************
* djinterp [tools]                                                   history.hpp
*
* Undo and redo, as whole-sheet snapshots.
*   A sheet is small, so each step keeps the sheet as it was before the
* edit. Edits that arrive as a stream - a drag, typing into a field - share
* a merge key, and a run of edits with one key is one step: dragging a
* colour across the picker is undone in one go, not frame by frame. seal()
* ends a run, so the next edit starts a step of its own even with the same
* key.
*
* HOW TO USE
* ----------
*   Call record with the sheet as it was before each edit, and its merge key;
* undo and redo put a step's sheet in place of the current one, can_undo and
* can_redo say whether there is one; seal ends a run of edits; clear forgets
* every step.
*
* OPTIONS
* -------
*   The merge key, given with each edit; nothing else.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's
* is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/history.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_BITWISEDOM_HISTORY_HPP
#define DJINTERP_TOOLS_BITWISEDOM_HISTORY_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./sheet.hpp"  // DSheet


namespace bitwisedom
{

// DHistory
//   class: the undo and redo stacks of one sheet.
class DHistory
{
public:
    // HISTORY_LIMIT
    //   constant: how many steps are kept; the oldest go first.
    static const std::size_t HISTORY_LIMIT = 256;

    /**
     * @brief Records the sheet as it was before an edit.
     *
     * @param[in] _before  the sheet before the edit.
     * @param[in] _key     the edit's merge key; empty never merges.
     * @post   The redo stack is empty.
     */
    void record(
        const DSheet&      _before,
        const std::string& _key
    );

    /**
     * @brief Steps back: the current sheet goes onto the redo stack, and the
     *        last step comes back in its place.
     *
     * @param[in,out] _current  the current sheet.
     * @return whether there was a step; false leaves `_current` alone.
     */
    bool undo(
        DSheet& _current
    );

    /**
     * @brief Steps forward: the current sheet goes onto the undo stack, and the
     *        last step undone comes back.
     *
     * @param[in,out] _current  the current sheet.
     * @return whether there was a step; false leaves `_current` alone.
     */
    bool redo(
        DSheet& _current
    );

    /**
     * @brief Forgets the key, so that the next edit is a step of its own.
     */
    void seal();

    /**
     * @brief Forgets both stacks, and the key.
     */
    void clear();

    /**
     * @brief Says whether there is a step to undo.
     *
     * @return whether there is.
     */
    D_NODISCARD
    bool can_undo() const;

    /**
     * @brief Says whether there is a step to redo.
     *
     * @return whether there is.
     */
    D_NODISCARD
    bool can_redo() const;

    /**
     * @brief Says how many steps can be undone.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t depth() const;

private:
    std::vector<DSheet> m_undo;
    std::vector<DSheet> m_redo;
    std::string         m_key;
};

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_HISTORY_HPP
