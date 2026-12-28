/*******************************************************************************
* djinterp [test]                                               test_printer.hpp
*
* DTestPrinter, the test framework's printer, backed by templates.
*   It walks a test tree depth first and renders each node through
* DTextTemplate instances it is given, writing to a sink that can be swapped.
*
*   Depth is indentation. A node at depth 3 renders with three repeats of the
* indent unit, given by the {indent} specifier; that is the default, and needs
* no configuration.
*
*   The walk. The printer walks any container of elements keeping the test
* protocol. For each it binds the node's specifiers to the node template,
* renders, and writes to the sink, adding to the counts for the summary. The
* caller gives functions to extract a node's name, message, depth and status,
* and, if it likes, whether it is a leaf, its count of children and its time.
*
*   Symbols and statuses. {symbol} ("[PASS]", "[FAIL]") comes from a symbol
* function, a std::function<std::string(DTestStatus)>, which gives bracketed
* capitals by default; a caller may give emoji, ANSI colour, XML tags, or any
* mapping. {status} comes from a status function the same way (a lower-case
* word by default).
*
*   Numbering. {number} follows the numbering mode: none (always empty),
* global (rising across every node), per_depth (back to 1 whenever the depth
* changes) or leaves_only (leaves alone are numbered, interior nodes give "").
*
*   Line numbers. {line} is a counter of rendered lines, one more for each node
* written. It runs across the header, sections and footer of one walk and
* resets with reset_context(), which every walk() calls first. When the node
* format writes one line a node, {line} is the line number seen; when it
* writes several, {line} marks the node's first.
*
*   Time taken. A node may carry its wall-clock time, in nanoseconds, from an
* extraction function, `_elapsed_fn(elem) -> re_std::int64_t`; without one,
* every node renders a time of 0. {elapsed} comes from an elapsed_format
* function (by default, readable and scaled to its unit); {elapsed_ns},
* {elapsed_us} and {elapsed_ms} give whole nanoseconds, microseconds and
* milliseconds (cut, not rounded), and {elapsed_s} seconds to two places.
*
*   The templates. The printer owns six DBoundTemplate instances (a
* DTextTemplate that owns its format, and a set of bindings of its own), each
* with its format; placeholders are spelled "{key}". The header renders once
* before the walk; the section header at the start of each group at depth 0;
* the node for each node; the section footer at the end of each group at
* depth 0; the summary once after the walk; and the footer once at the end.
*
*   A node's specifiers: {name}, {status}, {symbol}, {depth} (from 0),
* {indent}, {number}, {line}, {message}, {is_leaf} ("true" or "false"),
* {children} (the count of direct children), and the times {elapsed},
* {elapsed_ns}, {elapsed_us}, {elapsed_ms} and {elapsed_s}. The summary's:
* {total}, {passed}, {failed}, {skipped}, {pending}, {errors}, {symbol} (the
* run's) and {pass_rate} ("100.00%"), with {line} and the times summed over
* the walk.
*
*   C++17 or later, as it takes std::string_view throughout; below it this
* header is empty.
*
* HOW TO USE
* ----------
*     DTestPrinter printer;
*
*     printer.set_node_format(TEST_FMT_NODE_TIMED);
*     printer.walk(nodes,
*                  name_of,
*                  message_of,
*                  status_of);
*
*   Give a DTestPrinter a sink and its templates, then walk a tree with it;
* DTestHandler drives one when one is set.
*
* OPTIONS
* -------
*   The templates, the sink, the indent unit and the numbering mode, each set on
* the printer.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_printer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.11
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NUMBERING
    ---------
    1.  DNumberingMode
2.  INDENTING
    ---------
    1.  DIndentState
3.  THE WALK'S COUNTS
    -----------------
    1.  DPrintContext
4.  THE DEFAULT FORMATS
    -------------------
    1.  The node formats
    2.  The summary formats
    3.  The header and section formats
    4.  default_elapsed_format
5.  THE PRINTER
    -----------
    1.  DPrintSink
    2.  The default extractors
    3.  DTestPrinter
6.  PRESETS
    -------
    1.  configure_report_printer
*/

#ifndef DJINTERP_TEST_PRINTER_HPP
#define DJINTERP_TEST_PRINTER_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but it takes
// std::string_view (C++17) throughout. Every level compiles first; a port
// down waits until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstdio>       // std::snprintf, std::fwrite, stdout, std::FILE
#include <functional>   // std::function
#include <limits>       // std::numeric_limits
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <utility>      // std::pair
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"             // framework root
#include "../../../cpp/text/text_template.hpp"   // DTextTemplate
#include "./test_common.hpp"                     // DTestStatus
#include "../../../c/util/ostream/ostream.h"     // dj_ostream
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  NUMBERING
//==============================================================================

// 1.1    DNumberingMode
//------------------------------------------------------------------------------
// DNumberingMode
//   enum: how the {number} specifier is resolved.
enum class DNumberingMode
{
    none        = 0,
    global      = 1,
    per_depth   = 2,
    leaves_only = 3
};


//==============================================================================
// 2.  INDENTING
//==============================================================================

// 2.1    DIndentState
//------------------------------------------------------------------------------
// DIndentState
//   struct: the indent's configuration and the depth now. It makes the indent
// on demand by repeating the unit once for each level, up to the maximum.
struct DIndentState
{
    /**
     * @brief Makes an indent of two spaces a level, at most 16 levels, at
     *        depth 0.
     */
    DIndentState()
        : m_unit("  "),
          m_max(16),
          m_depth(0),
          m_transform(nullptr)
    {}

    /**
     * @brief Makes an indent of `_unit` a level, at most `_max` levels, at
     *        depth 0.
     *
     * @param[in] _unit  the unit; copied.
     * @param[in] _max   the most levels.
     */
    DIndentState(
        const std::string& _unit,
        std::size_t        _max
    )
        : m_unit(_unit),
          m_max(_max),
          m_depth(0),
          m_transform(nullptr)
    {}

    /**
     * @brief Gives the unit repeated for each level.
     *
     * @return the unit.
     */
    const std::string& indent_string() const D_NOEXCEPT
    {
        return m_unit;
    }

    /**
     * @brief Sets the unit and the most levels.
     *
     * @param[in] _unit  the unit; copied.
     * @param[in] _max   the most levels.
     */
    void set_indent(
        const std::string& _unit,
        std::size_t        _max
    )
    {
        m_unit = _unit;
        m_max  = _max;

        return;
    }

    /**
     * @brief Sets the unit.
     *
     * @param[in] _unit  the unit; copied.
     */
    void set_unit(
        const std::string& _unit
    )
    {
        m_unit = _unit;

        return;
    }

    /**
     * @brief Sets the most levels.
     *
     * @param[in] _max  the most levels.
     */
    void set_max(
        std::size_t _max
    ) D_NOEXCEPT
    {
        m_max = _max;

        return;
    }

    /**
     * @brief Gives the most levels.
     *
     * @return the most levels.
     */
    std::size_t (max)() const D_NOEXCEPT
    {
        return m_max;
    }

    /**
     * @brief Gives the depth now.
     *
     * @return the depth.
     */
    std::size_t depth() const D_NOEXCEPT
    {
        return m_depth;
    }

    /**
     * @brief Gives the depth now, as depth() does.
     *
     * @return the depth.
     */
    std::size_t indent_depth() const D_NOEXCEPT
    {
        return m_depth;
    }

    /**
     * @brief Sets the depth.
     *
     * @param[in] _depth  the depth.
     */
    void set_depth(
        std::size_t _depth
    ) D_NOEXCEPT
    {
        m_depth = _depth;

        return;
    }

    /**
     * @brief Sets a function the built indent goes through last.
     *
     * @param[in] _fn  the function; moved in; an empty one leaves the indent
     *                 as built.
     */
    void set_transform(
        std::function<std::string(const std::string&)> _fn
    )
    {
        m_transform = static_cast<
            std::function<std::string(const std::string&)>&&>(
                _fn);

        return;
    }

    /**
     * @brief Builds the indent for the depth now.
     *
     * @warning Allocates.
     *
     * @return the unit repeated once for each level, up to the most levels,
     *         through the transform when there is one.
     */
    std::string build() const
    {
        const std::size_t levels =
            (m_depth < m_max) ? m_depth : m_max;
        std::string       result;

        result.reserve(m_unit.size() * levels);

        // the unit, once for each level
        for (std::size_t i = 0; i < levels; ++i)
        {
            result += m_unit;
        }

        // through the transform, when there is one
        if (m_transform)
        {
            return m_transform(result);
        }

        return result;
    }

    /**
     * @brief Builds the indent for the depth now, as build() does.
     *
     * @warning Allocates.
     *
     * @return the indent.
     */
    std::string operator()() const
    {
        return build();
    }

private:
    std::string m_unit;   // repeated once for each level
    std::size_t m_max;    // the most levels
    std::size_t m_depth;  // the depth now
    // the last step of build(), when set
    std::function<std::string(const std::string&)> m_transform;
};


//==============================================================================
// 3.  THE WALK'S COUNTS
//==============================================================================

// 3.1    DPrintContext
//------------------------------------------------------------------------------
// DPrintContext
//   struct: the counts a walk of the tree gathers.
struct DPrintContext
{
    /**
     * @brief Makes a context with every count at zero.
     */
    DPrintContext()
        : total(0),
          passed(0),
          failed(0),
          skipped(0),
          pending(0),
          errors(0),
          leaf_number(0),
          global_number(0),
          last_depth(0),
          line_counter(0),
          elapsed_total_ns(0),
          depth_counters()
    {}

    /**
     * @brief Counts a node of status `_status`, and the total.
     *
     * @param[in] _status  its status: an xpass or a flaky node counts as
     *                     passed, an xfail, a quarantined or an unresolved one
     *                     as skipped, and error, or any value out of range, as
     *                     an error.
     */
    void accumulate(
        DTestStatus _status
    )
    {
        ++total;

        // passed, and the two that count as passed
        if (test_status_passes(_status))
        {
            ++passed;
        }
        // skipped, and the three that count as skipped
        else if (test_status_skips(_status))
        {
            ++skipped;
        }
        else if (_status == DTestStatus::failed)
        {
            ++failed;
        }
        else if (_status == DTestStatus::pending)
        {
            ++pending;
        }
        else
        {
            ++errors;
        }

        return;
    }

    /**
     * @brief Gives a node's {number} under `_mode`, and moves the count on.
     *
     * @warning Allocates.
     *
     * @param[in] _mode     the numbering mode.
     * @param[in] _depth    the node's depth.
     * @param[in] _is_leaf  whether it is a leaf.
     * @return the number in decimal; empty under none, and for an interior
     *         node under leaves_only.
     */
    std::string next_number(
        test::DNumberingMode _mode,
        std::size_t          _depth,
        bool                 _is_leaf
    )
    {
        switch (_mode)
        {
            case test::DNumberingMode::global:
            {
                ++global_number;

                return size_to_string(global_number);
            }

            case test::DNumberingMode::per_depth:
            {
                // a count for every depth up to this one
                while (depth_counters.size() <= _depth)
                {
                    depth_counters.push_back(0);
                }

                // a change of depth starts this depth and those below again
                if (_depth != last_depth)
                {
                    for (std::size_t d = _depth;
                         d < depth_counters.size();
                         ++d)
                    {
                        depth_counters[d] = 0;
                    }
                }

                last_depth = _depth;
                ++depth_counters[_depth];

                return size_to_string(depth_counters[_depth]);
            }

            case test::DNumberingMode::leaves_only:
            {
                // an interior node has no number
                if (!_is_leaf)
                {
                    return "";
                }

                ++leaf_number;

                return size_to_string(leaf_number);
            }

            default:
            {
                return "";
            }
        }
    }

    /**
     * @brief Gives the share of nodes that passed.
     *
     * @return the percentage, to two places ("100.00%"); "0.00%" when no node
     *         was counted.
     */
    std::string pass_rate() const
    {
        // nothing counted
        if (total == 0)
        {
            return "0.00%";
        }

        char buf[16] = {};

        std::snprintf(buf,
                      sizeof(buf),
                      "%.2f%%",
                      (static_cast<double>(passed) /
                       static_cast<double>(total)) * 100.0);

        return std::string(buf);
    }

    /**
     * @brief Gives `_v` in decimal.
     *
     * @param[in] _v  the value.
     * @return its digits.
     */
    static
    std::string size_to_string(
        std::size_t _v
    )
    {
        char buf[32] = {};

        std::snprintf(buf,
                      sizeof(buf),
                      "%zu",
                      _v);

        return std::string(buf);
    }

    /**
     * @brief Gives a signed 64-bit `_v` in decimal.
     *
     * @param[in] _v  the value.
     * @return its digits, with a sign when negative.
     *
     * It casts through long long, so %lld fits on every conforming C++11
     * toolchain.
     */
    static
    std::string int64_to_string(
        re_std::int64_t _v
    )
    {
        char buf[32] = {};

        std::snprintf(buf,
                      sizeof(buf),
                      "%lld",
                      static_cast<long long>(_v));

        return std::string(buf);
    }

    /**
     * @brief Gives the line number of the node about to render, and moves the
     *        count on.
     *
     * @return the line number; the first node's is 1.
     */
    std::size_t advance_line() D_NOEXCEPT
    {
        ++line_counter;

        return line_counter;
    }

    /**
     * @brief Adds `_ns` to the walk's total time, for the summary and the
     *        footer.
     *
     * @param[in] _ns  the time, in nanoseconds.
     * @post The total stops at re_std::int64_t's bounds instead of wrapping.
     */
    void accumulate_elapsed(
        re_std::int64_t _ns
    ) D_NOEXCEPT
    {
        // past the top: hold at the top instead of wrapping
        if ( (_ns > 0) &&
             (elapsed_total_ns >
                  ( (std::numeric_limits<re_std::int64_t>::max)() - _ns )) )
        {
            elapsed_total_ns = (std::numeric_limits<re_std::int64_t>::max)();

            return;
        }

        // past the bottom: hold at the bottom
        if ( (_ns < 0) &&
             (elapsed_total_ns <
                  ( (std::numeric_limits<re_std::int64_t>::min)() - _ns )) )
        {
            elapsed_total_ns = (std::numeric_limits<re_std::int64_t>::min)();

            return;
        }

        elapsed_total_ns += _ns;

        return;
    }

    std::size_t              total;             // every node counted
    std::size_t              passed;            // nodes passed
    std::size_t              failed;            // nodes failed
    std::size_t              skipped;           // nodes skipped
    std::size_t              pending;           // nodes pending
    std::size_t              errors;            // nodes in error
    std::size_t              leaf_number;       // leaves_only's count
    std::size_t              global_number;     // global's count
    std::size_t              last_depth;        // per_depth's last depth
    std::size_t              line_counter;      // the lines rendered
    re_std::int64_t          elapsed_total_ns;  // the walk's time
    std::vector<std::size_t> depth_counters;    // per_depth's counts
};


//==============================================================================
// 4.  THE DEFAULT FORMATS
//==============================================================================

// 4.1    The node formats
//------------------------------------------------------------------------------
// TEST_FMT_NODE_DEFAULT
//   constant: the indent, the symbol and the name.
static const char* const TEST_FMT_NODE_DEFAULT =
    "{indent}{symbol} {name}\n";

// TEST_FMT_NODE_VERBOSE
//   constant: the indent, the number, the symbol, the name and the status.
static const char* const TEST_FMT_NODE_VERBOSE =
    "{indent}{number}. {symbol} {name} [{status}]\n";

// TEST_FMT_NODE_NUMBERED
//   constant: the indent, the number, the symbol and the name.
static const char* const TEST_FMT_NODE_NUMBERED =
    "{indent}{number}. {symbol} {name}\n";

// TEST_FMT_NODE_MINIMAL
//   constant: the symbol and the name, with no indent.
static const char* const TEST_FMT_NODE_MINIMAL =
    "{symbol} {name}\n";

// TEST_FMT_NODE_MESSAGE
//   constant: the indent, the symbol, the name and the message.
static const char* const TEST_FMT_NODE_MESSAGE =
    "{indent}{symbol} {name} - {message}\n";

// TEST_FMT_NODE_LINE_NUMBERED
//   constant: the line number, then the indent, the symbol and the name.
static const char* const TEST_FMT_NODE_LINE_NUMBERED =
    "{line}: {indent}{symbol} {name}\n";

// TEST_FMT_NODE_TIMED
//   constant: the indent, the symbol and the name, then the node's time,
// readable and scaled to its unit.
static const char* const TEST_FMT_NODE_TIMED =
    "{indent}{symbol} {name} ({elapsed})\n";

// TEST_FMT_NODE_LINE_TIMED
//   constant: the line number, the indent, the symbol and the name, then the
// node's time through the elapsed_format function.
static const char* const TEST_FMT_NODE_LINE_TIMED =
    "{line}: {indent}{symbol} {name} ({elapsed})\n";

// TEST_FMT_NODE_FULL
//   constant: everything: the line number, the indent, the number, the
// symbol, the name, the status, and the time in milliseconds.
static const char* const TEST_FMT_NODE_FULL =
    "{line}: {indent}{number}. {symbol} {name}"
    " [{status}] ({elapsed_ms} ms)\n";

// 4.2    The summary formats
//------------------------------------------------------------------------------
// TEST_FMT_SUMMARY_DEFAULT
//   constant: the run's symbol, the counts passed, failed and skipped, and the
// pass rate.
static const char* const TEST_FMT_SUMMARY_DEFAULT =
    "\n{symbol} {passed}/{total} passed"
    ", {failed} failed"
    ", {skipped} skipped"
    " ({pass_rate})\n";

// TEST_FMT_SUMMARY_FULL
//   constant: an assertion summary, a count a line.
static const char* const TEST_FMT_SUMMARY_FULL =
    "\n  ASSERTION SUMMARY:\n"
    "    Total Assertions:     {total}\n"
    "    Assertions Passed:    {passed}\n"
    "    Assertions Failed:    {failed}\n"
    "    Assertion Pass Rate:  {pass_rate}\n";

// TEST_FMT_SUMMARY_TIMED
//   constant: TEST_FMT_SUMMARY_DEFAULT's counts, with the time of every node
// rendered.
static const char* const TEST_FMT_SUMMARY_TIMED =
    "\n{symbol} {passed}/{total} passed"
    ", {failed} failed"
    ", {skipped} skipped"
    " ({pass_rate}) - total elapsed: {elapsed}\n";

// 4.3    The header and section formats
//------------------------------------------------------------------------------
// TEST_FMT_HEADER_BANNER
//   constant: a banner of the suite's name and description, between rules.
static const char* const TEST_FMT_HEADER_BANNER =
    "========================================"
    "========================================\n"
    "  TESTING: {suite_name}\n"
    "========================================"
    "========================================\n"
    "  Description: {suite_description}\n"
    "========================================"
    "========================================\n\n";

// TEST_FMT_SECTION_HEADER_DASHED
//   constant: a module's name and description, between dashed rules.
static const char* const TEST_FMT_SECTION_HEADER_DASHED =
    "\n----------------------------------------"
    "----------------------------------------\n"
    "  MODULE: {section_name}\n"
    "  {section_description}\n"
    "----------------------------------------"
    "----------------------------------------\n\n";

// TEST_FMT_SECTION_FOOTER_RESULTS
//   constant: a module's results, between dashed rules.
static const char* const TEST_FMT_SECTION_FOOTER_RESULTS =
    "\n----------------------------------------"
    "----------------------------------------\n"
    "  MODULE RESULTS: {section_name}\n"
    "----------------------------------------"
    "----------------------------------------\n"
    "  Assertions: {passed}/{total} passed"
    " ({pass_rate})\n"
    "  Status:     {symbol} {section_name}"
    " MODULE {status_word}\n"
    "----------------------------------------"
    "----------------------------------------\n";

// 4.4    default_elapsed_format
//------------------------------------------------------------------------------

/**
 * @brief Gives a time in nanoseconds, readable, scaled to the largest unit it
 *        is at least one of: ns, us, ms or s.
 *
 * @param[in] _ns  the time, in nanoseconds; a negative one gives a leading
 *                 '-' and is scaled the same way.
 * @return the time: whole nanoseconds below a microsecond, two places in any
 *         larger unit.
 */
inline
std::string
default_elapsed_format(
    re_std::int64_t _ns
)
{
    char                  buf[32]   = {};
    const bool            negative  = (_ns < 0);
    const re_std::int64_t magnitude = (negative) ? -_ns : _ns;

    // below a microsecond: whole nanoseconds
    if (magnitude < 1000)
    {
        std::snprintf(buf,
                      sizeof(buf),
                      "%s%lld ns",
                      (negative) ? "-" : "",
                      static_cast<long long>(magnitude));

        return std::string(buf);
    }

    // below a millisecond: microseconds, to two places
    if (magnitude < 1000000)
    {
        std::snprintf(buf,
                      sizeof(buf),
                      "%s%.2f us",
                      (negative) ? "-" : "",
                      (static_cast<double>(magnitude) / 1000.0));

        return std::string(buf);
    }

    // below a second: milliseconds, to two places
    if (magnitude < 1000000000LL)
    {
        std::snprintf(buf,
                      sizeof(buf),
                      "%s%.2f ms",
                      (negative) ? "-" : "",
                      (static_cast<double>(magnitude) / 1000000.0));

        return std::string(buf);
    }

    // seconds, to two places
    std::snprintf(buf,
                  sizeof(buf),
                  "%s%.2f s",
                  (negative) ? "-" : "",
                  (static_cast<double>(magnitude) / 1000000000.0));

    return std::string(buf);
}


//==============================================================================
// 5.  THE PRINTER
//==============================================================================

// 5.1    DPrintSink
//------------------------------------------------------------------------------
// DPrintSink
//   type: where the printer writes: a function given a pointer and a length.
using DPrintSink = std::function<void(const char*, std::size_t)>;

// 5.2    The default extractors
//------------------------------------------------------------------------------
//   the extractors the shorter walk overloads use when the caller gives none.
// They are types without state, with templated call operators, not C++14's
// generic lambdas, so the file still builds where `auto` lambda parameters
// are not to be had. They are used at every level, as they behave as the
// lambdas would and spare a second implementation.
NS_INTERNAL

    // DConstZeroSizeExtractor
    //   struct: an extractor that gives std::size_t{0}, whatever it is given;
    // the default depth of the simplified walk.
    struct DConstZeroSizeExtractor
    {
        /**
         * @brief Gives 0.
         *
         * @return 0.
         */
        template<typename Elem>
        std::size_t operator()(
            const Elem&
        ) const D_NOEXCEPT
        {
            return 0;
        }
    };

    // DConstZeroInt64Extractor
    //   struct: an extractor that gives re_std::int64_t{0}, whatever it is
    // given; the default time when the caller gives no source of timing.
    struct DConstZeroInt64Extractor
    {
        /**
         * @brief Gives 0.
         *
         * @return 0.
         */
        template<typename Elem>
        re_std::int64_t operator()(
            const Elem&
        ) const D_NOEXCEPT
        {
            return 0;
        }
    };

    // DConstTrueLeafExtractor
    //   struct: an extractor that gives true, whatever it is given; the
    // simplified walk's default leaf flag, which takes every element for a
    // leaf.
    struct DConstTrueLeafExtractor
    {
        /**
         * @brief Gives true.
         *
         * @return `true`.
         */
        template<typename Elem>
        bool operator()(
            const Elem&
        ) const D_NOEXCEPT
        {
            return true;
        }
    };

NS_END  // internal

// 5.3    DTestPrinter
//------------------------------------------------------------------------------
// DTestPrinter
//   class: a printer of trees, backed by templates, with indentation,
// numbering, line numbers, a format for times, symbols, and six template
// sections, each configurable.
class DTestPrinter
{
public:
    // DBoundTemplate
    //   class: the stateful interpolation this printer is written against: a
    // DTextTemplate that owns its format, with a set of key and value bindings
    // that grows. It is built on the lean DTextTemplate, which parses a format
    // once and takes its bindings each render. set_format parses again; bind
    // and clear_bindings keep the bindings (bind overwrites a key it has, and
    // appends one it has not); render() interpolates them through the
    // template. Values are owned std::strings, so the views handed to the
    // template hold for the whole render, and a temporary given to bind() is
    // safe. Each template keeps its own bindings, as before: a caller still
    // binds {suite_name} on header_template(), say, and {section_name} on
    // section_footer_template(), before the matching print_* call.
    class DBoundTemplate
    {
    public:
        /**
         * @brief Makes a template with an empty format and no bindings.
         */
        DBoundTemplate() = default;

        /**
         * @brief Makes a template of the format `_format`, with no bindings.
         *
         * @warning Allocates.
         *
         * @param[in] _format  the format; moved in.
         */
        explicit
        DBoundTemplate(
            std::string _format
        )
            : m_tmpl(static_cast<std::string&&>(_format)),
              m_bindings()
        {}

        /**
         * @brief Parses a new format.
         *
         * @warning Allocates.
         *
         * @param[in] _format  the format; moved in.
         */
        void set_format(
            std::string _format
        )
        {
            m_tmpl = DTextTemplate<>(static_cast<std::string&&>(_format));

            return;
        }

        /**
         * @brief Gives the format, which the template owns.
         *
         * @return the format.
         */
        D_NODISCARD
        const std::string& format() const D_NOEXCEPT
        {
            return m_tmpl.format();
        }

        /**
         * @brief Says whether the format is empty.
         *
         * @return `true` when it is.
         */
        D_NODISCARD
        bool empty() const
        {
            return m_tmpl.empty();
        }

        /**
         * @brief Drops every binding, before a fresh set.
         */
        void clear_bindings() D_NOEXCEPT
        {
            m_bindings.clear();

            return;
        }

        /**
         * @brief Binds `_key` to `_value`, overwriting a binding of the key,
         *        so binding again across renders (counts refreshed for each
         *        section, say) gives the value now.
         *
         * @warning Allocates.
         *
         * @param[in] _key    the key; copied, so a temporary is safe.
         * @param[in] _value  the value; copied.
         */
        void bind(
            std::string_view _key,
            std::string_view _value
        )
        {
            // a binding of the key takes the new value
            for (std::pair<std::string, std::string>& entry : m_bindings)
            {
                if (std::string_view(entry.first) == _key)
                {
                    entry.second.assign(_value.data(),
                                        _value.size());

                    return;
                }
            }

            m_bindings.emplace_back(std::string(_key),
                                    std::string(_value));

            return;
        }

        /**
         * @brief Interpolates the bindings through the template.
         *
         * @warning Allocates.
         *
         * @return the text; a key with no binding gives the empty view, as the
         *         template's own lookup in line does.
         */
        D_NODISCARD
        std::string render() const
        {
            return m_tmpl.render(
                [this](std::string_view _key) -> std::string_view
                {
                    // the binding of the key, if any
                    for (const std::pair<std::string, std::string>& entry
                             : m_bindings)
                    {
                        if (std::string_view(entry.first) == _key)
                        {
                            return std::string_view(entry.second);
                        }
                    }

                    return std::string_view{};
                });
        }

        /**
         * @brief Gives the parsed template, to read its keys.
         *
         * @return the template.
         */
        D_NODISCARD
        DTextTemplate<>& tmpl() D_NOEXCEPT
        {
            return m_tmpl;
        }

        /**
         * @brief Gives the parsed template, read-only.
         *
         * @return the template.
         */
        D_NODISCARD
        const DTextTemplate<>& tmpl() const D_NOEXCEPT
        {
            return m_tmpl;
        }

    private:
        DTextTemplate<>                                  m_tmpl;      // parsed
        std::vector<std::pair<std::string, std::string>> m_bindings;  // owned
    };

    using symbol_fn_type         = std::function<std::string(DTestStatus)>;
    using status_fn_type         = std::function<std::string(DTestStatus)>;
    using filter_fn_type         = std::function<bool(DTestStatus,
                                                      std::size_t)>;
    using binder_fn_type         = std::function<void(DBoundTemplate&,
                                                      std::size_t)>;
    using elapsed_format_fn_type = std::function<std::string(re_std::int64_t)>;

    // 5.3.1
    // Construction

    /**
     * @brief Makes a printer with the default node and summary formats, no
     *        header, sections or footer, no numbering, every status printed,
     *        and stdout for its sink.
     *
     * @warning Allocates.
     */
    DTestPrinter()
        : m_node_tmpl(TEST_FMT_NODE_DEFAULT),
          m_summary_tmpl(TEST_FMT_SUMMARY_DEFAULT),
          m_header_tmpl(""),
          m_footer_tmpl(""),
          m_sec_hdr_tmpl(""),
          m_sec_ftr_tmpl(""),
          m_node_fmt(TEST_FMT_NODE_DEFAULT),
          m_summary_fmt(TEST_FMT_SUMMARY_DEFAULT),
          m_header_fmt(""),
          m_footer_fmt(""),
          m_sec_hdr_fmt(""),
          m_sec_ftr_fmt(""),
          m_indent(),
          m_numbering(DNumberingMode::none),
          m_print_passing(true),
          m_print_skipped(true),
          m_print_pending(true),
          m_symbol_fn(m_default_symbol),
          m_status_fn(m_default_status_string),
          m_elapsed_format_fn(default_elapsed_format),
          m_filter(nullptr),
          m_node_binder(nullptr),
          m_context(),
          m_sink()
    {
        m_sink = [](const char* d, std::size_t n)
        {
            std::fwrite(d,
                        1,
                        n,
                        stdout);
        };
    }

    // 5.3.2
    // Formats

    /**
     * @brief Sets the node format.
     *
     * @warning Allocates.
     *
     * @param[in] _f  the format.
     */
    void set_node_format(
        const std::string& _f
    )
    {
        m_node_fmt = _f;
        m_node_tmpl.set_format(_f);

        return;
    }

    /**
     * @brief Sets the summary format.
     *
     * @warning Allocates.
     *
     * @param[in] _f  the format; empty prints no summary.
     */
    void set_summary_format(
        const std::string& _f
    )
    {
        m_summary_fmt = _f;
        m_summary_tmpl.set_format(_f);

        return;
    }

    /**
     * @brief Sets the header format.
     *
     * @warning Allocates.
     *
     * @param[in] _f  the format; empty prints no header.
     */
    void set_header_format(
        const std::string& _f
    )
    {
        m_header_fmt = _f;
        m_header_tmpl.set_format(_f);

        return;
    }

    /**
     * @brief Sets the footer format.
     *
     * @warning Allocates.
     *
     * @param[in] _f  the format; empty prints no footer.
     */
    void set_footer_format(
        const std::string& _f
    )
    {
        m_footer_fmt = _f;
        m_footer_tmpl.set_format(_f);

        return;
    }

    /**
     * @brief Sets the section header format.
     *
     * @warning Allocates.
     *
     * @param[in] _f  the format; empty prints no section header.
     */
    void set_section_header_format(
        const std::string& _f
    )
    {
        m_sec_hdr_fmt = _f;
        m_sec_hdr_tmpl.set_format(_f);

        return;
    }

    /**
     * @brief Sets the section footer format.
     *
     * @warning Allocates.
     *
     * @param[in] _f  the format; empty prints no section footer.
     */
    void set_section_footer_format(
        const std::string& _f
    )
    {
        m_sec_ftr_fmt = _f;
        m_sec_ftr_tmpl.set_format(_f);

        return;
    }

    /**
     * @brief Gives the node format.
     *
     * @return the format.
     */
    const std::string& node_format() const D_NOEXCEPT
    {
        return m_node_fmt;
    }

    /**
     * @brief Gives the summary format.
     *
     * @return the format.
     */
    const std::string& summary_format() const D_NOEXCEPT
    {
        return m_summary_fmt;
    }

    /**
     * @brief Gives the header format.
     *
     * @return the format.
     */
    const std::string& header_format() const D_NOEXCEPT
    {
        return m_header_fmt;
    }

    /**
     * @brief Gives the footer format.
     *
     * @return the format.
     */
    const std::string& footer_format() const D_NOEXCEPT
    {
        return m_footer_fmt;
    }

    /**
     * @brief Gives the section header format.
     *
     * @return the format.
     */
    const std::string& section_header_format() const D_NOEXCEPT
    {
        return m_sec_hdr_fmt;
    }

    /**
     * @brief Gives the section footer format.
     *
     * @return the format.
     */
    const std::string& section_footer_format() const D_NOEXCEPT
    {
        return m_sec_ftr_fmt;
    }

    // 5.3.3
    // The templates

    /**
     * @brief Gives the node template, to bind keys of a caller's own.
     *
     * @return the template.
     */
    DBoundTemplate& node_template() D_NOEXCEPT
    {
        return m_node_tmpl;
    }

    /**
     * @brief Gives the node template, read-only.
     *
     * @return the template.
     */
    const DBoundTemplate& node_template() const D_NOEXCEPT
    {
        return m_node_tmpl;
    }

    /**
     * @brief Gives the summary template.
     *
     * @return the template.
     */
    DBoundTemplate& summary_template() D_NOEXCEPT
    {
        return m_summary_tmpl;
    }

    /**
     * @brief Gives the summary template, read-only.
     *
     * @return the template.
     */
    const DBoundTemplate& summary_template() const D_NOEXCEPT
    {
        return m_summary_tmpl;
    }

    /**
     * @brief Gives the header template, to bind {suite_name} and the like.
     *
     * @return the template.
     */
    DBoundTemplate& header_template() D_NOEXCEPT
    {
        return m_header_tmpl;
    }

    /**
     * @brief Gives the header template, read-only.
     *
     * @return the template.
     */
    const DBoundTemplate& header_template() const D_NOEXCEPT
    {
        return m_header_tmpl;
    }

    /**
     * @brief Gives the footer template.
     *
     * @return the template.
     */
    DBoundTemplate& footer_template() D_NOEXCEPT
    {
        return m_footer_tmpl;
    }

    /**
     * @brief Gives the footer template, read-only.
     *
     * @return the template.
     */
    const DBoundTemplate& footer_template() const D_NOEXCEPT
    {
        return m_footer_tmpl;
    }

    /**
     * @brief Gives the section header template, to bind {section_name} and
     *        the like.
     *
     * @return the template.
     */
    DBoundTemplate& section_header_template() D_NOEXCEPT
    {
        return m_sec_hdr_tmpl;
    }

    /**
     * @brief Gives the section header template, read-only.
     *
     * @return the template.
     */
    const DBoundTemplate& section_header_template() const D_NOEXCEPT
    {
        return m_sec_hdr_tmpl;
    }

    /**
     * @brief Gives the section footer template.
     *
     * @return the template.
     */
    DBoundTemplate& section_footer_template() D_NOEXCEPT
    {
        return m_sec_ftr_tmpl;
    }

    /**
     * @brief Gives the section footer template, read-only.
     *
     * @return the template.
     */
    const DBoundTemplate& section_footer_template() const D_NOEXCEPT
    {
        return m_sec_ftr_tmpl;
    }

    // 5.3.4
    // The indent

    /**
     * @brief Gives the indent's state.
     *
     * @return the state.
     */
    DIndentState& indent() D_NOEXCEPT
    {
        return m_indent;
    }

    /**
     * @brief Gives the indent's state, read-only.
     *
     * @return the state.
     */
    const DIndentState& indent() const D_NOEXCEPT
    {
        return m_indent;
    }

    /**
     * @brief Gives the indent's unit.
     *
     * @return the unit.
     */
    const std::string& indent_string() const D_NOEXCEPT
    {
        return m_indent.indent_string();
    }

    /**
     * @brief Gives the indent's depth now.
     *
     * @return the depth.
     */
    std::size_t indent_depth() const D_NOEXCEPT
    {
        return m_indent.indent_depth();
    }

    /**
     * @brief Sets the indent's unit and its most levels.
     *
     * @param[in] _unit  the unit; copied.
     * @param[in] _max   the most levels.
     */
    void set_indent(
        const std::string& _unit,
        std::size_t        _max = 16
    )
    {
        m_indent.set_indent(_unit,
                            _max);

        return;
    }

    // 5.3.5
    // Numbering

    /**
     * @brief Gives the numbering mode, as an int.
     *
     * @return the mode's value.
     */
    int numbering_mode() const D_NOEXCEPT
    {
        return static_cast<int>(m_numbering);
    }

    /**
     * @brief Sets the numbering mode from an int.
     *
     * @param[in] _mode  the mode's value.
     */
    void set_numbering_mode(
        int _mode
    ) D_NOEXCEPT
    {
        m_numbering = static_cast<test::DNumberingMode>(_mode);

        return;
    }

    /**
     * @brief Sets the numbering mode.
     *
     * @param[in] _mode  the mode.
     */
    void set_numbering_mode(
        test::DNumberingMode _mode
    ) D_NOEXCEPT
    {
        m_numbering = _mode;

        return;
    }

    /**
     * @brief Sets the numbering mode, as set_numbering_mode does.
     *
     * @param[in] _mode  the mode.
     */
    void set_numbering(
        test::DNumberingMode _mode
    ) D_NOEXCEPT
    {
        m_numbering = _mode;

        return;
    }

    // 5.3.6
    // Symbols and statuses

    /**
     * @brief Gives the function {symbol} comes from.
     *
     * @return the function.
     */
    const symbol_fn_type& symbol_function() const D_NOEXCEPT
    {
        return m_symbol_fn;
    }

    /**
     * @brief Gives the function {status} comes from.
     *
     * @return the function.
     */
    const status_fn_type& status_string_function() const D_NOEXCEPT
    {
        return m_status_fn;
    }

    /**
     * @brief Sets the function {symbol} comes from.
     *
     * @param[in] _fn  the function; moved in.
     */
    void set_symbol_function(
        symbol_fn_type _fn
    )
    {
        m_symbol_fn = static_cast<symbol_fn_type&&>(_fn);

        return;
    }

    /**
     * @brief Sets the function {status} comes from.
     *
     * @param[in] _fn  the function; moved in.
     */
    void set_status_string_function(
        status_fn_type _fn
    )
    {
        m_status_fn = static_cast<status_fn_type&&>(_fn);

        return;
    }

    // 5.3.7
    // Formatting times

    /**
     * @brief Gives the function {elapsed} goes through: given a time in
     *        nanoseconds, it gives the text.
     *
     * @return the function.
     */
    const elapsed_format_fn_type& elapsed_format_function() const D_NOEXCEPT
    {
        return m_elapsed_format_fn;
    }

    /**
     * @brief Sets the function {elapsed} goes through.
     *
     * @param[in] _fn  the function; moved in; an empty one falls back to
     *                 default_elapsed_format on the next render.
     */
    void set_elapsed_format_function(
        elapsed_format_fn_type _fn
    )
    {
        m_elapsed_format_fn =
            static_cast<elapsed_format_fn_type&&>(_fn);

        return;
    }

    // 5.3.8
    // Filters

    /**
     * @brief Sets whether nodes that passed are printed.
     *
     * @param[in] _p  `true` to print them.
     */
    void set_print_passing(
        bool _p
    ) D_NOEXCEPT
    {
        m_print_passing = _p;

        return;
    }

    /**
     * @brief Sets whether nodes skipped are printed.
     *
     * @param[in] _p  `true` to print them.
     */
    void set_print_skipped(
        bool _p
    ) D_NOEXCEPT
    {
        m_print_skipped = _p;

        return;
    }

    /**
     * @brief Sets whether nodes pending are printed.
     *
     * @param[in] _p  `true` to print them.
     */
    void set_print_pending(
        bool _p
    ) D_NOEXCEPT
    {
        m_print_pending = _p;

        return;
    }

    /**
     * @brief Sets a filter a node must pass to be printed, after the flags.
     *
     * @param[in] _f  the filter, given the node's status and depth; moved in.
     */
    void set_node_filter(
        filter_fn_type _f
    )
    {
        m_filter = static_cast<filter_fn_type&&>(_f);

        return;
    }

    /**
     * @brief Sets a function that binds keys of a caller's own on the node
     *        template, after the printer's own, for each node.
     *
     * @param[in] _b  the binder, given the template and the node's depth;
     *                moved in.
     */
    void set_node_binder(
        binder_fn_type _b
    )
    {
        m_node_binder = static_cast<binder_fn_type&&>(_b);

        return;
    }

    // 5.3.9
    // The sink

    /**
     * @brief Sets the sink.
     *
     * @param[in] _s  the sink; moved in.
     */
    void set_sink(
        DPrintSink _s
    )
    {
        m_sink = static_cast<DPrintSink&&>(_s);

        return;
    }

    /**
     * @brief Sets the sink to stdout.
     */
    void set_sink_stdout()
    {
        m_sink = [](const char* d, std::size_t n)
        {
            std::fwrite(d,
                        1,
                        n,
                        stdout);
        };

        return;
    }

    /**
     * @brief Sets the sink to append to `_o`.
     *
     * @param[in,out] _o  the string; it must outlive the printer's use of it.
     */
    void set_sink_string(
        std::string& _o
    )
    {
        m_sink = [&_o](const char* d, std::size_t n)
        {
            _o.append(d,
                      n);
        };

        return;
    }

    /**
     * @brief Sets the sink to write to `_f`.
     *
     * @param[in] _f  the file; it must outlive the printer's use of it.
     */
    void set_sink_file(
        std::FILE* _f
    )
    {
        m_sink = [_f](const char* d, std::size_t n)
        {
            std::fwrite(d,
                        1,
                        n,
                        _f);
        };

        return;
    }

    /**
     * @brief Sets the sink to write to a c/util/ostream stream (a file, the
     *        console or a string).
     *
     * @param[in] _os  the stream; it must outlive the printer's use of it.
     */
    void set_sink_ostream(
        ::dj_ostream* _os
    )
    {
        m_sink = [_os](const char* d, std::size_t n)
        {
            (void)d_ostream_write(_os,
                                  d,
                                  n);
        };

        return;
    }

    // 5.3.10
    // The context

    /**
     * @brief Gives the counts the last walk gathered.
     *
     * @return the context.
     */
    const DPrintContext& context() const D_NOEXCEPT
    {
        return m_context;
    }

    /**
     * @brief Sets every count back to zero, the line count among them.
     */
    void reset_context()
    {
        m_context = DPrintContext();

        return;
    }

    // 5.3.11
    // Rendering the header, sections and footer

    /**
     * @brief Writes the header, when its format is set.
     *
     * @warning Allocates.
     */
    void print_header() const
    {
        // a header to write
        if (!m_header_fmt.empty())
        {
            m_emit(m_header_tmpl.render());
        }

        return;
    }

    /**
     * @brief Writes the footer, when its format is set.
     *
     * @warning Allocates.
     */
    void print_footer() const
    {
        // a footer to write
        if (!m_footer_fmt.empty())
        {
            m_emit(m_footer_tmpl.render());
        }

        return;
    }

    /**
     * @brief Writes the section header, when its format is set.
     *
     * @warning Allocates.
     */
    void print_section_header() const
    {
        // a section header to write
        if (!m_sec_hdr_fmt.empty())
        {
            m_emit(m_sec_hdr_tmpl.render());
        }

        return;
    }

    /**
     * @brief Writes the section footer, with the counts so far bound, when its
     *        format is set.
     *
     * @warning Allocates.
     */
    void print_section_footer() const
    {
        // a section footer to write
        if (!m_sec_ftr_fmt.empty())
        {
            m_bind_context_to(m_sec_ftr_tmpl,
                              m_context);
            m_emit(m_sec_ftr_tmpl.render());
        }

        return;
    }

    // 5.3.12
    // Rendering one node

    /**
     * @brief Writes one node, as a leaf, with the number given.
     *
     * @warning Allocates.
     *
     * @param[in] _status      its status.
     * @param[in] _name        its name.
     * @param[in] _message     its message.
     * @param[in] _depth       its depth.
     * @param[in] _number      its {number}.
     * @param[in] _elapsed_ns  its time, in nanoseconds.
     */
    void print_node(
        DTestStatus        _status,
        const std::string& _name,
        const std::string& _message,
        std::size_t        _depth,
        std::size_t        _number,
        re_std::int64_t    _elapsed_ns = 0
    ) const
    {
        m_render_node(_status,
                      _name,
                      _message,
                      _depth,
                      true,
                      0,
                      DPrintContext::size_to_string(_number),
                      _elapsed_ns);

        return;
    }

    // 5.3.13
    // The walk

    /**
     * @brief Walks `_elements`, rendering each through the node template,
     *        indented by its depth, with its line number and its time bound.
     *
     * @warning Allocates.
     *
     * @param[in] _elements      the elements, in the order they arrive.
     * @param[in] _name_fn       gives an element's name, a string.
     * @param[in] _msg_fn        gives its message, a string.
     * @param[in] _depth_fn      gives its depth, a std::size_t.
     * @param[in] _status_fn     gives its DTestStatus.
     * @param[in] _leaf_fn       gives whether it is a leaf, a bool.
     * @param[in] _elapsed_fn    gives its time, in nanoseconds.
     * @param[in] _with_header   `true` to write the header first.
     * @param[in] _with_summary  `true` to write the summary after.
     * @param[in] _with_footer   `true` to write the footer last.
     * @post The context holds the walk's counts.
     */
    template<typename Container,
             typename NameFn,
             typename MsgFn,
             typename DepthFn,
             typename StatusFn,
             typename LeafFn,
             typename ElapsedFn>
    void walk(
        const Container& _elements,
        NameFn&&         _name_fn,
        MsgFn&&          _msg_fn,
        DepthFn&&        _depth_fn,
        StatusFn&&       _status_fn,
        LeafFn&&         _leaf_fn,
        ElapsedFn&&      _elapsed_fn,
        bool             _with_header  = false,
        bool             _with_summary = true,
        bool             _with_footer  = false
    )
    {
        reset_context();

        // the header first, when asked
        if (_with_header)
        {
            print_header();
        }

        // every element in the order it arrives, counted, then rendered
        // through the node template
        for (const auto& elem : _elements)
        {
            const DTestStatus     s     = _status_fn(elem);
            const std::string     name  = _name_fn(elem);
            const std::string     msg   = _msg_fn(elem);
            const std::size_t     depth = _depth_fn(elem);
            const bool            leaf  = _leaf_fn(elem);
            const re_std::int64_t ns    =
                static_cast<re_std::int64_t>(_elapsed_fn(elem));

            m_context.accumulate(s);

            const std::string num = m_context.next_number(m_numbering,
                                                          depth,
                                                          leaf);

            // counted, but filtered out
            if (!m_should_print(s,
                                depth))
            {
                continue;
            }

            m_render_node(s,
                          name,
                          msg,
                          depth,
                          leaf,
                          0,
                          num,
                          ns);
        }

        // the summary, when asked
        if (_with_summary)
        {
            print_summary();
        }

        // the footer, when asked
        if (_with_footer)
        {
            print_footer();
        }

        return;
    }

    /**
     * @brief walk, with no time extractor: every node's time is 0. It keeps
     *        the six-extractor API for callers that have not wired timing in.
     *
     * @warning Allocates.
     *
     * @param[in] _elements      the elements.
     * @param[in] _name_fn       gives an element's name.
     * @param[in] _msg_fn        gives its message.
     * @param[in] _depth_fn      gives its depth.
     * @param[in] _status_fn     gives its DTestStatus.
     * @param[in] _leaf_fn       gives whether it is a leaf.
     * @param[in] _with_header   `true` to write the header first.
     * @param[in] _with_summary  `true` to write the summary after.
     * @param[in] _with_footer   `true` to write the footer last.
     */
    template<typename Container,
             typename NameFn,
             typename MsgFn,
             typename DepthFn,
             typename StatusFn,
             typename LeafFn>
    void walk(
        const Container& _elements,
        NameFn&&         _name_fn,
        MsgFn&&          _msg_fn,
        DepthFn&&        _depth_fn,
        StatusFn&&       _status_fn,
        LeafFn&&         _leaf_fn,
        bool             _with_header  = false,
        bool             _with_summary = true,
        bool             _with_footer  = false
    )
    {
        walk(_elements,
             static_cast<NameFn&&>(_name_fn),
             static_cast<MsgFn&&>(_msg_fn),
             static_cast<DepthFn&&>(_depth_fn),
             static_cast<StatusFn&&>(_status_fn),
             static_cast<LeafFn&&>(_leaf_fn),
             internal::DConstZeroInt64Extractor(),
             _with_header,
             _with_summary,
             _with_footer);

        return;
    }

    /**
     * @brief walk, flat: every element at depth 0 and a leaf, with a summary.
     *
     * @warning Allocates.
     *
     * @param[in] _elements   the elements.
     * @param[in] _name_fn    gives an element's name.
     * @param[in] _msg_fn     gives its message.
     * @param[in] _status_fn  gives its DTestStatus.
     */
    template<typename Container,
             typename NameFn,
             typename MsgFn,
             typename StatusFn>
    void walk(
        const Container& _elements,
        NameFn&&         _name_fn,
        MsgFn&&          _msg_fn,
        StatusFn&&       _status_fn
    )
    {
        walk(_elements,
             static_cast<NameFn&&>(_name_fn),
             static_cast<MsgFn&&>(_msg_fn),
             internal::DConstZeroSizeExtractor(),
             static_cast<StatusFn&&>(_status_fn),
             internal::DConstTrueLeafExtractor());

        return;
    }

    // 5.3.14
    // Rendering the summary

    /**
     * @brief Writes the summary, with the walk's counts bound, when its format
     *        is set.
     *
     * @warning Allocates.
     */
    void print_summary() const
    {
        // no summary format
        if (m_summary_fmt.empty())
        {
            return;
        }

        m_bind_context_to(m_summary_tmpl,
                          m_context);

        m_emit(m_summary_tmpl.render());

        return;
    }

private:
    // 5.3.15
    // The defaults

    /**
     * @brief Gives a status's default symbol, bracketed capitals.
     *
     * @param[in] _s  the status.
     * @return "[PASS]", "[FAIL]", "[SKIP]", "[....]" (pending) or "[ERR!]",
     *         or the outcome's word as the C face prints it ("[XFAIL]",
     *         "[XPASS]", "[FLAKY]", "[QUARANTINED]", "[UNRESOLVED]");
     *         "[????]" for a value out of range.
     */
    static
    std::string m_default_symbol(
        DTestStatus _s
    )
    {
        switch (static_cast<int>(_s))
        {
            case 0:
            {
                return "[PASS]";
            }

            case 1:
            {
                return "[FAIL]";
            }

            case 2:
            {
                return "[SKIP]";
            }

            case 3:
            {
                return "[....]";
            }

            case 4:
            {
                return "[ERR!]";
            }

            case 5:
            {
                return "[XFAIL]";
            }

            case 6:
            {
                return "[XPASS]";
            }

            case 7:
            {
                return "[FLAKY]";
            }

            case 8:
            {
                return "[QUARANTINED]";
            }

            case 9:
            {
                return "[UNRESOLVED]";
            }

            default:
            {
                return "[????]";
            }
        }
    }

    /**
     * @brief Gives a status's default word, in lower case.
     *
     * @param[in] _s  the status.
     * @return "passed", "failed", "skipped", "pending", "error", "xfail",
     *         "xpass", "flaky", "quarantined" or "unresolved"; "unknown" for a
     *         value out of range.
     */
    static
    std::string m_default_status_string(
        DTestStatus _s
    )
    {
        switch (static_cast<int>(_s))
        {
            case 0:
            {
                return "passed";
            }

            case 1:
            {
                return "failed";
            }

            case 2:
            {
                return "skipped";
            }

            case 3:
            {
                return "pending";
            }

            case 4:
            {
                return "error";
            }

            case 5:
            {
                return "xfail";
            }

            case 6:
            {
                return "xpass";
            }

            case 7:
            {
                return "flaky";
            }

            case 8:
            {
                return "quarantined";
            }

            case 9:
            {
                return "unresolved";
            }

            default:
            {
                return "unknown";
            }
        }
    }

    /**
     * @brief Gives a time in nanoseconds as seconds, to two places ("1.23"),
     *        for {elapsed_s}, without <chrono>.
     *
     * @param[in] _ns  the time; its sign is kept.
     * @return the seconds.
     */
    static
    std::string m_format_seconds(
        re_std::int64_t _ns
    )
    {
        char buf[32] = {};

        std::snprintf(buf,
                      sizeof(buf),
                      "%.2f",
                      (static_cast<double>(_ns) / 1000000000.0));

        return std::string(buf);
    }

    // 5.3.16
    // The filter

    /**
     * @brief Says whether a node of status `_status` at depth `_depth` is
     *        printed: the flags first, then the filter.
     *
     * @param[in] _status  the node's status.
     * @param[in] _depth   its depth.
     * @return `true` when it is printed.
     */
    bool m_should_print(
        DTestStatus _status,
        std::size_t _depth
    ) const
    {
        // passing nodes, xpass and flaky among them, when they are not
        // printed
        if ( (!m_print_passing) &&
             (test_status_passes(_status)) )
        {
            return false;
        }

        // skipped nodes, xfail, quarantined and unresolved among them, when
        // they are not printed
        if ( (!m_print_skipped) &&
             (test_status_skips(_status)) )
        {
            return false;
        }

        // pending nodes, when they are not printed
        if ( (!m_print_pending) &&
             (_status == DTestStatus::pending) )
        {
            return false;
        }

        // the caller's filter refuses it
        if ( (m_filter) &&
             (!m_filter(_status,
                        _depth)) )
        {
            return false;
        }

        return true;
    }

    // 5.3.17
    // Rendering a node

    /**
     * @brief Binds a node's specifiers on the node template, then the
     *        caller's binder's, and writes the render.
     *
     * @warning Allocates.
     *
     * @param[in] _status       its status.
     * @param[in] _name         its name.
     * @param[in] _message      its message.
     * @param[in] _depth        its depth.
     * @param[in] _is_leaf      whether it is a leaf.
     * @param[in] _child_count  its count of direct children.
     * @param[in] _num_str      its {number}.
     * @param[in] _elapsed_ns   its time, in nanoseconds.
     * @post The context's line count and total time include it.
     */
    void m_render_node(
        DTestStatus        _status,
        const std::string& _name,
        const std::string& _message,
        std::size_t        _depth,
        bool               _is_leaf,
        std::size_t        _child_count,
        const std::string& _num_str,
        re_std::int64_t    _elapsed_ns
    ) const
    {
        // no node format
        if (m_node_fmt.empty())
        {
            return;
        }

        // the indent, built before binding, for the depth asked for
        m_indent.set_depth(_depth);

        const std::string indent_str = m_indent.build();
        // the line number, taken before writing, so the format sees this
        // node's first line
        const std::size_t line_no    = m_context.advance_line();

        // the time, added to the section's and the summary's totals
        m_context.accumulate_elapsed(_elapsed_ns);

        // the readable time, through the default when the caller's
        // function is empty
        const std::string elapsed_str =
            (m_elapsed_format_fn)
                ? m_elapsed_format_fn(_elapsed_ns)
                : default_elapsed_format(_elapsed_ns);

        m_node_tmpl.clear_bindings();

        m_node_tmpl.bind("name",
                         _name);
        m_node_tmpl.bind("status",
                         m_status_fn(_status));
        m_node_tmpl.bind("symbol",
                         m_symbol_fn(_status));
        m_node_tmpl.bind("depth",
                         DPrintContext::size_to_string(_depth));
        m_node_tmpl.bind("indent",
                         indent_str);
        m_node_tmpl.bind("number",
                         _num_str);
        m_node_tmpl.bind("line",
                         DPrintContext::size_to_string(line_no));
        m_node_tmpl.bind("message",
                         _message);
        m_node_tmpl.bind("is_leaf",
                         _is_leaf ? "true" : "false");
        m_node_tmpl.bind("children",
                         DPrintContext::size_to_string(_child_count));
        m_node_tmpl.bind("elapsed",
                         elapsed_str);
        m_node_tmpl.bind("elapsed_ns",
                         DPrintContext::int64_to_string(_elapsed_ns));
        m_node_tmpl.bind("elapsed_us",
                         DPrintContext::int64_to_string(_elapsed_ns / 1000LL));
        m_node_tmpl.bind("elapsed_ms",
                         DPrintContext::int64_to_string(
                             _elapsed_ns / 1000000LL));
        m_node_tmpl.bind("elapsed_s",
                         m_format_seconds(_elapsed_ns));

        // the caller's own keys
        if (m_node_binder)
        {
            m_node_binder(m_node_tmpl,
                          _depth);
        }

        m_emit(m_node_tmpl.render());

        return;
    }

    // 5.3.18
    // Binding the counts

    /**
     * @brief Binds the counts and totals the header, footer, sections and
     *        summary share, from a context.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tmpl  the template.
     * @param[in]     _ctx   the counts.
     *
     * The total time and the line count are bound too, so a summary's
     * {elapsed} and {line} are the walk's, not a node's.
     */
    void m_bind_context_to(
        DBoundTemplate&      _tmpl,
        const DPrintContext& _ctx
    ) const
    {
        _tmpl.bind("total",
                   DPrintContext::size_to_string(_ctx.total));
        _tmpl.bind("passed",
                   DPrintContext::size_to_string(_ctx.passed));
        _tmpl.bind("failed",
                   DPrintContext::size_to_string(_ctx.failed));
        _tmpl.bind("skipped",
                   DPrintContext::size_to_string(_ctx.skipped));
        _tmpl.bind("pending",
                   DPrintContext::size_to_string(_ctx.pending));
        _tmpl.bind("errors",
                   DPrintContext::size_to_string(_ctx.errors));
        _tmpl.bind("pass_rate",
                   _ctx.pass_rate());
        _tmpl.bind("line",
                   DPrintContext::size_to_string(_ctx.line_counter));

        // the total time: {elapsed} through the caller's function (or the
        // default), with whole units beside it for callers that want
        // integers
        const std::string elapsed_str =
            (m_elapsed_format_fn)
                ? m_elapsed_format_fn(_ctx.elapsed_total_ns)
                : default_elapsed_format(_ctx.elapsed_total_ns);

        _tmpl.bind("elapsed",
                   elapsed_str);
        _tmpl.bind("elapsed_ns",
                   DPrintContext::int64_to_string(
                       _ctx.elapsed_total_ns));
        _tmpl.bind("elapsed_us",
                   DPrintContext::int64_to_string(
                       _ctx.elapsed_total_ns / 1000LL));
        _tmpl.bind("elapsed_ms",
                   DPrintContext::int64_to_string(
                       _ctx.elapsed_total_ns / 1000000LL));
        _tmpl.bind("elapsed_s",
                   m_format_seconds(_ctx.elapsed_total_ns));

        const bool        bad = ( (_ctx.failed > 0) ||
                                  (_ctx.errors > 0) );
        const std::string sym = bad
                                ? m_default_symbol(DTestStatus::failed)
                                : m_default_symbol(DTestStatus::passed);

        _tmpl.bind("symbol",
                   sym);
        _tmpl.bind("status_word",
                   bad ? "FAILED" : "PASSED");

        return;
    }

    // 5.3.19
    // Writing

    /**
     * @brief Writes `_text` to the sink, when there is a sink and text.
     *
     * @param[in] _text  the text.
     */
    void m_emit(
        const std::string& _text
    ) const
    {
        // a sink and something to write
        if ( (m_sink) &&
             (!_text.empty()) )
        {
            m_sink(_text.data(),
                   _text.size());
        }

        return;
    }

    // the six templates; mutable, as rendering binds
    mutable DBoundTemplate m_node_tmpl;
    mutable DBoundTemplate m_summary_tmpl;
    mutable DBoundTemplate m_header_tmpl;
    mutable DBoundTemplate m_footer_tmpl;
    mutable DBoundTemplate m_sec_hdr_tmpl;
    mutable DBoundTemplate m_sec_ftr_tmpl;

    // their formats; empty writes nothing
    std::string m_node_fmt;
    std::string m_summary_fmt;
    std::string m_header_fmt;
    std::string m_footer_fmt;
    std::string m_sec_hdr_fmt;
    std::string m_sec_ftr_fmt;

    mutable DIndentState m_indent;     // the indent, set per node
    test::DNumberingMode m_numbering;  // how {number} resolves

    // which statuses print
    bool m_print_passing;
    bool m_print_skipped;
    bool m_print_pending;

    symbol_fn_type         m_symbol_fn;          // {symbol}
    status_fn_type         m_status_fn;          // {status}
    elapsed_format_fn_type m_elapsed_format_fn;  // {elapsed}
    filter_fn_type         m_filter;             // a caller's filter
    binder_fn_type         m_node_binder;        // a caller's keys

    mutable DPrintContext m_context;  // the walk's counts
    DPrintSink            m_sink;     // where it writes
};


//==============================================================================
// 6.  PRESETS
//==============================================================================

// 6.1    configure_report_printer
//------------------------------------------------------------------------------

/**
 * @brief Sets a DTestPrinter up for the console style of the module report:
 *        the banner header, the dashed module header and results footer, the
 *        full assertion summary, and a "[SYM] name" node line two spaces in,
 *        with no numbering.
 *
 * @warning Allocates.
 *
 * @param[in,out] _printer  the printer; its sink and its other settings are
 *                          left alone.
 *
 * Only the formats are installed: the caller still binds the keys the
 * templates name (suite_name and suite_description on the header,
 * section_name and section_description on the section header and footer) on
 * the matching template before each print_* call. It is the report's
 * counterpart of the printer's flat default presets, and the seam through
 * which a caller can drive the report's console through DTestPrinter, not
 * through DReportBuilder.
 */
D_INLINE
void
configure_report_printer(
    DTestPrinter& _printer
)
{
    _printer.set_header_format(TEST_FMT_HEADER_BANNER);
    _printer.set_section_header_format(TEST_FMT_SECTION_HEADER_DASHED);
    _printer.set_section_footer_format(TEST_FMT_SECTION_FOOTER_RESULTS);
    _printer.set_summary_format(TEST_FMT_SUMMARY_FULL);
    _printer.set_node_format("  {symbol} {name}\n");
    _printer.set_indent("  ",
                        16);
    _printer.set_numbering(DNumberingMode::none);

    return;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_PRINTER_HPP
