/*******************************************************************************
* djinterp [tools]                                                      heat.cpp
*
* Building a run's heat space from its trace, and reading it back.
*   One pass over the trace does everything: each step is counted at its cell,
* an arrival is counted whenever the cell differs from the previous step's, and
* the call stack is replayed - CALL pushes a frame, RETURN pops one, and a
* backtrack pops frames until the depth matches the next step's - recording at
* every step the innermost frame open as it runs. The end-of-input gate belongs
* to no rule, so its steps are not counted and it ends any stay in a cell.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/vparse/heat.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/vparse/heat.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // the floor the header has
// std
#include <algorithm>  // std::max, std::min, std::reverse, std::sort
#include <cstdio>     // std::snprintf
#include <map>        // std::map
// djinterp
#include "djinterp/tools/ui/export/svg.hpp"          // field_svg
#include "djinterp/tools/ui/export/svg_options.hpp"  // DSvgOptions
#include "djinterp/tools/ui/lenses/heatmap.hpp"      // heatmap_lens
// re_std
#include "re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


namespace vparse
{
namespace workbench
{

namespace
{

// the widest map drawn a column per character; longer inputs share columns
constexpr std::size_t max_columns = 160;

// rgba_of
//   a 0xRRGGBB colour at opacity _alpha.
ui::DRgba rgba_of(
    unsigned _hex,
    float    _alpha = 1.0f
)
{
    return ui::DRgba(static_cast<float>((_hex >> 16) & 0xFF) / 255.0f,
                     static_cast<float>((_hex >> 8) & 0xFF) / 255.0f,
                     static_cast<float>(_hex & 0xFF) / 255.0f,
                     _alpha);
}

// owner_rows
//   per program address, the row of the rule whose code it is; -1 in the
// end-of-input gate.
std::vector<int> owner_rows(
    const DRunRecord& _run
)
{
    const int                  rules =
        static_cast<int>(_run.m_rule_names.size());
    std::map<std::string, int> index;

    for (int i = 0; i < rules; ++i)
    {
        index[_run.m_rule_names[static_cast<std::size_t>(i)]] = i;
    }

    std::vector<int> owner(_run.m_program.size(), -1);
    int              row = -1;

    for (std::size_t at = 0; at < _run.m_program.size(); ++at)
    {
        const auto hit = (at < _run.m_entry.size())
                         ? index.find(_run.m_entry[at])
                         : index.end();

        // a rule's first address starts its rows; the start rule is on top
        if (hit != index.end())
        {
            row = rules - 1 - hit->second;
        }

        owner[at] = row;
    }

    return owner;
}

// where
//   a cell's column as text: the character there and its line:column, or
// the range of characters a shared column covers.
std::string where(
    const DHeatSpace& _space,
    const DRunRecord& _run,
    int               _col
)
{
    const std::string& input = _run.m_request.m_input;
    const std::size_t  from  = static_cast<std::size_t>(_col) * _space.m_bucket;

    if (_space.m_bucket == 1)
    {
        const std::pair<int, int> at = line_col(input, static_cast<int>(from));

        return std::to_string(at.first) + ":" + std::to_string(at.second);
    }

    const std::size_t to = std::min(from + _space.m_bucket,
                                    input.size() + 1) - 1;

    return "chars " + std::to_string(from) + "-" + std::to_string(to);
}

// text_at
//   the input a cell's column covers, escaped and kept short.
std::string text_at(
    const DHeatSpace& _space,
    const DRunRecord& _run,
    int               _col
)
{
    const std::string& input = _run.m_request.m_input;
    const std::size_t  from  = static_cast<std::size_t>(_col) * _space.m_bucket;

    if (from >= input.size())
    {
        return "end";
    }

    const std::string text = escape(input.substr(from, _space.m_bucket));

    return (text.size() > 16) ? text.substr(0, 15) + "~" : text;
}

// add_frontier
//   marks, in _overlay, where a failed run got furthest: the innermost rule
// at the furthest position.
void add_frontier(
    ui::DFieldOverlay& _overlay,
    const DHeatSpace&  _space,
    const DRunRecord&  _run
)
{
    const DParsePass& rec = _run.m_recognition;

    // only a run that failed has a frontier worth marking
    if ( (!rec.m_ran)              ||
         (rec.m_matched)           ||
         (rec.m_far.m_offset < 0)  ||
         (rec.m_far.m_stack.empty()) )
    {
        return;
    }

    const std::string& rule = rec.m_far.m_stack.back();

    for (std::size_t r = 0; r < _space.m_rows.size(); ++r)
    {
        if (_space.m_rows[r] == rule)
        {
            ui::DFieldMark mark;
            mark.cell.col  = static_cast<re_std::uint32_t>(
                static_cast<std::size_t>(rec.m_far.m_offset) / _space.m_bucket);
            mark.cell.row  = static_cast<re_std::uint32_t>(r);
            mark.color     = rgba_of(0xB42318);
            mark.thickness = 2.0;
            _overlay.marks.push_back(mark);

            return;
        }
    }

    return;
}

// row_of
//   function: the row of the rule whose code holds an address; -1 for an
// address no rule owns.
int row_of(
    const std::vector<int>& _owner,
    int                     _ip
)
{
    return ( (_ip >= 0) &&
             (static_cast<std::size_t>(_ip) < _owner.size()) )
           ? _owner[static_cast<std::size_t>(_ip)]
           : -1;
}

// position_axis
//   function: the input position axis, a column a bucket of positions; one
// character a column reads as the character itself.
ui::DAxis position_axis(
    const std::string& _input,
    std::size_t        _bucket,
    std::size_t        _cols
)
{
    const std::size_t positions = _input.size() + 1;
    ui::DAxis         x;

    x.name = "input position";
    x.kind = ui::DAxisKind::discrete;

    // each column's label
    for (std::size_t c = 0; c < _cols; ++c)
    {
        const std::size_t from = c * _bucket;
        const std::size_t to   = std::min(from + _bucket, positions) - 1;

        // one character per column reads as the character itself
        if (_bucket == 1)
        {
            x.labels.push_back((from < _input.size())
                                   ? escape(_input.substr(from, 1))
                                   : std::string("end"));
        }
        else
        {
            x.labels.push_back(std::to_string(from) + "-" +
                               std::to_string(to));
        }
    }

    return x;
}

// next_top
//   function: the innermost frame open after step `_k`: a CALL opens a
// frame, and so does a MEMO the memo did not answer, which the next step
// shows a call deeper; a RETURN closes one, and a backtrack drops the calls
// made since its choice point.
int next_top(
    DHeatSpace&             _space,
    const DRunRecord&       _run,
    const std::vector<int>& _owner,
    std::size_t             _k,
    int                     _top,
    int                     _col
)
{
    const DParsePass&      rec   = _run.m_recognition;
    const std::size_t      n     = rec.m_trace.size();
    const DTraceStep&      t     = rec.m_trace[_k];
    const vp::peg::DInstr& ins   =
        _run.m_program[static_cast<std::size_t>(t.m_ip)];
    const bool             opens =
        ( (ins.m_op == vp::peg::CALL) ||
          ( (ins.m_op == vp::peg::MEMO)  &&
            ((_k + 1) < n)               &&
            (rec.m_trace[_k + 1].m_calls > t.m_calls) ) );
    int                    top   = _top;

    // a call opens a frame; a return closes one
    if (opens)
    {
        const int depth = (top >= 0)
            ? (_space.m_frames[static_cast<std::size_t>(top)].m_depth + 1)
            : 1;

        _space.m_frames.push_back(
            DHeatSpace::DFrame{ row_of(_owner, ins.m_arg), _col, top, depth });
        top = static_cast<int>(_space.m_frames.size()) - 1;
    }
    else if ( (ins.m_op == vp::peg::RETURN) &&
              (top >= 0) )
    {
        top = _space.m_frames[static_cast<std::size_t>(top)].m_parent;
    }

    // a backtrack drops the calls made since its choice point
    if ((_k + 1) < n)
    {
        // each frame deeper than the next step's calls
        while ( (top >= 0) &&
                (_space.m_frames[static_cast<std::size_t>(top)].m_depth >
                 rec.m_trace[_k + 1].m_calls) )
        {
            top = _space.m_frames[static_cast<std::size_t>(top)].m_parent;
        }
    }

    return top;
}

// tally
//   function: the totals over the whole run: the cells touched, the
// revisits, the most steps in a cell, and the hottest cell by arrivals.
void tally(
    DHeatSpace& _space,
    std::size_t _cols
)
{
    // each column
    for (std::size_t c = 0; c < _cols; ++c)
    {
        // each row of it
        for (std::size_t r = 0; r < _space.m_rows.size(); ++r)
        {
            const std::size_t s = _space.m_steps.total({ c, r });
            const std::size_t e = _space.m_entries.total({ c, r });

            // a cell no step touched
            if (s == 0)
            {
                continue;
            }

            ++_space.m_touched;
            _space.m_revisits  += (e > 0) ? (e - 1) : 0;
            _space.m_max_steps  = std::max(_space.m_max_steps, s);

            // the most arrivals so far
            if (e > _space.m_max_entries)
            {
                _space.m_max_entries = e;
                _space.m_hot_col     = static_cast<int>(c);
                _space.m_hot_row     = static_cast<int>(r);
            }
        }
    }

    return;
}

}  // anonymous namespace

/*
build_heat
  One replay of the trace. The stack is kept as frames with parent links, and
each step records the innermost frame open as it runs, so any step's stack
is recovered by walking parents.
*/
DHeatSpace build_heat(
    const DRunRecord& _run
)
{
    const DParsePass&  rec       = _run.m_recognition;
    const std::string& input     = _run.m_request.m_input;
    const std::size_t  positions = input.size() + 1;
    const std::size_t  bucket    = (positions + max_columns - 1) / max_columns;
    const std::size_t  cols      = (positions + bucket - 1) / bucket;

    const ui::DAxis x = position_axis(input,
                                      bucket,
                                      cols);

    ui::DAxis y;
    y.name   = "rule";
    y.kind   = ui::DAxisKind::discrete;
    y.labels = std::vector<std::string>(_run.m_rule_names.rbegin(),
                                        _run.m_rule_names.rend());

    DHeatSpace space({ x, y }, rec.m_trace.size());
    space.m_bucket  = bucket;
    space.m_columns = x.labels;
    space.m_rows    = y.labels;

    // nothing to count without a trace or rules
    if ( (rec.m_trace.empty()) ||
         (y.labels.empty()) )
    {
        return space;
    }

    const std::vector<int> owner = owner_rows(_run);
    const std::size_t      n     = rec.m_trace.size();

    space.m_step_col.assign(n, -1);
    space.m_step_row.assign(n, -1);
    space.m_step_top.assign(n, -1);

    int top      = -1;
    int prev_col = -1;
    int prev_row = -1;

    for (std::size_t k = 0; k < n; ++k)
    {
        const DTraceStep& t   = rec.m_trace[k];
        const int         row = row_of(owner,
                                       t.m_ip);
        const int         col = static_cast<int>(
            std::min(static_cast<std::size_t>(t.m_off), positions - 1) /
            bucket);

        space.m_step_top[k] = top;

        // rule code at a position: a step there, and an arrival if it is new
        if (row >= 0)
        {
            const std::vector<std::size_t> cell = {
                static_cast<std::size_t>(col),
                static_cast<std::size_t>(row) };

            space.m_step_col[k] = col;
            space.m_step_row[k] = row;
            space.m_steps.visit(cell, k);

            if ( (col != prev_col) ||
                 (row != prev_row) )
            {
                space.m_entries.visit(cell, k);
            }
        }

        prev_col = (row >= 0) ? col : -1;
        prev_row = row;

        top = next_top(space,
                       _run,
                       owner,
                       k,
                       top,
                       col);
    }

    tally(space,
          cols);

    return space;
}

/*
heat_colors
  Pale enough at the bottom that a cell visited once still reads as paper.
*/
ui::DColormap heat_colors()
{
    ui::DColormap out;
    out.stops = { { 0.00, rgba_of(0xEEF3E8).to_rgb() },
                  { 0.30, rgba_of(0xF6D55C).to_rgb() },
                  { 0.65, rgba_of(0xE8833A).to_rgb() },
                  { 1.00, rgba_of(0xB42318).to_rgb() } };

    return out;
}

/*
heat_scene
  The lens samples every cell as of the step; the scale is left to the
caller, which fixes it over the whole run so the colours hold still while
the step moves.
*/
ui::DScene heat_scene(
    const DHeatSpace& _space,
    bool              _entries,
    std::size_t       _step
)
{
    const ui::DVisitSource& source = _entries ? _space.m_entries
                                              : _space.m_steps;

    // an empty space draws nothing
    if (source.frame_count() == 0)
    {
        return ui::DScene();
    }

    ui::DConfig cfg;
    cfg.lens.mode = ui::DLensMode::heatmap;
    cfg.lens.axes = { 0, 1 };
    cfg.colors    = heat_colors();

    const auto built = ui::DHeatmapLens().build(
        source, cfg, std::min(_step, source.frame_count() - 1));

    return built.is_ok() ? built.value() : ui::DScene();
}

/*
heat_overlay
  The trail climbs from the start rule, through each open call at the column
it began, to the machine's cell; the frontier is marked where the innermost
rule at the furthest position stood.
*/
ui::DFieldOverlay heat_overlay(
    const DHeatSpace& _space,
    const DRunRecord& _run,
    std::size_t       _step
)
{
    ui::DFieldOverlay out;
    out.trail_color     = rgba_of(0x1D4E89);
    out.trail_thickness = 2.0;

    if (_space.m_step_top.empty())
    {
        return out;
    }

    const std::size_t k = std::min(_step, _space.m_step_top.size() - 1);

    // the open calls, innermost first, then reversed
    for (int f = _space.m_step_top[k]; f >= 0; )
    {
        const DHeatSpace::DFrame& fr =
            _space.m_frames[static_cast<std::size_t>(f)];

        if (fr.m_row >= 0)
        {
            out.trail.push_back(ui::DFieldCell{
                static_cast<re_std::uint32_t>(fr.m_col),
                static_cast<re_std::uint32_t>(fr.m_row) });
        }

        f = fr.m_parent;
    }

    std::reverse(out.trail.begin(), out.trail.end());

    // the machine's own cell ends the trail and is outlined
    if (_space.m_step_row[k] >= 0)
    {
        const ui::DFieldCell here{
            static_cast<re_std::uint32_t>(_space.m_step_col[k]),
            static_cast<re_std::uint32_t>(_space.m_step_row[k]) };

        out.trail.push_back(here);

        ui::DFieldMark mark;
        mark.cell      = here;
        mark.color     = rgba_of(0x1F2A36);
        mark.thickness = 2.5;
        out.marks.push_back(mark);
    }

    // a failed run: where the parser got furthest
    add_frontier(out, _space, _run);

    return out;
}

/*
heat_svg
  Sized for the map, not the screen: columns get between 8 and 28 pixels,
rows a line and a half, so a picture of a short run is not mostly margin. A
picture of the whole run has no machine position to show - where the last
step left the stack is not a summary of anything - so only the frontier is
marked.
*/
std::string heat_svg(
    const DHeatSpace& _space,
    const DRunRecord& _run
)
{
    const std::size_t last = _space.m_step_top.empty()
                                 ? 0 : (_space.m_step_top.size() - 1);
    const double      cols = static_cast<double>(
        std::max<std::size_t>(1, _space.m_columns.size()));
    const double      cell = std::min(28.0, std::max(8.0, 1100.0 / cols));

    ui::DFieldScale scale;
    scale.colors = heat_colors();
    scale.low    = 1.0;
    scale.high   = std::max(1.0, static_cast<double>(_space.m_max_entries));

    ui::DFieldStyle style;
    style.backdrop = rgba_of(0xFFFFFF);
    style.text     = rgba_of(0x1F2A36);
    style.grid     = rgba_of(0xC9D1C4, 0.35f);

    ui::DSvgOptions options;
    options.background = rgba_of(0xF7F9F4);
    options.title      = "Run " + std::to_string(_run.m_id) +
                         ": arrivals at each input position and rule";

    const ui::DVec<2, double> size(
        (cols * cell) + 140.0,
        (static_cast<double>(_space.m_rows.size()) * 22.0) + 80.0);

    ui::DFieldOverlay overlay;
    add_frontier(overlay, _space, _run);

    return ui::field_svg(heat_scene(_space, true, last), size, scale, style,
                         overlay, options);
}

/*
heat_listing
  Keys carry the counts, so a comparison marks cells whose work changed, not
only cells that appeared or vanished.
*/
DListing heat_listing(
    const DHeatSpace& _space,
    const DRunRecord& _run
)
{
    struct cell
    {
        int         m_col;
        int         m_row;
        std::size_t m_steps;
        std::size_t m_entries;
    };

    std::vector<cell> cells;

    for (std::size_t c = 0; c < _space.m_columns.size(); ++c)
    {
        for (std::size_t r = 0; r < _space.m_rows.size(); ++r)
        {
            const std::size_t s = _space.m_steps.total({ c, r });

            if (s > 0)
            {
                cells.push_back(cell{ static_cast<int>(c),
                                      static_cast<int>(r),
                                      s,
                                      _space.m_entries.total({ c, r }) });
            }
        }
    }

    std::sort(cells.begin(), cells.end(),
              [](const cell& _a, const cell& _b)
              {
                  // the most arrivals first, then the most steps, then
                  // left to right and top to bottom
                  if (_a.m_entries != _b.m_entries)
                  {
                      return (_a.m_entries > _b.m_entries);
                  }

                  // equal arrivals: the most steps
                  if (_a.m_steps != _b.m_steps)
                  {
                      return (_a.m_steps > _b.m_steps);
                  }

                  return (_a.m_col != _b.m_col) ? (_a.m_col < _b.m_col)
                                                : (_a.m_row < _b.m_row);
              });

    DListing out;
    out.m_columns = { "rule", "at", "text", "arrivals", "steps" };
    out.m_note    = _run.m_request.m_trace
                      ? "The program did not run, so it did no work to map."
                      : "The heat map comes from the trace, which was not "
                        "recorded for this run.";

    for (const cell& c : cells)
    {
        const std::string rule =
            _space.m_rows[static_cast<std::size_t>(c.m_row)];
        const std::string at   = where(_space, _run, c.m_col);
        const std::string text = text_at(_space, _run, c.m_col);

        out.m_rows.push_back({ rule, at, text, std::to_string(c.m_entries),
                               std::to_string(c.m_steps) });
        out.m_keys.push_back(rule + " " + at + " " +
                             std::to_string(c.m_entries) + "/" +
                             std::to_string(c.m_steps));
        out.m_marks.push_back((c.m_entries > 1) ? 2 : 0);
    }

    return out;
}

/*
heat_summary
  Revisits are arrivals beyond the first at each cell: the work a memo table
would have saved.
*/
std::string heat_summary(
    const DHeatSpace& _space
)
{
    if (_space.m_touched == 0)
    {
        return "-";
    }

    std::string out = std::to_string(_space.m_revisits) + " over " +
                      std::to_string(_space.m_touched) + " cells";

    if (_space.m_max_entries > 1)
    {
        out += "; most at " +
               _space.m_rows[static_cast<std::size_t>(_space.m_hot_row)] +
               " on column '" +
               _space.m_columns[static_cast<std::size_t>(_space.m_hot_col)] +
               "', arrived at " + std::to_string(_space.m_max_entries) +
               " times";
    }

    return out;
}

}  // namespace workbench
}  // namespace vparse


#endif  // floor, for now
