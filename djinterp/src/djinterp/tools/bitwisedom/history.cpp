/*******************************************************************************
* djinterp [tools]                                                   history.cpp
*
* Undo and redo, as whole-sheet snapshots.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/history.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/history.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::move


namespace bitwisedom
{

/*
DHistory::record
  A new step empties the redo stack. Edits made under one key are one step, so
only the first of them is kept; the oldest step goes once there are more than
HISTORY_LIMIT.
*/
void DHistory::record(
    const DSheet&      _before,
    const std::string& _key
)
{
    m_redo.clear();

    // a run of edits with one key is one step
    if ( (!_key.empty())  &&
         (_key == m_key)  &&
         (!m_undo.empty()) )
    {
        return;
    }

    m_undo.push_back(_before);
    m_key = _key;

    // past the limit: the oldest step goes
    if (m_undo.size() > HISTORY_LIMIT)
    {
        m_undo.erase(m_undo.begin());
    }

    return;
}

/*
DHistory::undo
  std::move both ways, so that no sheet is copied: the current one onto the redo
stack, the last step into its place. The key is cleared, so the next edit starts
a step.
*/
bool DHistory::undo(
    DSheet& _current
)
{
    // nothing to undo
    if (m_undo.empty())
    {
        return false;
    }

    m_redo.push_back(std::move(_current));
    _current = std::move(m_undo.back());
    m_undo.pop_back();
    m_key.clear();

    return true;
}

/*
DHistory::redo
  undo's moves, with the stacks the other way round.
*/
bool DHistory::redo(
    DSheet& _current
)
{
    // nothing to redo
    if (m_redo.empty())
    {
        return false;
    }

    m_undo.push_back(std::move(_current));
    _current = std::move(m_redo.back());
    m_redo.pop_back();
    m_key.clear();

    return true;
}

/*
DHistory::seal
  m_key cleared.
*/
void DHistory::seal()
{
    m_key.clear();

    return;
}

/*
DHistory::clear
  Both stacks cleared, and m_key.
*/
void DHistory::clear()
{
    m_undo.clear();
    m_redo.clear();
    m_key.clear();

    return;
}

/*
DHistory::can_undo
  Whether the undo stack holds a step.
*/
bool DHistory::can_undo() const
{
    return !m_undo.empty();
}

/*
DHistory::can_redo
  Whether the redo stack holds a step.
*/
bool DHistory::can_redo() const
{
    return !m_redo.empty();
}

/*
DHistory::depth
  The undo stack's size.
*/
std::size_t DHistory::depth() const
{
    return m_undo.size();
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
