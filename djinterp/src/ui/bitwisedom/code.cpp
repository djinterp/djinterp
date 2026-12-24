/*******************************************************************************
* djinterp [tools]                                                      code.cpp
*
* The code view, and the registration of the application's elements.
*   The code view shows the generated header in the monospace font, lightly
* coloured: comments muted, directives in the accent, numbers warm, and
* every macro name in the colour of its row - so the header reads with the
* grid's colours - as far as that colour reads on the view: one too near
* the view's own is moved toward the text's, and a row with no fill has its
* names in the text's colour. Only the lines in view are laid out, through
* ImGui's list clipper; whether each line starts inside a block comment is
* worked out once per header, not per frame, and kept by the document's id.
*   The elements are registered with the uxoxo ImGui platform: the grid,
* the flow and code views, the add controls, and the dock space and its
* windows. Each renderer finds the document it draws by the "document" its
* element carries, as each frame is drawn - several sheets are open at
* once - and skips one closed since its interface was built.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/code.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/elements.hpp"  // corresponding header

// std
#include <algorithm>  // std::max
#include <cctype>     // std::isalnum, std::isalpha, std::isdigit
#include <cfloat>     // FLT_MIN
#include <cstdlib>    // std::atoi
#include <map>        // std::map
#include <string>     // std::string
#include <utility>    // std::move
#include <vector>     // std::vector
// imgui
#include <imgui.h>                  // ImGui
#include <imgui_internal.h>         // ImGuiWindow, ImFormatString, ImRect
#include <misc/cpp/imgui_stdlib.h>  // InputTextMultiline, std::string
// uxoxo
#include <uxoxo/cpp/templates/realize.hpp>  // set_renderer
// bitwisedom
#include "../../../inc/ui/bitwisedom/theme.hpp"  // to_u32, mono_font, legible


namespace bitwisedom
{
namespace gui
{

namespace
{

using uxoxo::element_node;
using uxoxo::element_type;
using uxoxo::handler_fn;
using uxoxo::option_set;
using uxoxo::platform::imgui_blueprint;
using uxoxo::platform::imgui_frame;
using uxoxo::platform::imgui_platform;

/**
 * @brief An application element's type: an archetype no backend knows, so only
 *        the window's own renderer draws it.
 *
 * @param[in] _name  the type's name, and its archetype's.
 * @param[in] _most  how many children it takes: 0, or -1 for any number.
 * @return the type, made on first use and kept for the program's life, so its
 *         address may be held.
 */
const element_type*
descriptor(
    const char* _name,
    int         _most = 0
)
{
    static std::map<std::string, element_type> table;

    auto found = table.find(_name);

    if (found == table.end())
    {
        found = table.emplace(_name,
                              element_type{ _name,
                                            _name,
                                            option_set{},
                                            0,
                                            _most,
                                            option_set{},
                                            handler_fn{} }).first;
    }

    return &found->second;
}

// DLineInfo
//   struct: one line of the header, and whether it begins in a comment.
struct DLineInfo
{
    std::size_t start   = 0;
    std::size_t length  = 0;
    bool        comment = false;
};

// DCodeCache
//   struct: the header's lines, and its names in the colours they are
// written in, for the document and the version they came from.
struct DCodeCache
{
    int                          document = -1;
    int                          version  = -1;
    std::vector<DLineInfo>       lines;
    std::map<std::string, ImU32> names;
};

/**
 * @brief The generated code's lines and coloured names, as last worked out.
 *
 * @return the cache, a function-local static.
 */
DCodeCache&
cache()
{
    static DCodeCache state;

    return state;
}

/**
 * @brief The code cache worked out again from a document's header, unless it
 *        was already worked out from this document at this version.
 *
 * @param[in] _model  the document, its header generated.
 *
 * Each line is kept as where it starts, how long it is, and whether it begins
 * inside a comment, so a line drawn alone is coloured as its context colours
 * it. Each name is kept in its row's colour, as far as that reads on the view's
 * ground; a theme or scheme changed is a version changed.
 */
void
refresh(
    const DModel& _model
)
{
    DCodeCache& state = cache();

    if ( (state.document == _model.id) &&
         (state.version == _model.version) )
    {
        return;
    }

    state.document = _model.id;
    state.version  = _model.version;
    state.lines.clear();
    state.names.clear();

    const std::string& text    = _model.header.text;
    std::size_t        start   = 0;
    bool               comment = false;

    while (start < text.size())
    {
        std::size_t end = text.find('\n',
                                    start);

        if (end == std::string::npos)
        {
            end = text.size();
        }

        state.lines.push_back(DLineInfo{ start, end - start, comment });

        // the comment state the next line begins in
        for (std::size_t i = start; i + 1 < end; ++i)
        {
            if ( (!comment)        &&
                 (text[i] == '/')  &&
                 (text[i + 1] == '/') )
            {
                break;
            }

            if ( (!comment)        &&
                 (text[i] == '/')  &&
                 (text[i + 1] == '*') )
            {
                comment = true;
                ++i;
            }
            else if ( (comment)         &&
                      (text[i] == '*')  &&
                      (text[i + 1] == '/') )
            {
                comment = false;
                ++i;
            }
        }

        start = end + 1;
    }

    // each name in its row's colour, as far as that reads on the view; a
    // row with no fill, in the text's. The view's ground is the frames',
    // and a theme or scheme changed is a version changed.
    const ImU32 ground = ImGui::GetColorU32(ImGuiCol_FrameBg);
    const ImU32 plain  = ImGui::GetColorU32(ImGuiCol_Text);

    for (const DResolvedRow& each : _model.res.rows)
    {
        if (each.kind == DRowKind::symbol)
        {
            state.names[each.full] = legible(each.colour,
                                             ground,
                                             plain);
        }
    }

    return;
}

/**
 * @brief Draws one run of a line in a colour, on the same line as the run
 *        before it.
 *
 * @param[in] _text    the run; an empty one draws nothing.
 * @param[in] _colour  its colour.
 */
void
piece(
    const std::string& _text,
    ImU32              _colour
)
{
    if (_text.empty())
    {
        return;
    }

    ImGui::PushStyleColor(ImGuiCol_Text,
                          _colour);
    ImGui::TextUnformatted(_text.c_str(),
                           _text.c_str() + _text.size());
    ImGui::PopStyleColor();
    ImGui::SameLine(0.0f,
                    0.0f);

    return;
}

/**
 * @brief Draws the plain text gathered so far, and lets it go.
 *
 * @param[in,out] _run    the text, cleared.
 * @param[in]     _plain  the text's own ink.
 */
void
flush_run(
    std::string& _run,
    ImU32        _plain
)
{
    piece(_run,
          _plain);
    _run.clear();

    return;
}

/**
 * @brief Where a run of a kind of character ends in a line: of letters, and of
 *        digits and underscores as asked.
 *
 * @param[in] _line         the line.
 * @param[in] _at           where the run begins.
 * @param[in] _digits       whether digits are in the run.
 * @param[in] _underscores  whether underscores are.
 * @return where the run ends.
 */
std::size_t
run_end(
    const std::string& _line,
    std::size_t        _at,
    bool               _digits,
    bool               _underscores
)
{
    std::size_t end = _at;

    while (end < _line.size())
    {
        const unsigned char each = static_cast<unsigned char>(_line[end]);
        const bool          in   = ( (std::isalpha(each))      ||
                                     ( (_digits) &&
                                       (std::isdigit(each)) )  ||
                                     ( (_underscores) &&
                                       (each == '_') ) );

        // past the run's last character
        if (!in)
        {
            break;
        }

        ++end;
    }

    return end;
}

/**
 * @brief Draws the part of a line inside a block comment, faded: through its
 *        close, or to the line's end.
 *
 * @param[in]     _line    the line.
 * @param[in]     _at      where the part begins.
 * @param[in]     _muted   the faded ink.
 * @param[in,out] _inside  cleared if the comment closes on the line.
 * @return where the line goes on.
 */
std::size_t
paint_comment(
    const std::string& _line,
    std::size_t        _at,
    ImU32              _muted,
    bool&              _inside
)
{
    const std::size_t close = _line.find("*/",
                                         _at);
    const std::size_t end   = (close == std::string::npos)
                                  ? _line.size()
                                  : close + 2;

    piece(_line.substr(_at,
                       end - _at),
          _muted);
    _inside = (close == std::string::npos);

    return end;
}

/**
 * @brief Draws a token of a line in its own ink, the plain text before it
 *        drawn first.
 *
 * @param[in]     _line   the line.
 * @param[in]     _at     where the token begins.
 * @param[in]     _end    where it ends.
 * @param[in,out] _run    the plain text gathered so far, drawn and cleared.
 * @param[in]     _plain  the text's own ink.
 * @param[in]     _ink    the token's.
 * @return where the line goes on: the token's end.
 */
std::size_t
paint_token(
    const std::string& _line,
    std::size_t        _at,
    std::size_t        _end,
    std::string&       _run,
    ImU32              _plain,
    ImU32              _ink
)
{
    flush_run(_run,
              _plain);
    piece(_line.substr(_at,
                       _end - _at),
          _ink);

    return _end;
}

/**
 * @brief Draws a word of a line - letters, digits and underscores: one of the
 *        sheet's names in its colour, the plain text before it drawn first;
 *        any other word, gathered as plain.
 *
 * @param[in]     _line   the line.
 * @param[in]     _at     where the word begins.
 * @param[in,out] _run    the plain text gathered so far.
 * @param[in]     _plain  the text's own ink.
 * @return where the line goes on: the word's end.
 */
std::size_t
paint_word(
    const std::string& _line,
    std::size_t        _at,
    std::string&       _run,
    ImU32              _plain
)
{
    const DCodeCache& state = cache();
    const std::size_t end   = run_end(_line,
                                      _at,
                                      true,
                                      true);
    const auto        found = state.names.find(_line.substr(_at,
                                                            end - _at));

    // one of the sheet's names
    if (found != state.names.end())
    {
        paint_token(_line,
                    _at,
                    end,
                    _run,
                    _plain,
                    found->second);
    }
    else
    {
        _run.append(_line,
                    _at,
                    end - _at);
    }

    return end;
}

/**
 * @brief The ink of the numbers in the generated code, as the view's ground
 *        reads it.
 *
 * @param[in] _model  the document, for its colours.
 * @return the ink.
 */
ImU32
number_ink(
    const DModel& _model
)
{
    return is_light(_model.shown.colours) ? IM_COL32(176,
                                                     96,
                                                     16,
                                                     255)
                                          : IM_COL32(242,
                                                     165,
                                                     65,
                                                     255);
}

/**
 * @brief Draws one line of the generated code, tokenized just enough to colour
 *        it: directives, numbers, comments and the sheet's names each in their
 *        own colour.
 *
 * @param[in] _model    the document, for its colours.
 * @param[in] _line     the line's text.
 * @param[in] _comment  whether the line begins inside a comment.
 */
void
paint_line(
    const DModel&      _model,
    const std::string& _line,
    bool               _comment
)
{
    const ImU32 plain     = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 muted     = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 directive = to_u32(_model.shown.colours.accent);
    const ImU32 number    = number_ink(_model);
    bool        inside    = _comment;
    std::size_t at        = 0;
    std::string run;

    while (at < _line.size())
    {
        // inside a block comment
        if (inside)
        {
            at = paint_comment(_line,
                               at,
                               muted,
                               inside);

            continue;
        }

        const char each = _line[at];

        // a comment: a line comment, the rest of the line; a block
        // comment, opened
        if ( (each == '/')            &&
             (at + 1 < _line.size())  &&
             ( (_line[at + 1] == '/') ||
               (_line[at + 1] == '*') ) )
        {
            flush_run(run,
                      plain);

            if (_line[at + 1] == '/')
            {
                piece(_line.substr(at),
                      muted);

                break;
            }

            inside = true;

            continue;
        }

        // a directive, first on its line
        if ( (each == '#') &&
             (run.find_first_not_of(' ') == std::string::npos) )
        {
            at = paint_token(_line,
                             at,
                             run_end(_line,
                                     at + 1,
                                     false,
                                     false),
                             run,
                             plain,
                             directive);

            continue;
        }

        // a word
        if ( (std::isalpha(static_cast<unsigned char>(each))) ||
             (each == '_') )
        {
            at = paint_word(_line,
                            at,
                            run,
                            plain);

            continue;
        }

        // a number
        if (std::isdigit(static_cast<unsigned char>(each)))
        {
            at = paint_token(_line,
                             at,
                             run_end(_line,
                                     at,
                                     true,
                                     false),
                             run,
                             plain,
                             number);

            continue;
        }

        run += each;
        ++at;
    }

    flush_run(run,
              plain);
    ImGui::NewLine();

    return;
}

}  // anonymous namespace

/*
draw_code
  The generated code, from a cache refreshed when the sheet has changed, drawn
through a list clipper: only the lines in view are laid out, however long the
header.
*/
void
draw_code(
    DModel&       _model,
    imgui_frame& /*_frame*/
)
{
    refresh(_model);

    const DCodeCache& state = cache();

    ImGui::PushStyleColor(ImGuiCol_ChildBg,
                          ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));

    if (ImGui::BeginChild("##code",
                          ImVec2(0.0f,
                                 0.0f),
                          ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_HorizontalScrollbar))
    {
        ImGui::PushFont(mono_font(),
                        0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                            ImVec2(0.0f,
                                   1.0f));

        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(state.lines.size()));

        while (clipper.Step())
        {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
            {
                const DLineInfo& each =
                    state.lines[static_cast<std::size_t>(i)];

                paint_line(_model,
                           _model.header.text.substr(each.start,
                                                     each.length),
                           each.comment);
            }
        }

        ImGui::PopStyleVar();
        ImGui::PopFont();
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();

    return;
}

namespace
{

// DLineNote
//   struct: what the preprocessor said of one line of a definition file:
// that it could not read it - the line does nothing - or only assumed
// something of it.
struct DLineNote
{
    bool        broken = true;
    std::string text;
};

/**
 * @brief A definition file's notes, by the line each names.
 *
 * @param[in] _model  the document, resolved.
 * @param[in] _index  the definition file's place among the sheet's.
 * @return each line's notes, by its number from 1: a note's text after "line
 *         N:", and whether it is one the preprocessor could not read; a note
 *         that names no line is left out, and an index past the files gives
 *         none.
 */
std::map<int, std::vector<DLineNote>>
line_notes(
    const DModel& _model,
    std::size_t   _index
)
{
    std::map<int, std::vector<DLineNote>> out;

    if (_index >= _model.res.definition_notes.size())
    {
        return out;
    }

    for (const std::string& each : _model.res.definition_notes[_index])
    {
        if (each.compare(0,
                         5,
                         "line ") != 0)
        {
            continue;
        }

        const int number = std::atoi(each.c_str() + 5);

        if (number <= 0)
        {
            continue;
        }

        const std::size_t colon  = each.find(':');
        const bool        spaced = ( (colon != std::string::npos)  &&
                                     (colon + 1 < each.size())     &&
                                     (each[colon + 1] == ' ') );
        DLineNote         made;

        // what follows the colon, less the space after it
        made.text   = (colon == std::string::npos)
                          ? each
                          : each.substr(colon + 1 + (spaced ? 1 : 0));
        made.broken = (each.find("read as taken") == std::string::npos);
        out[number].push_back(std::move(made));
    }

    return out;
}

/**
 * @brief Draws a wavy line under text.
 *
 * @param[in,out] _list    the draw list to draw it in.
 * @param[in]     _from    where it begins, across.
 * @param[in]     _to      where it ends, across.
 * @param[in]     _y       the height it waves about.
 * @param[in]     _broken  red where the line does nothing, else amber, where
 *                         something was only assumed of it.
 */
void
squiggle(
    ImDrawList* _list,
    float       _from,
    float       _to,
    float       _y,
    bool        _broken
)
{
    const ImU32      colour = _broken ? IM_COL32(240,
                                                 80,
                                                 72,
                                                 255)
                                      : IM_COL32(232,
                                                 170,
                                                 60,
                                                 220);
    const float      step   = 3.0f * std::max(1.0f,
                                              ui_scale());
    const float      rise   = 1.5f * std::max(1.0f,
                                              ui_scale());
    ImVector<ImVec2> points;

    for (float x = _from; x <= _to; x += step)
    {
        points.push_back(ImVec2(x,
                                _y + ( ((points.Size % 2) == 0) ? rise
                                                                : -rise)));
    }

    if (points.Size >= 2)
    {
        _list->AddPolyline(points.Data,
                           points.Size,
                           colour,
                           ImDrawFlags_None,
                           1.0f);
    }

    return;
}

/**
 * @brief The notes of the line the mouse is on, as its tooltip: each one "not
 *        read: " or "assumed: " and its text.
 *
 * @param[in] _notes  the line's notes.
 */
void
noted_tip(
    const std::vector<DLineNote>& _notes
)
{
    std::string text;

    for (const DLineNote& each : _notes)
    {
        text += (text.empty() ? "" : "\n") +
                std::string(each.broken ? "not read: " : "assumed: ") +
                each.text;
    }

    ImGui::SetTooltip("%s",
                      text.c_str());

    return;
}

// DLineRead
//   struct: how a line of a definition file reads: as a directive - or a
// directive's continuation - or not, and as a comment or not.
struct DLineRead
{
    bool directive = false;
    bool comment   = false;
};

/**
 * @brief Whether one of a line's notes says the preprocessor could not read
 *        it.
 *
 * @param[in] _notes  the line's notes.
 * @return `true` if one does.
 */
bool
any_broken(
    const std::vector<DLineNote>& _notes
)
{
    bool red = false;

    for (const DLineNote& one : _notes)
    {
        red = ( (red) ||
                (one.broken) );
    }

    return red;
}

/**
 * @brief Posts an action with a definition file's place among the sheet's.
 *
 * @param[in,out] _frame   the frame, posted to.
 * @param[in]     _action  the action.
 * @param[in]     _index   the file's place.
 */
void
post_index(
    imgui_frame& _frame,
    const char*  _action,
    std::size_t  _index
)
{
    option_set request;

    request.set("value",
                static_cast<long>(_index));
    _frame.post(_action,
                std::move(request));

    return;
}

/**
 * @brief A definition file's view's heading: its path; Edit, or Done; how
 *        many of its notes say a line cannot be read; and, read, whether its
 *        other code is shown.
 *
 * @param[in,out] _frame    the frame, posted to.
 * @param[in]     _index    the file's place among the sheet's.
 * @param[in]     _source   the file.
 * @param[in]     _editing  whether the view is its editor.
 * @param[in]     _notes    its notes, by line.
 */
void
definitions_heading(
    imgui_frame&                                 _frame,
    std::size_t                                  _index,
    const DDefinitionSource&                     _source,
    bool                                         _editing,
    const std::map<int, std::vector<DLineNote>>& _notes
)
{
    int broken = 0;

    for (const auto& each : _notes)
    {
        for (const DLineNote& one : each.second)
        {
            broken += one.broken ? 1 : 0;
        }
    }

    ImGui::TextDisabled("Imported: %s",
                        _source.path.c_str());
    ImGui::SameLine();

    if (ImGui::SmallButton(_editing ? "Done##edit" : "Edit##edit"))
    {
        post_index(_frame,
                   "definitions.edit",
                   _index);
    }

    ImGui::SameLine();

    // what the preprocessor could not read
    if (broken > 0)
    {
        ImGui::TextColored(ImVec4(0.94f,
                                  0.36f,
                                  0.33f,
                                  1.0f),
                           "%d line(s) the preprocessor cannot read, "
                           "underlined: they do nothing",
                           broken);
    }
    else
    {
        ImGui::TextDisabled("every directive read");
    }

    // read: whether its other code is shown
    if (!_editing)
    {
        ImGui::SameLine();
        ImGui::TextDisabled("(non-preprocessor/comment code %s)",
                            _source.show_other ? "visible" : "hidden");
    }

    return;
}

/**
 * @brief Underlines a line of the editor that has notes, where it lies in
 *        the field's own scrolling; the mouse on it says what they are.
 *
 * @param[in] _list    the list drawn into, clipped to the field.
 * @param[in] _row     the line's text.
 * @param[in] _number  the line's number, from 1.
 * @param[in] _box     the field.
 * @param[in] _scroll  the field's scrolling.
 * @param[in] _notes   the line's notes.
 */
void
editor_underline(
    ImDrawList*                   _list,
    const std::string&            _row,
    int                           _number,
    const ImRect&                 _box,
    const ImVec2&                 _scroll,
    const std::vector<DLineNote>& _notes
)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float       line  = ImGui::GetFontSize();
    const ImVec2      mouse = ImGui::GetMousePos();
    const std::size_t first = _row.find_first_not_of(" \t\r");
    const float       left  = _box.Min.x + style.FramePadding.x - _scroll.x;
    const float       top   = _box.Min.y + style.FramePadding.y +
                              static_cast<float>(_number - 1) * line -
                              _scroll.y;
    const float       from  = left +
        ( (first == std::string::npos)
              ? 0.0f
              : ImGui::CalcTextSize(_row.c_str(),
                                    _row.c_str() + first).x );
    const float       to    = left +
        std::max(ImGui::CalcTextSize(_row.c_str()).x,
                 (from - left) + line);

    squiggle(_list,
             from,
             to,
             top + line - 2.0f * std::max(1.0f,
                                          ui_scale()),
             any_broken(_notes));

    // the mouse on it, not dragging
    if ( (mouse.y >= top)        &&
         (mouse.y < top + line)  &&
         (_box.Contains(mouse))  &&
         (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) )
    {
        noted_tip(_notes);
    }

    return;
}

/**
 * @brief A definition file's view as an editor of its whole text, each change
 *        posted; the underlines drawn over it where its lines lie in the
 *        field's own scrolling.
 *
 * @param[in,out] _frame  the frame, posted to.
 * @param[in]     _index  the file's place among the sheet's.
 * @param[in]     _text   its text.
 * @param[in]     _notes  its notes, by line.
 */
void
definitions_editor(
    imgui_frame&                                 _frame,
    std::size_t                                  _index,
    const std::string&                           _text,
    const std::map<int, std::vector<DLineNote>>& _notes
)
{
    std::string text = _text;

    ImGui::PushFont(mono_font(),
                    0.0f);

    const bool changed = ImGui::InputTextMultiline(
        "##definition.text",
        &text,
        ImVec2(-FLT_MIN,
               -FLT_MIN),
        ImGuiInputTextFlags_AllowTabInput);
    const ImRect  box(ImGui::GetItemRectMin(),
                      ImGui::GetItemRectMax());
    const ImGuiID field = ImGui::GetItemID();

    if (changed)
    {
        option_set request;

        request.set("value",
                    static_cast<long>(_index));
        request.set("text",
                    text);
        _frame.post("definitions.text",
                    std::move(request));
    }

    // the field's own window, scrolled as it is
    ImGuiWindow* parent = ImGui::GetCurrentWindow();
    char         named[512];  // filled before it is read

    ImFormatString(named,
                   IM_ARRAYSIZE(named),
                   "%s/%s_%08X",
                   parent->Name,
                   "##definition.text",
                   field);

    const ImGuiWindow* inside = ImGui::FindWindowByName(named);
    const ImVec2       scroll = (inside != nullptr) ? inside->Scroll
                                                    : ImVec2(0.0f,
                                                             0.0f);
    ImDrawList*        list   = ImGui::GetWindowDrawList();
    std::size_t        at     = 0;
    int                number = 1;

    list->PushClipRect(box.Min,
                       box.Max,
                       true);

    while (at <= text.size())
    {
        std::size_t end = text.find('\n',
                                    at);

        if (end == std::string::npos)
        {
            end = text.size();
        }

        const auto found = _notes.find(number);

        // a line with notes
        if (found != _notes.end())
        {
            editor_underline(list,
                             text.substr(at,
                                         end - at),
                             number,
                             box,
                             scroll,
                             found->second);
        }

        if (end == text.size())
        {
            break;
        }

        at = end + 1;
        ++number;
    }

    list->PopClipRect();
    ImGui::PopFont();

    return;
}

/**
 * @brief How a line of a definition file reads, from where the line before
 *        it left off: a '#' inside a block comment is not a directive.
 *
 * @param[in]     _line           the line.
 * @param[in,out] _continuation   whether the line before it continues a
 *                                directive; then whether this one does.
 * @param[in,out] _block_comment  whether it begins inside a block comment;
 *                                then whether the next one does.
 * @return how it reads.
 */
DLineRead
read_line(
    const std::string& _line,
    bool&              _continuation,
    bool&              _block_comment
)
{
    const std::size_t first = _line.find_first_not_of(" \t\r");
    const std::size_t last  = _line.find_last_not_of(" \t\r");
    DLineRead         read;

    read.directive = ( (!_block_comment) &&
                       ( ( (first != std::string::npos) &&
                           (_line[first] == '#') ) ||
                         (_continuation) ) );
    read.comment   = ( (_block_comment) ||
                       ( (first != std::string::npos) &&
                         ( (_line.compare(first,
                                          2,
                                          "//") == 0)  ||
                           (_line.compare(first,
                                          2,
                                          "/*") == 0)  ||
                           (_line.compare(first,
                                          1,
                                          "*") == 0) ) ) );
    _continuation  = ( (read.directive)             &&
                       (last != std::string::npos)  &&
                       (_line[last] == '\\') );

    // a block comment opened, or closed
    if (_line.find("/*") != std::string::npos)
    {
        _block_comment = true;
    }

    if (_line.find("*/") != std::string::npos)
    {
        _block_comment = false;
    }

    return read;
}

/**
 * @brief The small expander before a definition file's other code: + while
 *        it is collapsed, - while it is shown; a press posts the toggle.
 *
 * @param[in,out] _frame  the frame, posted to.
 * @param[in]     _index  the file's place among the sheet's.
 * @param[in]     _shown  whether the other code is shown.
 */
void
other_expander(
    imgui_frame& _frame,
    std::size_t  _index,
    bool         _shown
)
{
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(1.0f,
                               0.0f));
    ImGui::PushFont(nullptr,
                    font_base() * 0.70f);

    if (ImGui::SmallButton(_shown ? "-##other" : "+##other"))
    {
        post_index(_frame,
                   "definitions.toggle",
                   _index);
    }

    ImGui::PopFont();
    ImGui::PopStyleVar();
    ImGui::SameLine();
    ImGui::TextDisabled(_shown ? "other code/comments (expanded)"
                               : "other code/comments (collapsed)");

    return;
}

/**
 * @brief Underlines a line of the file read that has notes, from its first
 *        character; the mouse on it says what they are.
 *
 * @param[in] _line   the line, just drawn.
 * @param[in] _notes  its notes.
 */
void
read_underline(
    const std::string&            _line,
    const std::vector<DLineNote>& _notes
)
{
    const std::size_t first = _line.find_first_not_of(" \t\r");
    const ImVec2      low   = ImGui::GetItemRectMin();
    const ImVec2      high  = ImGui::GetItemRectMax();
    const float       from  = low.x +
        ( (first == std::string::npos)
              ? 0.0f
              : ImGui::CalcTextSize(_line.c_str(),
                                    _line.c_str() + first).x );

    squiggle(ImGui::GetWindowDrawList(),
             from,
             std::max(high.x,
                      from + ImGui::GetFontSize()),
             high.y - 1.0f,
             any_broken(_notes));

    if (ImGui::IsItemHovered())
    {
        noted_tip(_notes);
    }

    return;
}

/**
 * @brief A definition file's view read: its directives in the text's own ink,
 *        the rest behind a small expander, faded when shown; each line with
 *        notes underlined.
 *
 * @param[in,out] _frame   the frame, posted to.
 * @param[in]     _index   the file's place among the sheet's.
 * @param[in]     _source  the file.
 * @param[in]     _notes   its notes, by line.
 */
void
definitions_read(
    imgui_frame&                                 _frame,
    std::size_t                                  _index,
    const DDefinitionSource&                     _source,
    const std::map<int, std::vector<DLineNote>>& _notes
)
{
    const std::string& text          = _source.text;
    std::size_t        at            = 0;
    int                number        = 0;
    bool               continuation  = false;
    bool               block_comment = false;
    bool               expander      = false;

    ImGui::PushFont(mono_font(),
                    0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                        ImVec2(0.0f,
                               1.0f));

    while (at < text.size())
    {
        std::size_t end = text.find('\n',
                                    at);

        if (end == std::string::npos)
        {
            end = text.size();
        }

        const std::string line = text.substr(at,
                                             end - at);
        const DLineRead   read = read_line(line,
                                           continuation,
                                           block_comment);

        at = (end == text.size()) ? end : end + 1;
        ++number;

        const auto noted = _notes.find(number);

        // other code, collapsed: the expander alone, once
        if ( (!read.directive)      &&
             (!_source.show_other)  &&
             (noted == _notes.end()) )
        {
            if (!expander)
            {
                other_expander(_frame,
                               _index,
                               false);
                expander = true;
            }

            continue;
        }

        // other code, shown: the expander before the first of it
        if ( (!read.directive)     &&
             (_source.show_other)  &&
             (!expander) )
        {
            other_expander(_frame,
                           _index,
                           true);
            expander = true;
        }

        ImGui::PushStyleColor(ImGuiCol_Text,
                              ( (!read.directive) ||
                                (read.comment) )
                                  ? ImGui::GetStyleColorVec4(
                                        ImGuiCol_TextDisabled)
                                  : ImGui::GetStyleColorVec4(ImGuiCol_Text));
        ImGui::TextUnformatted(line.c_str());
        ImGui::PopStyleColor();

        // what the preprocessor could not read, or assumed: underlined
        if (noted != _notes.end())
        {
            read_underline(line,
                           noted->second);
        }
    }

    ImGui::PopStyleVar();
    ImGui::PopFont();

    return;
}

}  // anonymous namespace

/**
 * @brief Draws an imported definition file: read, or as an editor of its whole
 *        text.
 *
 * @param[in,out] _model  the document.
 * @param[in,out] _frame  the frame, to post the view's events to.
 * @param[in]     _index  the file's place among the sheet's; one past them
 *                        draws nothing.
 *
 * Its directives are drawn in the text's own ink, and the rest - code, comments
 * - behind a small expander, faded when shown. What the preprocessor could not
 * read is underlined in red, and does nothing; what it only assumed, in amber;
 * the mouse on one says what. Edit turns the view into an editor of the whole
 * text, each change a step to undo, the underlines kept over it; Done turns it
 * back.
 */
void
draw_definitions(
    DModel&      _model,
    imgui_frame& _frame,
    std::size_t  _index
)
{
    if (_index >= _model.doc.definitions.size())
    {
        return;
    }

    const DDefinitionSource& source  = _model.doc.definitions[_index];
    const auto               notes   = line_notes(_model,
                                                  _index);
    const bool               editing =
        (_model.ui.definition_editing == static_cast<int>(_index));

    ImGui::PushID(static_cast<int>(_index));
    definitions_heading(_frame,
                        _index,
                        source,
                        editing,
                        notes);
    ImGui::Separator();

    // the editor: the whole text; or the file read
    if (editing)
    {
        definitions_editor(_frame,
                           _index,
                           source.text,
                           notes);
    }
    else
    {
        if (ImGui::BeginChild("##imported_code",
                              ImVec2(0,
                                     0),
                              ImGuiChildFlags_None,
                              ImGuiWindowFlags_HorizontalScrollbar))
        {
            definitions_read(_frame,
                             _index,
                             source,
                             notes);
        }

        ImGui::EndChild();
    }

    ImGui::PopID();

    return;
}

/*
definition_view
  An element of the descriptor its renderer is registered under, for an imported
definition file's view; it has no children.
*/
uxoxo::element_template
definition_view(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.definition_view"),
                               _attrs,
                               {});
}

/*
bit_grid
  An element of the descriptor its renderer is registered under, for the bit
grid; it has no children.
*/
uxoxo::element_template
bit_grid(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.bit_grid"),
                               _attrs,
                               {});
}

/*
flow_view
  An element of the descriptor its renderer is registered under, for the flow
view; it has no children.
*/
uxoxo::element_template
flow_view(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.flow_view"),
                               _attrs,
                               {});
}

/*
code_view
  An element of the descriptor its renderer is registered under, for the
generated code's view; it has no children.
*/
uxoxo::element_template
code_view(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.code_view"),
                               _attrs,
                               {});
}

/*
add_new_button
  An element of the descriptor its renderer is registered under, for the Add new
button; it has no children.
*/
uxoxo::element_template
add_new_button(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.add_new"),
                               _attrs,
                               {});
}

/*
add_child_field
  The parent's id goes into the attributes as their value, which the renderer
posts with what is typed.
*/
uxoxo::element_template
add_child_field(
    long       _parent,
    option_set _attrs
)
{
    _attrs.set("value",
               _parent);

    return uxoxo::make_element(descriptor("bitwisedom.add_child"),
                               _attrs,
                               {});
}

/*
action_list
  An element of the descriptor its renderer is registered under, for the action
list; it has no children.
*/
uxoxo::element_template
action_list(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.action_list"),
                               _attrs,
                               {});
}

/*
status_bar
  An element of the descriptor its renderer is registered under, for the status
bar; it has no children.
*/
uxoxo::element_template
status_bar(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.status_bar"),
                               _attrs,
                               {});
}

/*
add_control
  An element of the descriptor its renderer is registered under, for the add
control; it has no children.
*/
uxoxo::element_template
add_control(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.add_control"),
                               _attrs,
                               {});
}

/*
dock_space
  An element of the descriptor its renderer is registered under, for the dock
space; it has no children.
*/
uxoxo::element_template
dock_space(
    option_set _attrs
)
{
    return uxoxo::make_element(descriptor("bitwisedom.dock_space"),
                               _attrs,
                               {});
}

/*
dock_window
  The key and title go into the attributes; the descriptor takes any number of
children, the window's items.
*/
uxoxo::element_template
dock_window(
    const std::string& _key,
    const std::string& _title,
    DElementList       _items,
    option_set         _attrs
)
{
    _attrs.set("key",
               _key);
    _attrs.set("title",
               _title);

    return uxoxo::make_element(descriptor("bitwisedom.dock_window",
                                          -1),
                               _attrs,
                               std::move(_items));
}

/*
menu_bar_rest
  The trailing items follow the leading ones as one list of children; the
attributes count the trailing ones, which the renderer right-aligns.
*/
uxoxo::element_template
menu_bar_rest(
    DElementList _leading,
    DElementList _trailing,
    option_set   _attrs
)
{
    _attrs.set("trailing",
               static_cast<long>(_trailing.size()));

    for (uxoxo::element_template& each : _trailing)
    {
        _leading.push_back(std::move(each));
    }

    return uxoxo::make_element(descriptor("bitwisedom.menu_bar_rest",
                                          -1),
                               _attrs,
                               std::move(_leading));
}

/*
register_renderers
  Each renderer finds the document it draws when the frame runs, by the id
its element carries - the one in front, for none - so the blueprint it
returns, rebuilt with the rest of the interface, always draws a document
as it is now, and nothing for one closed since.
  Long on purpose: a table of the renderers, an entry each.
*/
void
register_renderers(
    DDocumentSource _documents,
    DActionsSource  _actions
)
{
    // which
    //   the document an element's attributes name.
    auto which = [](const option_set& _attrs)
    {
        return static_cast<int>(_attrs.as_long("document",
                                               0));
    };

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.bit_grid"),
        [_documents, which](const element_node<imgui_blueprint>& _node)
        {
            const int         id     = which(_node.attrs);
            const std::string window =
                _node.attrs.as_string("preview_window",
                                      "");
            const bool        front  = _node.attrs.as_bool("front",
                                                           true);

            return imgui_blueprint{
                [_documents, id, window, front](imgui_frame& _frame)
                {
                    DModel* state = _documents(id);

                    if (state == nullptr)
                    {
                        return;
                    }

                    // the operation's preview shows while its window is
                    // in view; a row is dropped only on the sheet in front
                    state->ui.preview_shown = ( (!window.empty()) &&
                                                (window_seen(window)) );
                    state->ui.in_front      = front;
                    draw_grid(*state,
                              _frame);
                },
                std::string(),
                _node.attrs.as_string("key",
                                      "grid") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.flow_view"),
        [_documents, which](const element_node<imgui_blueprint>& _node)
        {
            const int   id     = which(_node.attrs);
            const float height =
                static_cast<float>(_node.attrs.as_double("height",
                                                         120.0));

            return imgui_blueprint{
                [_documents, id, height](imgui_frame& _frame)
                {
                    if (DModel* const state = _documents(id))
                    {
                        draw_flow(*state,
                                  _frame,
                                  height);
                    }
                },
                std::string(),
                _node.attrs.as_string("key",
                                      "flow") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.code_view"),
        [_documents, which](const element_node<imgui_blueprint>& _node)
        {
            const int id = which(_node.attrs);

            return imgui_blueprint{
                [_documents, id](imgui_frame& _frame)
                {
                    if (DModel* const state = _documents(id))
                    {
                        draw_code(*state,
                                  _frame);
                    }
                },
                std::string(),
                _node.attrs.as_string("key",
                                      "code") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.definition_view"),
        [_documents, which](const element_node<imgui_blueprint>& _node)
        {
            const int         id    = which(_node.attrs);
            const std::size_t index = static_cast<std::size_t>(
                _node.attrs.as_long("value",
                                    0));

            return imgui_blueprint{
                [_documents, id, index](imgui_frame& _frame)
                {
                    if (DModel* const state = _documents(id))
                    {
                        draw_definitions(*state,
                                         _frame,
                                         index);
                    }
                },
                std::string(),
                _node.attrs.as_string("key",
                                      "definition") };
        });

    // the docking draws from its attributes, and a window from its
    // children too
    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.dock_space"),
        [](const element_node<imgui_blueprint>& _node)
        {
            const option_set attrs = _node.attrs;

            return imgui_blueprint{
                [attrs](imgui_frame& _frame)
                {
                    draw_dock_space(attrs,
                                    _frame);
                },
                std::string(),
                attrs.as_string("key",
                                "") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.dock_window",
                   -1),
        [](const element_node<imgui_blueprint>& _node)
        {
            const option_set     attrs    = _node.attrs;
            const DBlueprintList children = _node.children;

            return imgui_blueprint{
                [attrs, children](imgui_frame& _frame)
                {
                    draw_dock_window(attrs,
                                     children,
                                     _frame);
                },
                attrs.as_string("title",
                                ""),
                attrs.as_string("key",
                                "") };
        });

    // the controls draw from their attributes alone, and the menu bar's
    // rest from its children too
    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.add_new"),
        [](const element_node<imgui_blueprint>& _node)
        {
            const option_set attrs = _node.attrs;

            return imgui_blueprint{
                [attrs](imgui_frame& _frame)
                {
                    draw_add_new(attrs,
                                 _frame);
                },
                std::string(ADD_NEW_LABEL),
                attrs.as_string("key",
                                "") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.add_control"),
        [](const element_node<imgui_blueprint>& _node)
        {
            const option_set attrs = _node.attrs;

            return imgui_blueprint{
                [attrs](imgui_frame& _frame)
                {
                    draw_add_control(attrs,
                                     _frame);
                },
                std::string("Add"),
                attrs.as_string("key",
                                "") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.action_list"),
        [_actions](const element_node<imgui_blueprint>& _node)
        {
            return imgui_blueprint{
                [_actions](imgui_frame&)
                {
                    const std::vector<DActionEntry>* const actions =
                        _actions ? _actions() : nullptr;

                    if (actions != nullptr)
                    {
                        draw_action_list(*actions);
                    }
                },
                std::string(),
                _node.attrs.as_string("key",
                                      "") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.status_bar"),
        [](const element_node<imgui_blueprint>& _node)
        {
            const option_set attrs = _node.attrs;

            return imgui_blueprint{
                [attrs](imgui_frame& _frame)
                {
                    draw_status_bar(attrs,
                                    _frame);
                },
                std::string(),
                attrs.as_string("key",
                                "") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.add_child"),
        [](const element_node<imgui_blueprint>& _node)
        {
            const option_set attrs = _node.attrs;

            return imgui_blueprint{
                [attrs](imgui_frame& _frame)
                {
                    draw_add_child(attrs,
                                   _frame);
                },
                std::string(),
                attrs.as_string("key",
                                "") };
        });

    uxoxo::set_renderer<imgui_platform>(
        descriptor("bitwisedom.menu_bar_rest",
                   -1),
        [](const element_node<imgui_blueprint>& _node)
        {
            const option_set     attrs    = _node.attrs;
            const DBlueprintList children = _node.children;

            return imgui_blueprint{
                [attrs, children](imgui_frame& _frame)
                {
                    draw_menu_bar_rest(attrs,
                                       children,
                                       _frame);
                },
                std::string(),
                attrs.as_string("key",
                                "") };
        });

    return;
}

}  // namespace gui
}  // namespace bitwisedom
