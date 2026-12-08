/*******************************************************************************
* djinterp [cpp][test]                                          test_options.hpp
*
*   The configuration vocabulary for the DTest subframework.  A configuration
* is `DTestOptionSet`: one type at every level from the module's floor
* (C++11) up, a struct with a named member per aspect and keyed access to the
* same members, `get<DTestOption::K>()` and `set<DTestOption::K>(v)`.  The
* framework reads it through free accessors.
*
*   One shape (2026.11.05). Until this revision the set was an
* option_set<> at C++20 and a plain struct below, so a level changed what a
* shared type was, which the C++ guide rules out ("no level changes what a
* shared type is"), and code that wrote an option needed an #if at each site:
* three runner tests broke at C++20 on it.  The struct is now the type at
* every level, and keyed access is a pair of member templates over a
* per-key slot trait, which C++11 can express; option_set<> needs C++17.
* Both spellings, `opts.set<DTestOption::show>(v)` and `opts.show = v`,
* compile everywhere.
*
*     Part A - runtime core (C++11, ungated).  The canonical layer every other
*       test module compiles against: the value enums the knobs range over, the
*       DMatchContext a node presents to a route, the runtime DTestPredicate IR
*       (+ value builders), DTestRoute (+ make_route), and DTestResolved.  These
*       carry no auto NTTP, no carrier, and no option<> of their own, so they
*       sit at the framework's C++11 floor - test_kind.hpp holds a const
*       DTestOptionSet* and test_session.hpp owns one.
*     Part B - configuration set (one shape).  `DTestOption` keys one member
*       per aspect; `DTestOptionSet` holds them, and its get<>/set<> reach a
*       member by key.  A uniform layer of free accessors (line_width(opts),
*       routes(opts), ...) is the read surface the rest of the framework uses.
*       default_test_options() returns the framework defaults, which the
*       struct's constructor carries, and resolve() folds the routes for one
*       node into a flat DTestResolved verdict.
*     Part C - route authoring (C++20).  The type-level vocabulary for writing
*       the conditional override list - a DTestMatch predicate vocabulary and
*       route_<> - lowered by make_routes<...>() to the std::vector<DTestRoute>
*       that seeds the `routes` slot.  Routes were always structural (a
*       predicate is a tree; the list is ordered and repeatable), so they were
*       never an DOptionGenerator concern; the flat key/value stream does not
*       model them.
*
* AUTHORING
* ---------
*   Knobs are set imperatively on a default_test_options() result -
* opts.set<DTestOption::line_width>(100), or opts.line_width = 100 - because
* several slots (output_file, the format_* templates, routes, and the
* compress_opts / archive_opts aggregates) carry std::string / std::vector /
* class-type runtime values.  set<> covers every knob at every level.
*
* ON OUTPUT PACKAGING (compress_options.hpp / archive_options.hpp)
* ----------------------------------------------------------------
*   A configuration can ask that the report file be compressed or archived once
* the run finishes.  The selection knobs (pack, compressor, archive_format) are
* their own slots; the complete per-codec / per-format tuning rides two
* aggregate slots, compress_opts and archive_opts, which are the full surface of
* compress_options.hpp / archive_options.hpp.  Packaging is a whole-report
* decision, so it sits on the set beside output_file and is deliberately absent
* from the per-node DTestResolved.
*
* PORTABILITY
* -----------
*   Parts A and B are C++11 (the module's floor), and the same at every level
* above it.  Part C carries fixed_string literals and keeps the stricter
* D_ENV_CPP_FEATURE_LANG_NONTYPE_TEMPLATE_ARGS gate: a feature that exists
* from the level that can express it, beside a type that does not change.
*
* HOW TO USE
* ----------
*   Start from the defaults and set what a run changes:
*
*     DTestOptionSet opts = default_test_options();
*
*     opts.set<DTestOption::show>(DTestShow::failures_only);
*
* OPTIONS
* -------
*   This header is the run-time option vocabulary: DTestOptionSet, one member
* per aspect (what is shown, how output is split and named, the sinks,
* packaging, routes), read with get<DTestOption::K>() and written with
* set<DTestOption::K>(v).
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_OUTPUT_PACK, D_CFG_TEST_OUTPUT_CODEC and
* D_CFG_TEST_OUTPUT_FORMAT, in modules/test/config/cpp/cfg_test_options.h,
* choose what default_test_options() packs the report with.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.19
*                                                            revised: 2026.12.03
*******************************************************************************/

/*
TABLE OF CONTENTS
=================

      PART A - RUNTIME CORE (C++11)

      A.I.    value enums              (doc type, sink, show, packaging, ...)

      A.II.   DMatchContext            (the facts a node presents to a route)

      A.III.  DTestPredicate           (runtime match IR + evaluate + builders)

      A.IV.   DTestRoute               (one conditional override + builders)

      A.V.    DTestResolved            (a node's resolved, flat configuration)

      PART B - CONFIGURATION SET

      B.I.    DTestOption              (the slot key enum)

      B.II.   DTestOptionSet           (one struct; keyed get<>/set<>)

      B.III.  free accessors           (the portable read seam)

      B.IV.   default_test_options     (the defaults factory)

      B.V.    resolve                 (free fold: option set + node -> resolved)

      PART C - ROUTE AUTHORING (C++20)

      C.I.    payload carriers         (flag / choice / text via val_t)

      C.II.   override sugar           (numbering_, show_, destination_, ...)

      C.III.  DTestMatch + predicates  (DAnyTest, DNameIs<>, DAllOf<>, ...)

      C.IV.   route_                   (one conditional override, type-level)

      C.V.    lowering + make_routes   (route_ ... -> std::vector<DTestRoute>)
*/

#ifndef DJINTERP_TEST_OPTIONS_HPP
#define DJINTERP_TEST_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstdarg>  // va_list, va_start, va_copy, va_end
#include <cstddef>  // std::size_t
#include <cstdio>   // std::FILE, std::fwrite, std::vsnprintf
#include <regex>    // unused here
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                // framework root
#include "../../../cpp/meta/fixed_string.hpp"       // fixed_string<> (authoring
                                                    // NTTP)
#include "../../../cpp/meta/carrier.hpp"            // val_t<>
#include "../../../cpp/option/option.hpp"           // option<>
#include "../../../cpp/util/document/document_format.hpp" // DDocumentFormat (the
                                                    // single
                                              //   document-format selector)
#include "../../../cpp/util/compress/compress_options.hpp" // compress_options
#include "../../../cpp/util/archive/archive_options.hpp" // archive_options
#include "../config/cpp/cfg_test_options.h"                     // D_INTERNAL_TEST_OUTPUT_*: the packaging defaults
#include "../config/c/cfg_test_suite.h"                     // the run's knobs
#include "../../../c/util/ostream/ostream.h"  // dj_ostream, d_ostream_write
#include "./test_common.hpp"                         // DTestTypeId, DTestStatus


NS_DJINTERP
NS_TEST

///////////////////////////////////////////////////////////////////////////////
///                                                                         ///
///                   PART A - RUNTIME CORE  (C++11 floor)                  ///
///                                                                         ///
///////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////
///                A.I.  VALUE ENUMS                                        ///
///////////////////////////////////////////////////////////////////////////////

// test_doc_type
//   type: the document format a report is rendered as - an ALIAS of the
// framework's single format selector, `DDocumentFormat`.  It was a DTest-local
// enum spelling a subset of the same concept, which forced a hand-written
// switch to bridge to the emit layer's `doc_format` and to output_packaging;
// the alias retires the bridge and, with it, the mis-mapping bugs that come of
// keeping three orderings in step by hand.
//
//   ONE SPELLING CHANGED: the plain default is `text`, not `txt` (the core
// enum's spelling wins, and "txt" survives as an accepted alias in
// format_from_name for config strings).  `xml` / `html` / `pdf` are unchanged,
// so a runner that only ever selected PDF is untouched.  `markdown` / `tex` /
// `wiki` are now selectable here for free - the emit layer already renders
// markdown, and simply had no way to be asked for it.
using test_doc_type = ::djinterp::DDocumentFormat;

// DTestSink
//   enum: a BITSET of output destinations - a report can be written to more
// than one at once (console AND a file), so the enumerators are powers of two
// and combine under the bitwise operators below.
enum class DTestSink : unsigned
{
    none    = 0u,
    console = 1u << 0,
    file    = 1u << 1
};

// test_sink_or
//   function: the union of two sink sets (operator| spelling below).
D_NODISCARD D_CONSTEXPR DTestSink operator|(
    DTestSink _a,
    DTestSink _b
)
{
    return static_cast<DTestSink>(static_cast<unsigned>(_a)
                                  | static_cast<unsigned>(_b));
}

// test_sink_and
//   function: the intersection of two sink sets (operator& spelling below).
D_NODISCARD D_CONSTEXPR DTestSink operator&(
    DTestSink _a,
    DTestSink _b
)
{
    return static_cast<DTestSink>(static_cast<unsigned>(_a)
                                  & static_cast<unsigned>(_b));
}

// test_sink_not
//   function: the complement of a sink set within the defined bits.
D_NODISCARD D_CONSTEXPR DTestSink operator~(
    DTestSink _a
)
{
    return static_cast<DTestSink>(
        ~static_cast<unsigned>(_a) &
        ( static_cast<unsigned>(DTestSink::console) |
          static_cast<unsigned>(DTestSink::file) ));
}

// operator|=
//   function: in-place sink union.
D_INLINE
DTestSink& operator|=(
    DTestSink& _a,
    DTestSink  _b
)
{
    _a = (_a | _b);

    return _a;
}

// test_sink_has
//   function: true iff _set contains every bit of _bit.  The boolean query
// the scoped enum cannot express implicitly.
D_NODISCARD D_CONSTEXPR bool test_sink_has(
    DTestSink _set,
    DTestSink _bit
)
{
    return ( (static_cast<unsigned>(_set) & static_cast<unsigned>(_bit)) ==
             static_cast<unsigned>(_bit) ) &&
           ( static_cast<unsigned>(_bit) != 0u );
}

// DTestSinkMode
//   enum: how a route's sink set combines with what it inherits - `add`
// unions, `replace` overrides.
enum class DTestSinkMode
{
    add,
    replace
};


// DTestShow
//   enum: which results reach the report.  `all` shows every test;
// `failures_only` and `failures_and_skipped` filter; `summary_only` emits just
// the closing tally; `silent` suppresses the report entirely.
enum class DTestShow
{
    all,
    failures_only,
    failures_and_skipped,
    summary_only,
    silent
};


// DTestNumberStyle
//   enum: how tests are numbered.  `none` omits numbering; `ordinal` is a flat
// 1, 2, 3...; `hierarchical` is a dotted path mirroring the tree.
enum class DTestNumberStyle
{
    none,
    ordinal,
    hierarchical
};


// DTestTimeUnit
//   enum: the unit timings are DISPLAYED in.  `automatic` picks a
// human-readable unit per magnitude.
enum class DTestTimeUnit
{
    ns,
    us,
    ms,
    s,
    automatic
};

// DTestWrapMode
//   enum: how an over-long line is broken to fit `line_width`.  `none` leaves
// it long; `word` breaks at word boundaries; `hard` breaks at the column.
enum class DTestWrapMode
{
    none,
    word,
    hard
};

// DTestTribool
//   enum: a route toggle with an INHERIT state.  `inherit` leaves the
// inherited value untouched; `off` / `on` force it.
enum class DTestTribool
{
    inherit,
    off,
    on
};

// DTestColor
//   enum: when the report is in colour, value for value the C face's
// D_TEST_SUITE_COLOR_*.  `automatic` is colour on a terminal that shows it,
// with NO_COLOR unset and TERM not "dumb"; `always` and `never` need no
// asking.
enum class DTestColor
{
    automatic = 0,
    always    = 1,
    never     = 2
};

// DTestRepeatUntil
//   enum: how long a repeated run goes on, value for value the C face's
// D_TEST_SUITE_REPEAT_*: every run, or until a run fails.
enum class DTestRepeatUntil
{
    all     = 0,
    failure = 1
};

// DTestTimeoutMode
//   enum: what a test's time limit does, value for value the C face's
// D_TEST_SUITE_TIMEOUT_*: fail a test that ran past it, once it returns
// (`after`); end the run, naming the test, the moment it passes (`watchdog`,
// built with D_CFG_TEST_TIMEOUT_WATCHDOG); or run each test in a child
// process, killed at its limit (`isolate`, built with D_CFG_TEST_ISOLATE
// where fork exists).
enum class DTestTimeoutMode
{
    after    = 0,
    watchdog = 1,
    isolate  = 2
};

// DTestHookFailure
//   enum: what a failed setup or before_each does to the tests it guards,
// value for value the C face's D_TEST_SUITE_HOOK_*: skips them, fails them,
// or stops the run.
enum class DTestHookFailure
{
    skip = 0,
    fail = 1,
    stop = 2
};

// DTestPausedTests
//   enum: how a paused run's tests are reported, value for value the C
// face's D_TEST_SUITE_PAUSED_*: skipped, "paused", or left out.
enum class DTestPausedTests
{
    report = 0,
    omit   = 1
};


// DTestOutputPack
//   enum: what becomes of the report FILE once the run finishes.  `none` writes
// it verbatim; `compress` runs it through a single codec; `archive` wraps it as
// the sole entry of a container.  The default is `none`, or the build's
// D_CFG_TEST_OUTPUT_PACK (cfg_test_options.h).
enum class DTestOutputPack
{
    none,
    compress,
    archive
};

// DTestOutputSplit
//   enum: whether a run emits as ONE document (the whole report) or ONE
// document PER MODULE.  Orthogonal to `pack`: per_module + archive = N docs in
// one container; per_module + none = N loose files; per_module + compress = N
// individually-codec'd docs.  Default whole_run.
enum class DTestOutputSplit
{
    whole_run,
    per_module
};

// DTestCompressor
//   enum: the standalone codec applied when `pack` is `compress`.  `store` is a
// passthrough; the rest each need their backend present at runtime.  The
// framework default is `gzip`, or the build's D_CFG_TEST_OUTPUT_CODEC.  Fine
// per-codec tuning rides compress_opts.
enum class DTestCompressor
{
    store,    // no compression (passthrough)
    deflate,  // raw DEFLATE
    zlib,     // zlib-wrapped DEFLATE
    gzip,     // gzip-wrapped DEFLATE (.gz)
    bzip2,    // bzip2
    xz,       // xz / lzma
    zstd,     // Zstandard
    lz4,      // LZ4 frame
    brotli    // Brotli
};

// DTestArchiveFormat
//   enum: the container used when `pack` is `archive`.  Each needs its backend
// at runtime; `rar` creation is tool-only.  The framework default is `zip`, or
// the build's D_CFG_TEST_OUTPUT_FORMAT.  Container-level tuning rides
// archive_opts: store_only chooses stored or compressed entries, level the
// effort, zip.method and sevenzip.method the method.
enum class DTestArchiveFormat
{
    zip,       // .zip
    tar,       // .tar (uncompressed)
    tar_gz,    // .tar.gz (gzip-compressed tarball)
    gz,        // .gz (single-entry gzip stream)
    sevenzip,  // .7z
    rar        // .rar (creation is tool-only)
};


///////////////////////////////////////////////////////////////////////////////
///                A.II. MATCH CONTEXT                                      ///
///////////////////////////////////////////////////////////////////////////////

// DMatchContext
//   struct: the facts one test node presents to a route predicate when the
// option set is resolved for it.  A predicate reads only from here, so matching
// is a pure function of the context.
struct DMatchContext
{
    std::string              name;
    DTestTypeId             type_id;
    DTestStatus              status;
    std::vector<std::string> tags;

    // DMatchContext
    //   constructor: an empty context (no name, id 0, pending, no tags).
    DMatchContext()
        : name(),
          type_id(0),
          status(DTestStatus::pending),
          tags()
    {}
};


///////////////////////////////////////////////////////////////////////////////
///                A.III. TEST PREDICATE                                    ///
///////////////////////////////////////////////////////////////////////////////

// DTestMatchKind
//   enum: the runtime predicate node-kind - one value per way of matching a
// node, including the boolean combinators (all_of / any_of / negate).
enum class DTestMatchKind
{
    any,        // matches every node
    none,       // matches no node
    name_eq,    // name equals `text`
    name_has,   // name contains `text`
    name_re,    // name matches the std::regex `text`
    kind_is,    // type_id equals `type_id`
    status_is,  // status equals `status`
    tag_has,    // tags contains `text`
    all_of,     // every child predicate matches
    any_of,     // some child predicate matches
    negate      // the single child predicate does not match
};

// DTestPredicate
//   struct: the runtime match IR.  `kind` selects which fields are live; a
// value tree - the shape a route carries and a `.dj` parser (or make_routes)
// would yield.
struct DTestPredicate
{
    DTestMatchKind             kind;
    std::string                 text;
    DTestTypeId                type_id;
    DTestStatus                 status;
    std::vector<DTestPredicate> kids;

    // DTestPredicate
    //   constructor: the always-true predicate (kind `any`).
    DTestPredicate()
        : kind(DTestMatchKind::any),
          text(),
          type_id(0),
          status(DTestStatus::pending),
          kids()
    {}

    // evaluate
    //   function: true iff this predicate matches _ctx.  Pure; the combinators
    // recurse over `kids`.  name_re compiles `text` as a std::regex.
    D_NODISCARD bool evaluate(
        const DMatchContext& _ctx
    ) const
    {
        switch (kind)
        {
            case DTestMatchKind::any:
            {
                return true;
            }

            case DTestMatchKind::none:
            {
                return false;
            }

            case DTestMatchKind::name_eq:
            {
                return (_ctx.name == text);
            }

            case DTestMatchKind::name_has:
            {
                return (_ctx.name.find(text) != std::string::npos);
            }

            case DTestMatchKind::name_re:
            {
                std::regex re(text);

                return std::regex_search(_ctx.name, re);
            }

            case DTestMatchKind::kind_is:
            {
                return (_ctx.type_id == type_id);
            }

            case DTestMatchKind::status_is:
            {
                return (_ctx.status == status);
            }

            case DTestMatchKind::tag_has:
            {
                std::size_t i = 0;

                // a node matches if any of its tags equals the operand
                for (i = 0; i < _ctx.tags.size(); ++i)
                {
                    if (_ctx.tags[i] == text)
                    {
                        return true;
                    }
                }

                return false;
            }

            case DTestMatchKind::all_of:
            {
                std::size_t i = 0;

                // conjunction: a single miss fails the whole
                for (i = 0; i < kids.size(); ++i)
                {
                    if (!kids[i].evaluate(_ctx))
                    {
                        return false;
                    }
                }

                return true;
            }

            case DTestMatchKind::any_of:
            {
                std::size_t i = 0;

                // disjunction: a single hit satisfies the whole
                for (i = 0; i < kids.size(); ++i)
                {
                    if (kids[i].evaluate(_ctx))
                    {
                        return true;
                    }
                }

                return false;
            }

            case DTestMatchKind::negate:
            {
                return kids.empty() ? true : !kids[0].evaluate(_ctx);
            }
        }

        return false;
    }
};


// --- value-level predicate builders ----------------------------------------
//   Free constructors: each yields a DTestPredicate, so a configuration's
// routes can be assembled by hand or by a parser without the type-level
// vocabulary in PART C.

// match_any
//   function: the always-true predicate.
D_NODISCARD D_INLINE DTestPredicate match_any()
{
    DTestPredicate p;
    p.kind = DTestMatchKind::any;

    return p;
}

// match_none
//   function: the always-false predicate.
D_NODISCARD D_INLINE DTestPredicate match_none()
{
    DTestPredicate p;
    p.kind = DTestMatchKind::none;

    return p;
}

// match_name
//   function: matches a node whose name equals _name.
D_NODISCARD D_INLINE DTestPredicate match_name(
    std::string _name
)
{
    DTestPredicate p;
    p.kind = DTestMatchKind::name_eq;
    p.text = static_cast<std::string&&>(_name);

    return p;
}

// match_name_contains
//   function: matches a node whose name contains _needle.
D_NODISCARD D_INLINE DTestPredicate match_name_contains(
    std::string _needle
)
{
    DTestPredicate p;
    p.kind = DTestMatchKind::name_has;
    p.text = static_cast<std::string&&>(_needle);

    return p;
}

// match_name_regex
//   function: matches a node whose name satisfies the std::regex _pattern.
D_NODISCARD D_INLINE DTestPredicate match_name_regex(
    std::string _pattern
)
{
    DTestPredicate p;
    p.kind = DTestMatchKind::name_re;
    p.text = static_cast<std::string&&>(_pattern);

    return p;
}

// match_kind
//   function: matches a node whose DTestTypeId equals _id.
D_NODISCARD D_INLINE DTestPredicate match_kind(
    DTestTypeId _id
)
{
    DTestPredicate p;
    p.kind    = DTestMatchKind::kind_is;
    p.type_id = _id;

    return p;
}

// match_status
//   function: matches a node whose status equals _status.
D_NODISCARD D_INLINE DTestPredicate match_status(
    DTestStatus _status
)
{
    DTestPredicate p;
    p.kind   = DTestMatchKind::status_is;
    p.status = _status;

    return p;
}

// match_tag
//   function: matches a node carrying the tag _tag.
D_NODISCARD D_INLINE DTestPredicate match_tag(
    std::string _tag
)
{
    DTestPredicate p;
    p.kind = DTestMatchKind::tag_has;
    p.text = static_cast<std::string&&>(_tag);

    return p;
}

// match_all
//   function: the conjunction of _kids (matches iff every child matches).
D_NODISCARD D_INLINE DTestPredicate match_all(
    std::vector<DTestPredicate> _kids
)
{
    DTestPredicate p;
    p.kind = DTestMatchKind::all_of;
    p.kids = static_cast<std::vector<DTestPredicate>&&>(_kids);

    return p;
}

// match_any_of
//   function: the disjunction of _kids (matches iff some child matches).
D_NODISCARD D_INLINE DTestPredicate match_any_of(
    std::vector<DTestPredicate> _kids
)
{
    DTestPredicate p;
    p.kind = DTestMatchKind::any_of;
    p.kids = static_cast<std::vector<DTestPredicate>&&>(_kids);

    return p;
}

// match_not
//   function: the negation of _child.
D_NODISCARD D_INLINE DTestPredicate match_not(
    DTestPredicate _child
)
{
    DTestPredicate p;
    p.kind = DTestMatchKind::negate;
    p.kids.push_back(static_cast<DTestPredicate&&>(_child));

    return p;
}


///////////////////////////////////////////////////////////////////////////////
///                A.IV. TEST ROUTE                                         ///
///////////////////////////////////////////////////////////////////////////////

// DTestRoute
//   struct: one conditional override.  When `match` matches a node, the route
// contributes its set fields to that node's resolved configuration.  Toggles
// are tristate; value overrides carry a `has_*` guard so an unset field is
// genuinely "no opinion".  `sinks` additionally carries an add-vs-replace
// `sink_mode`.  Routes are applied in declaration order (see resolve), so a
// later matching route wins on any scalar it sets.
struct DTestRoute
{
    DTestPredicate match;

    bool           has_sinks;
    DTestSink      sinks;
    DTestSinkMode sink_mode;

    DTestTribool   timing;
    DTestTribool   numbering;
    DTestTribool   color;

    bool           has_show;
    DTestShow      show;

    bool           has_format;
    std::string    format;

    bool           has_document;
    test_doc_type  document;

    // DTestRoute
    //   constructor: a route that matches everything and overrides nothing
    // (every toggle `inherit`, every value guard false).
    DTestRoute()
        : match(),
          has_sinks(false),
          sinks(DTestSink::none),
          sink_mode(DTestSinkMode::add),
          timing(DTestTribool::inherit),
          numbering(DTestTribool::inherit),
          color(DTestTribool::inherit),
          has_show(false),
          show(DTestShow::all),
          has_format(false),
          format(),
          has_document(false),
          document(test_doc_type::text)
    {}
};


// make_route
//   function: a route guarded by _match overriding nothing yet.  Set the
// fields of interest on the result (it is a plain aggregate of public fields):
//
//   DTestRoute r = make_route(match_name_contains("perf"));
//   r.timing = DTestTribool::on;        // time only the matching tests
D_NODISCARD D_INLINE DTestRoute make_route(
    DTestPredicate _match
)
{
    DTestRoute r;
    r.match = static_cast<DTestPredicate&&>(_match);

    return r;
}


///////////////////////////////////////////////////////////////////////////////
///                A.V.  TEST RESOLVED                                      ///
///////////////////////////////////////////////////////////////////////////////

// DTestResolved
//   struct: the flat, fully-decided configuration for ONE node - what the
// handler and printer consult after the base knobs and every matching route
// have been folded together.  No guards and no tristates remain.
struct DTestResolved
{
    bool              number_tests;
    DTestNumberStyle number_style;
    bool              show_timing;
    DTestTimeUnit    time_unit;
    bool              color;
    DTestSink         sinks;
    DTestShow         show;
    test_doc_type     document;
    std::string       format;
    std::size_t       line_width;
    bool              word_wrap;
    DTestWrapMode    wrap_mode;
    std::size_t       indent_width;
};


NS_INTERNAL

    // apply_tribool_helper
    //   helper: fold a route tristate onto an inherited boolean - `inherit`
    // keeps _base, otherwise the tristate decides.
    D_NODISCARD D_INLINE bool apply_tribool_helper(
        bool         _base,
        DTestTribool _t
    )
    {
        if (_t == DTestTribool::inherit)
        {
            return _base;
        }

        return (_t == DTestTribool::on);
    }

NS_END  // internal


///////////////////////////////////////////////////////////////////////////////
///                                                                         ///
///                   PART B - CONFIGURATION SET                           ///
///                                                                         ///
///////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////
///                B.I.  TEST OPTION  (the slot key enum)                   ///
///////////////////////////////////////////////////////////////////////////////

// DTestOption
//   enum: one value per configurable aspect - the KEY of a DTestOptionSet
// member, as get<DTestOption::K>() and set<DTestOption::K>() take it.  The
// packaging aggregates (compress_opts / archive_opts) are first-class slots
// carrying the COMPLETE tuning surface; the route list is a single slot of
// std::vector<DTestRoute>.  Each comment names the member's type.
enum class DTestOption
{
    // numbering / timing
    numbering,        // field<bool>
    number_style,     // field<DTestNumberStyle>
    timing,           // field<bool>
    time_unit,        // field<DTestTimeUnit>

    // layout
    line_width,       // field<std::size_t>
    word_wrap,        // field<bool>
    wrap_mode,        // field<DTestWrapMode>
    indent_width,     // field<std::size_t>

    // presentation
    color,            // field<DTestColor>
    document,         // field<test_doc_type>
    table,            // field<bool>           (each module's results table)

    // destinations
    destination,      // field<DTestSink>
    output_file,      // field<std::string>
    ostream,          // field<dj_ostream*>    (the console report's stream)
    console,          // field<std::FILE*>     (its C stream, when no ostream)
    report_junit,     // field<std::string>    (a JUnit report's path, or -)

    // filtering
    show,             // field<DTestShow>
    max_failures,     // field<std::size_t>
    stop_on_failure,  // field<bool>
    filter,           // field<std::string>    (run only tests matching it)

    // running
    repeat,           // field<std::size_t>    (how many runs, at least 1)
    repeat_until,     // field<DTestRepeatUntil>
    update,           // field<bool>           (rewrite expected text files)
    timeout_ms,       // field<unsigned long>  (a test's limit; 0 for none)
    timeout_mode,     // field<DTestTimeoutMode>
    listeners,        // field<bool>           (tell the run's listeners)
    hook_failure,     // field<DTestHookFailure>
    paused_tests,     // field<DTestPausedTests>
    array_diffs,      // field<std::size_t>    (differences listed, 1 to 64)

    // formats ({key} placeholder templates)
    format_test,      // field<std::string>
    format_module,    // field<std::string>
    format_summary,   // field<std::string>

    // output packaging
    pack,             // field<DTestOutputPack>
    compressor,       // field<DTestCompressor>
    archive_format,   // field<DTestArchiveFormat>
    compress_opts,    // field<compress_options>   (complete codec tuning)
    archive_opts,     // field<archive_options>     (complete container tuning)
    split,            // field<DTestOutputSplit>   (whole-run vs per-module)

    // conditional overrides (the ordered list, as one slot)
    routes            // field<std::vector<DTestRoute>>
};


///////////////////////////////////////////////////////////////////////////////
///                B.II. TEST OPTION SET  (one shape)                       ///
///////////////////////////////////////////////////////////////////////////////

struct DTestOptionSet;

// test_ostream_ptr
//   type: the ostream slot's value, a pointer to c/util/ostream's stream,
// named so that a `const` read of the slot qualifies the pointer.
typedef ::dj_ostream* test_ostream_ptr;

// test_console_ptr
//   type: the console slot's value, the C stream the console report goes to
// when no ostream is set, named as test_ostream_ptr is.
typedef std::FILE* test_console_ptr;

NS_INTERNAL

    // DTestOptionSlot
    //   trait: the member a DTestOption key names - its value_type and a
    // reference to it - specialized once per key after DTestOptionSet below.
    // The primary is declared and never defined, so a key without a slot
    // fails to compile at its first use.
    template<DTestOption Key>
    struct DTestOptionSlot;

NS_END  // internal


// DTestOptionSet
//   struct: the runtime configuration at every level - a named member per
// aspect, default-constructed to the framework defaults, and keyed access to
// the same members through get<>() and set<>().
struct DTestOptionSet
{
    bool                number_tests;
    DTestNumberStyle   number_style;
    bool                show_timing;
    DTestTimeUnit      time_unit;
    std::size_t         line_width;
    bool                word_wrap;
    DTestWrapMode      wrap_mode;
    std::size_t         indent_width;
    DTestColor          color;
    test_doc_type       document;
    bool                table;
    DTestSink           sinks;
    std::string         output_path;
    test_ostream_ptr    ostream;
    test_console_ptr    console;
    DTestShow           show;
    std::size_t         max_failures;
    bool                stop_on_failure;
    std::string         filter;
    std::size_t         repeat;
    DTestRepeatUntil    repeat_until;
    bool                update;
    unsigned long       timeout_ms;
    DTestTimeoutMode    timeout_mode;
    bool                listeners;
    DTestHookFailure    hook_failure;
    DTestPausedTests    paused_tests;
    std::size_t         array_diffs;
    std::string         report_junit;
    std::string         format_test;
    std::string         format_module;
    std::string         format_summary;
    DTestOutputPack    pack;
    DTestCompressor     compressor;
    DTestArchiveFormat archive_format;
    compress_options    compress_opts;
    archive_options     archive_opts;

    DTestOutputSplit   split;

    std::vector<DTestRoute> routes;

    // DTestOptionSet
    //   constructor: the framework defaults - numbered, ordinal, 80-column
    // word-wrapped text to the console (no ostream), output UNPACKED. The run's
    // settings take the C face's knobs (cfg_test_suite.h), so both faces run
    // alike: with none set, every result shown, the results table, colour on a
    // terminal, untimed in the automatic unit, no stop and no failure cap, no
    // filter, one run, no update, no time limit (checked after the test when
    // one is set), listeners told, a failed setup skipping what it guards, a
    // paused run's tests reported, the first difference listed, no JUnit
    // report, and stdout. The packaging slots take the build's defaults
    // (cfg_test_options.h): with no knob set, unpacked, gzip and zip primed,
    // and archive_opts left to the archive's own defaults.
    DTestOptionSet()
        : number_tests(true),
          number_style(DTestNumberStyle::ordinal),
          show_timing(D_INTERNAL_TEST_SUITE_TIMING != 0),
          time_unit(
              static_cast<DTestTimeUnit>(D_INTERNAL_TEST_SUITE_TIME_UNIT)),
          line_width(80),
          word_wrap(true),
          wrap_mode(DTestWrapMode::word),
          indent_width(2),
          color(static_cast<DTestColor>(D_INTERNAL_TEST_SUITE_COLOR)),
          document(test_doc_type::text),
          table(D_INTERNAL_TEST_SUITE_TABLE != 0),
          sinks(DTestSink::console),
          output_path(),
          ostream(nullptr),
          console((D_INTERNAL_TEST_SUITE_OUTPUT_STREAM == 1) ? stderr
                                                            : stdout),
          show((D_INTERNAL_TEST_SUITE_SHOW == 0)
                   ? DTestShow::failures_and_skipped
                   : DTestShow::all),
          max_failures(
              static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_MAX_FAILURES)),
          stop_on_failure(D_INTERNAL_TEST_SUITE_STOP_ON_FAILURE != 0),
          filter(),
          repeat(static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_REPEAT)),
          repeat_until(static_cast<DTestRepeatUntil>(
              D_INTERNAL_TEST_SUITE_REPEAT_UNTIL)),
          update(D_INTERNAL_TEST_SUITE_UPDATE != 0),
          timeout_ms(
              static_cast<unsigned long>(D_INTERNAL_TEST_SUITE_TIMEOUT_MS)),
          timeout_mode(static_cast<DTestTimeoutMode>(
              D_INTERNAL_TEST_SUITE_TIMEOUT_MODE)),
          listeners(true),
          hook_failure(static_cast<DTestHookFailure>(
              D_INTERNAL_TEST_SUITE_HOOK_FAILURE)),
          paused_tests(static_cast<DTestPausedTests>(
              D_INTERNAL_TEST_SUITE_PAUSED_TESTS)),
          array_diffs(
              static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_ARRAY_DIFFS)),
          report_junit(),
          format_test("{index}. {name} [{status}] {duration}"),
          format_module("{name}"),
          format_summary("{passed}/{total} passed, {failed} failed, "
                         "{skipped} skipped"),
          pack(static_cast<DTestOutputPack>(D_INTERNAL_TEST_OUTPUT_PACK)),
          compressor(
              static_cast<DTestCompressor>(D_INTERNAL_TEST_OUTPUT_CODEC)),
          archive_format(
              static_cast<DTestArchiveFormat>(D_INTERNAL_TEST_OUTPUT_FORMAT)),
          split(DTestOutputSplit::whole_run),
          routes()
          // compress_opts / archive_opts default-construct (backend defaults)
    {
        // a build that chose stored or compressed entries for DTest's
        // container sets the knob; -1 leaves it to the archive's own default
#if ( D_INTERNAL_TEST_OUTPUT_STORE_ONLY >= 0 )
        archive_opts.store_only = D_INTERNAL_TEST_OUTPUT_STORE_ONLY;
#endif

        // likewise the container's effort
#if ( D_INTERNAL_TEST_OUTPUT_LEVEL >= 0 )
        archive_opts.level = D_INTERNAL_TEST_OUTPUT_LEVEL;
#endif
    }

    // get
    //   the member a key names.
    template<DTestOption Key>
    D_NODISCARD const typename internal::DTestOptionSlot<Key>::value_type&
    get() const
    {
        return internal::DTestOptionSlot<Key>::of(*this);
    }

    // set
    //   sets the member a key names.
    template<DTestOption Key>
    void set(
        const typename internal::DTestOptionSlot<Key>::value_type& _value
    )
    {
        internal::DTestOptionSlot<Key>::of(*this) = _value;

        return;
    }
};

NS_INTERNAL

    // D_INTERNAL_TEST_SLOT
    //   macro: one key's slot - its value type and member.
    #define D_INTERNAL_TEST_SLOT(_key, _member, _type)                        \
        template<>                                                            \
        struct DTestOptionSlot<DTestOption::_key>                             \
        {                                                                     \
            typedef _type value_type;                                         \
                                                                              \
            static value_type& of(DTestOptionSet& _o)                         \
            {                                                                 \
                return _o._member;                                            \
            }                                                                 \
                                                                              \
            static const value_type& of(const DTestOptionSet& _o)             \
            {                                                                 \
                return _o._member;                                            \
            }                                                                 \
        };

    D_INTERNAL_TEST_SLOT(numbering,       number_tests,    bool)
    D_INTERNAL_TEST_SLOT(number_style,    number_style,    DTestNumberStyle)
    D_INTERNAL_TEST_SLOT(timing,          show_timing,     bool)
    D_INTERNAL_TEST_SLOT(time_unit,       time_unit,       DTestTimeUnit)
    D_INTERNAL_TEST_SLOT(line_width,      line_width,      std::size_t)
    D_INTERNAL_TEST_SLOT(word_wrap,       word_wrap,       bool)
    D_INTERNAL_TEST_SLOT(wrap_mode,       wrap_mode,       DTestWrapMode)
    D_INTERNAL_TEST_SLOT(indent_width,    indent_width,    std::size_t)
    D_INTERNAL_TEST_SLOT(color,           color,           DTestColor)
    D_INTERNAL_TEST_SLOT(document,        document,        test_doc_type)
    D_INTERNAL_TEST_SLOT(table,           table,           bool)
    D_INTERNAL_TEST_SLOT(destination,     sinks,           DTestSink)
    D_INTERNAL_TEST_SLOT(output_file,     output_path,     std::string)
    D_INTERNAL_TEST_SLOT(ostream,         ostream,         test_ostream_ptr)
    D_INTERNAL_TEST_SLOT(console,         console,         test_console_ptr)
    D_INTERNAL_TEST_SLOT(report_junit,    report_junit,    std::string)
    D_INTERNAL_TEST_SLOT(show,            show,            DTestShow)
    D_INTERNAL_TEST_SLOT(max_failures,    max_failures,    std::size_t)
    D_INTERNAL_TEST_SLOT(stop_on_failure, stop_on_failure, bool)
    D_INTERNAL_TEST_SLOT(filter,          filter,          std::string)
    D_INTERNAL_TEST_SLOT(repeat,          repeat,          std::size_t)
    D_INTERNAL_TEST_SLOT(repeat_until,    repeat_until,    DTestRepeatUntil)
    D_INTERNAL_TEST_SLOT(update,          update,          bool)
    D_INTERNAL_TEST_SLOT(timeout_ms,      timeout_ms,      unsigned long)
    D_INTERNAL_TEST_SLOT(timeout_mode,    timeout_mode,    DTestTimeoutMode)
    D_INTERNAL_TEST_SLOT(listeners,       listeners,       bool)
    D_INTERNAL_TEST_SLOT(hook_failure,    hook_failure,    DTestHookFailure)
    D_INTERNAL_TEST_SLOT(paused_tests,    paused_tests,    DTestPausedTests)
    D_INTERNAL_TEST_SLOT(array_diffs,     array_diffs,     std::size_t)
    D_INTERNAL_TEST_SLOT(format_test,     format_test,     std::string)
    D_INTERNAL_TEST_SLOT(format_module,   format_module,   std::string)
    D_INTERNAL_TEST_SLOT(format_summary,  format_summary,  std::string)
    D_INTERNAL_TEST_SLOT(pack,            pack,            DTestOutputPack)
    D_INTERNAL_TEST_SLOT(compressor,      compressor,      DTestCompressor)
    D_INTERNAL_TEST_SLOT(archive_format,  archive_format,  DTestArchiveFormat)
    D_INTERNAL_TEST_SLOT(compress_opts,   compress_opts,   compress_options)
    D_INTERNAL_TEST_SLOT(archive_opts,    archive_opts,    archive_options)
    D_INTERNAL_TEST_SLOT(split,           split,           DTestOutputSplit)
    D_INTERNAL_TEST_SLOT(routes,          routes,
                         std::vector<DTestRoute>)

    #undef D_INTERNAL_TEST_SLOT

NS_END  // internal


///////////////////////////////////////////////////////////////////////////////
///                B.III. FREE ACCESSORS  (the portable read seam)          ///
///////////////////////////////////////////////////////////////////////////////
//
//   ONE read accessor per knob - the surface the rest of the framework reads
// through.  The signature is spelled with an explicit `const T&`, so C++11
// needs no return-type deduction.

// D_INTERNAL_TEST_RO
//   macro: define a read accessor that fetches the member _member.  (_key is
// the slot key the member answers to; kept in the table as its index.)
#define D_INTERNAL_TEST_RO(_accessor, _key, _member, _type)                   \
    D_NODISCARD D_INLINE const _type&                                         \
    _accessor(                                                                \
        const DTestOptionSet& _o                                              \
    )                                                                         \
    {                                                                         \
        return _o._member;                                                    \
    }

//   the accessor table.  (accessor, slot key, member, value type.)
D_INTERNAL_TEST_RO(numbering,       DTestOption::numbering,       number_tests,
                   bool)
D_INTERNAL_TEST_RO(number_style,    DTestOption::number_style,    number_style,
                   DTestNumberStyle)
D_INTERNAL_TEST_RO(show_timing,     DTestOption::timing,          show_timing,
                   bool)
D_INTERNAL_TEST_RO(time_unit,       DTestOption::time_unit,       time_unit,
                   DTestTimeUnit)
D_INTERNAL_TEST_RO(line_width,      DTestOption::line_width,      line_width,
                   std::size_t)
D_INTERNAL_TEST_RO(word_wrap,       DTestOption::word_wrap,       word_wrap,
                   bool)
D_INTERNAL_TEST_RO(wrap_mode,       DTestOption::wrap_mode,       wrap_mode,
                   DTestWrapMode)
D_INTERNAL_TEST_RO(indent_width,    DTestOption::indent_width,    indent_width,
                   std::size_t)
D_INTERNAL_TEST_RO(color,           DTestOption::color,           color,
                   DTestColor)
D_INTERNAL_TEST_RO(document,        DTestOption::document,        document,
                   test_doc_type)
D_INTERNAL_TEST_RO(show_table,      DTestOption::table,           table,
                   bool)
D_INTERNAL_TEST_RO(sinks,           DTestOption::destination,     sinks,
                   DTestSink)
D_INTERNAL_TEST_RO(output_path,     DTestOption::output_file,     output_path,
                   std::string)
D_INTERNAL_TEST_RO(report_ostream,  DTestOption::ostream,         ostream,
                   test_ostream_ptr)
D_INTERNAL_TEST_RO(report_console,  DTestOption::console,         console,
                   test_console_ptr)
D_INTERNAL_TEST_RO(report_junit,    DTestOption::report_junit,    report_junit,
                   std::string)
D_INTERNAL_TEST_RO(show,            DTestOption::show,            show,
                   DTestShow)
D_INTERNAL_TEST_RO(max_failures,    DTestOption::max_failures,    max_failures,
                   std::size_t)
D_INTERNAL_TEST_RO(stop_on_failure, DTestOption::stop_on_failure,
                   stop_on_failure, bool)
D_INTERNAL_TEST_RO(run_filter,      DTestOption::filter,          filter,
                   std::string)
D_INTERNAL_TEST_RO(run_repeat,      DTestOption::repeat,          repeat,
                   std::size_t)
D_INTERNAL_TEST_RO(run_repeat_until, DTestOption::repeat_until,   repeat_until,
                   DTestRepeatUntil)
D_INTERNAL_TEST_RO(run_update,      DTestOption::update,          update,
                   bool)
D_INTERNAL_TEST_RO(run_timeout_ms,  DTestOption::timeout_ms,      timeout_ms,
                   unsigned long)
D_INTERNAL_TEST_RO(run_timeout_mode, DTestOption::timeout_mode,   timeout_mode,
                   DTestTimeoutMode)
D_INTERNAL_TEST_RO(run_listeners,   DTestOption::listeners,       listeners,
                   bool)
D_INTERNAL_TEST_RO(run_hook_failure, DTestOption::hook_failure,   hook_failure,
                   DTestHookFailure)
D_INTERNAL_TEST_RO(run_paused_tests, DTestOption::paused_tests,   paused_tests,
                   DTestPausedTests)
D_INTERNAL_TEST_RO(run_array_diffs, DTestOption::array_diffs,     array_diffs,
                   std::size_t)
D_INTERNAL_TEST_RO(format_test,     DTestOption::format_test,    format_test,
                   std::string)
D_INTERNAL_TEST_RO(format_module,  DTestOption::format_module,  format_module,
                   std::string)
D_INTERNAL_TEST_RO(format_summary, DTestOption::format_summary, format_summary,
                   std::string)
D_INTERNAL_TEST_RO(pack,           DTestOption::pack,           pack,
                   DTestOutputPack)
D_INTERNAL_TEST_RO(compressor,     DTestOption::compressor,     compressor,
                   DTestCompressor)
D_INTERNAL_TEST_RO(archive_format, DTestOption::archive_format, archive_format,
                   DTestArchiveFormat)
D_INTERNAL_TEST_RO(compress_opts,  DTestOption::compress_opts,  compress_opts,
                   compress_options)
D_INTERNAL_TEST_RO(archive_opts, DTestOption::archive_opts, archive_opts,
                   archive_options)
D_INTERNAL_TEST_RO(split,  DTestOption::split,   split,  DTestOutputSplit)
D_INTERNAL_TEST_RO(routes, DTestOption::routes,  routes,
                   std::vector<DTestRoute>)

#undef D_INTERNAL_TEST_RO

NS_INTERNAL

    // write_report
    //   internal: writes _length bytes of _text where a run's console report
    // goes: the option set's ostream when one is set, which wins, else _file
    // (stdout, unless the caller chose another); with neither, nowhere.  The
    // one seam every C++ console writer goes through, so an ostream set on
    // the options reaches them all (the owner's ruling of 2026-11-17).
    inline
    void write_report(
        const DTestOptionSet& _o,
        std::FILE*             _file,
        const char*            _text,
        std::size_t            _length
    )
    {
        // nothing to write
        if (_length == 0)
        {
            return;
        }

        // a run whose sinks leave out the console writes no console report
        if ((static_cast<unsigned>(_o.sinks) &
             static_cast<unsigned>(DTestSink::console)) == 0u)
        {
            return;
        }

        // the ostream wins over the console, the console over the file; the
        // console is the file unless the options name another
        std::FILE* const to = ( (_o.console != nullptr) &&
                                (_file == stdout) ) ? _o.console : _file;

        if (_o.ostream != nullptr)
        {
            (void)d_ostream_write(_o.ostream, _text, _length);
        }
        else if (to != nullptr)
        {
            (void)std::fwrite(_text, 1, _length, to);
        }

        return;
    }

    // write_reportf
    //   internal: write_report of printf-formatted text, of any length: a
    // line that outgrows the stack buffer is formatted again into one that
    // fits.
    inline
    void write_reportf(
        const DTestOptionSet& _o,
        std::FILE*             _file,
        const char*            _format,
        ...
    )
    {
        char    line[256];
        va_list args;
        va_list again;

        va_start(args, _format);
        va_copy(again, args);

        const int n = std::vsnprintf(line, sizeof(line), _format, args);

        va_end(args);

        // a formatting error writes nothing; a line that fit is written
        if (n < 0)
        {
            va_end(again);

            return;
        }

        if (static_cast<std::size_t>(n) < sizeof(line))
        {
            va_end(again);
            write_report(_o, _file, line, static_cast<std::size_t>(n));

            return;
        }

        std::string longer(static_cast<std::size_t>(n) + 1, '\0');

        (void)std::vsnprintf(&longer[0], longer.size(), _format, again);
        va_end(again);
        write_report(_o, _file, longer.data(), static_cast<std::size_t>(n));

        return;
    }

    // flush_report
    //   internal: flushes the option set's ostream, when one is set, so a
    // report written to it has reached its destination when a run returns.
    inline
    void flush_report(
        const DTestOptionSet& _o
    )
    {
        if (_o.ostream != nullptr)
        {
            (void)d_ostream_flush(_o.ostream);
        }

        return;
    }

NS_END  // internal


///////////////////////////////////////////////////////////////////////////////
///                B.IV. DEFAULT TEST OPTIONS  (the factory)                ///
///////////////////////////////////////////////////////////////////////////////

// default_test_options
//   function: a fully-defaulted configuration - numbered, ordinal, untimed,
// 80-column word-wrapped plain text to the console, showing all results, no
// failure cap, written UNPACKED.  The struct's constructor carries them; the
// factory is the spelling runners use.
//
// Return:
//   a complete, usable DTestOptionSet.
D_NODISCARD D_INLINE DTestOptionSet default_test_options()
{
    return DTestOptionSet();    // the struct's constructor carries the defaults
}


///////////////////////////////////////////////////////////////////////////////
///                B.V.  RESOLVE  (free fold over accessors)                ///
///////////////////////////////////////////////////////////////////////////////

// resolve
//   function: the flat configuration for a node described by _ctx.  Seeds a
// DTestResolved from the base knobs (read through the accessors, so the body is
// face-agnostic), then folds every route whose predicate matches _ctx, IN
// DECLARATION ORDER: toggles fold through their tristate; guarded values
// overwrite (later wins); sinks union (add) or replace (replace) the inherited
// set.  Free rather than a member: it reads through the accessors, as every
// consumer of the set does.
//
// Parameter(s):
//   _opts: the configuration to resolve against.
//   _ctx:  the facts of the node being resolved.
// Return:
//   the node's fully-decided configuration.
D_NODISCARD D_INLINE DTestResolved resolve(
    const DTestOptionSet& _opts,
    const DMatchContext&   _ctx
)
{
    DTestResolved r;
    std::size_t   i = 0;

    // seed from the base knobs (accessor reads - slot or member, transparently)
    r.number_tests = numbering(_opts);
    r.number_style = number_style(_opts);
    r.show_timing  = show_timing(_opts);
    r.time_unit    = time_unit(_opts);
    r.color        = (color(_opts) != DTestColor::never);
    r.sinks        = sinks(_opts);
    r.show         = show(_opts);
    r.document     = document(_opts);
    r.format       = format_test(_opts);
    r.line_width   = line_width(_opts);
    r.word_wrap    = word_wrap(_opts);
    r.wrap_mode    = wrap_mode(_opts);
    r.indent_width = indent_width(_opts);

    const std::vector<DTestRoute>& rts = routes(_opts);

    // fold every matching route in declaration order
    for (i = 0; i < rts.size(); ++i)
    {
        const DTestRoute& rt = rts[i];

        // a route contributes nothing unless its predicate matches
        if (!rt.match.evaluate(_ctx))
        {
            continue;
        }

        r.number_tests =
            internal::apply_tribool_helper(r.number_tests, rt.numbering);
        r.show_timing  =
            internal::apply_tribool_helper(r.show_timing, rt.timing);
        r.color        =
            internal::apply_tribool_helper(r.color, rt.color);

        // guarded scalar overrides: later matching route wins
        if (rt.has_show)
        {
            r.show = rt.show;
        }

        if (rt.has_format)
        {
            r.format = rt.format;
        }

        if (rt.has_document)
        {
            r.document = rt.document;
        }

        // sinks: union or replace per the route's mode
        if (rt.has_sinks)
        {
            if (rt.sink_mode == DTestSinkMode::replace)
            {
                r.sinks = rt.sinks;
            }
            else
            {
                r.sinks = (r.sinks | rt.sinks);
            }
        }
    }

    return r;
}


#if ( D_ENV_LANG_IS_CPP20_OR_HIGHER &&                                        \
      D_ENV_CPP_FEATURE_LANG_NONTYPE_TEMPLATE_ARGS )


///////////////////////////////////////////////////////////////////////////////
///                                                                         ///
///                   PART C - ROUTE AUTHORING  (C++20)                     ///
///                                                                         ///
///////////////////////////////////////////////////////////////////////////////

//   The type-level vocabulary for writing the conditional override list,
//   lowered
// to the std::vector<DTestRoute> that seeds the `routes` slot.  Routes are
// structural (a predicate is a tree; the list is ordered), so they ride the
// explicit option<> spelling rather than DOptionGenerator's flat stream.  The
// scalar knobs are NOT authored here - they are set imperatively (PART B.IV).


// ===========================================================================
// C.I.  payload carriers
// ===========================================================================
//   Each payload is a val_t<V> (meta/carrier.hpp), the framework's generic
// single-value carrier.  text carries a fixed_string authored at the literal
// boundary; the lowering reads its view().

// flag
//   alias: a boolean payload (a toggle's state).
template<bool B>
using DFlag = val_t<B>;

// choice
//   alias: an enumerated-value payload (a show mode, a sink, a document type).
template<auto Value>
using DChoice = val_t<Value>;

// text
//   alias: a string payload, carried as the authored fixed_string itself.
template<DFixedString Str>
using DText = val_t<Str>;


// ===========================================================================
// C.II. override sugar
// ===========================================================================
//   The node aliases honored as ROUTE OVERRIDES - exactly the set the route
// layer folds onto a DTestRoute (B.IV scalar knobs are set imperatively, so
// their sugar is retired).  Toggles read as tristates here.

// numbering_
//   type: force numbering on/off for the matching tests.
template<bool On = true>
using DNumbering = option<DTestOption::numbering, DFlag<On>>;

// timing_
//   type: time only / force-untime the matching tests.
template<bool On = true>
using DTiming = option<DTestOption::timing, DFlag<On>>;

// color_
//   type: force colorization on/off for the matching tests.
template<bool On = true>
using DColor = option<DTestOption::color, DFlag<On>>;

// show_
//   type: select which results reach the report for the matching tests.
template<DTestShow Show>
using DShow = option<DTestOption::show, DChoice<Show>>;

// document_
//   type: select the document format for the matching tests.
template<test_doc_type Doc>
using DDocument = option<DTestOption::document, DChoice<Doc>>;

// DFormatTest
//   type: set the per-test line template for the matching tests.
template<DFixedString Fmt>
using DFormatTest = option<DTestOption::format_test, DText<Fmt>>;

// destination_
//   type: REPLACE the inherited destination for the matching tests - route
// them exclusively there.
template<DTestSink Sink>
using DDestination =
    option<DTestOption::destination, DChoice<Sink>,
           DChoice<DTestSinkMode::replace>>;

// DDestinationAdd
//   type: ADD a destination for the matching tests - "also send these here"
// while everything else continues to its inherited sink(s).
template<DTestSink Sink>
using DDestinationAdd =
    option<DTestOption::destination,
           DChoice<Sink>,
           DChoice<DTestSinkMode::add>>;


// ===========================================================================
// C.III. DTestMatch + predicate vocabulary
// ===========================================================================

// DTestMatch
//   enum: the type-level predicate node-kind, parallel to the runtime
// DTestMatchKind.  A predicate is `option<DTestMatch::K, payload/child...>`.
enum class DTestMatch
{
    any,        // matches every node
    none,       // matches no node
    name_eq,    // name equals the carried literal
    name_has,   // name contains the carried literal
    name_re,    // name matches the carried regex literal
    kind_is,    // type_id equals the carried id
    status_is,  // status equals the carried status
    tag_has,    // tags contains the carried literal
    all_of,     // every child predicate matches
    any_of,     // some child predicate matches
    negate      // the single child predicate does not match
};

// DAnyTest
//   type: the always-true predicate.
using DAnyTest = option<DTestMatch::any>;

// DNoTest
//   type: the always-false predicate.
using DNoTest = option<DTestMatch::none>;

// DNameIs
//   type: matches a node whose name equals Name.
template<DFixedString Name>
using DNameIs = option<DTestMatch::name_eq, DText<Name>>;

// name_has
//   type: matches a node whose name contains Needle.
template<DFixedString Needle>
using DNameHas = option<DTestMatch::name_has, DText<Needle>>;

// name_re
//   type: matches a node whose name satisfies the regex Pattern.
template<DFixedString Pattern>
using DNameRe = option<DTestMatch::name_re, DText<Pattern>>;

// kind_is
//   type: matches a node whose DTestTypeId equals Id.
template<DTestTypeId Id>
using DKindIs = option<DTestMatch::kind_is, DChoice<Id>>;

// status_is
//   type: matches a node whose status equals Status.
template<DTestStatus Status>
using DStatusIs = option<DTestMatch::status_is, DChoice<Status>>;

// DTagIs
//   type: matches a node carrying the tag Tag.
template<DFixedString Tag>
using DTagIs = option<DTestMatch::tag_has, DText<Tag>>;

// all_of
//   type: the conjunction of the child predicates Predicates.
template<typename... Predicates>
using DAllOf = option<DTestMatch::all_of, Predicates...>;

// any_of
//   type: the disjunction of the child predicates Predicates.
template<typename... Predicates>
using DAnyOf = option<DTestMatch::any_of, Predicates...>;

// not_
//   type: the negation of the child predicate Pred.
template<typename Pred>
using DNot = option<DTestMatch::negate, Pred>;


// ===========================================================================
// C.IV. route_
// ===========================================================================

// DTestRouteTag
//   enum: the key of the route AUTHORING type.  Distinct from DTestOption (a
// route is not an option_set slot - the `routes` slot holds the LOWERED
// std::vector<DTestRoute>), so route_ never collides with a configuration key.
enum class DTestRouteTag
{
    route
};

// route_
//   type: one conditional override - a predicate followed by override options.
// Predicate is a PART C.III predicate and each Override is a C.II alias (a
// toggle read as a tristate, or a guarded value).  The args are an opaque,
// ordered pack.  Lowered to a DTestRoute by make_routes.
//
// Usage:
//   route_<DNameHas<"perf">, timing_<true>>                  // time only perf
//   route_<DNameIs<"login">, DDestinationAdd<DTestSink::console>>
template<typename    Predicate,
         typename... Overrides>
using DRoute = option<DTestRouteTag::route, Predicate, Overrides...>;


// ===========================================================================
// C.V.  lowering + make_routes
// ===========================================================================

NS_INTERNAL

    // - predicate lowering -------------------------------------------------

    // lower_predicate_helper
    //   trait: a type-level predicate (DTestMatch AST) -> DTestPredicate
    // (specialized per node-kind below).
    template<typename Pred>
    struct lower_predicate_helper;

    // lower_predicate_value_helper
    //   function: lower_predicate_helper<Pred>::go() as a callable, so a child
    // predicate lowers inline within a combinator's brace-init.
    template<typename Pred>
    D_NODISCARD DTestPredicate lower_predicate_value_helper()
    {
        return lower_predicate_helper<Pred>::go();
    }

    template<>
    struct lower_predicate_helper<option<DTestMatch::any>>
    {
        static DTestPredicate go() { return match_any(); }
    };

    template<>
    struct lower_predicate_helper<option<DTestMatch::none>>
    {
        static DTestPredicate go() { return match_none(); }
    };

    template<DFixedString Name>
    struct lower_predicate_helper<option<DTestMatch::name_eq, val_t<Name>>>
    {
        static
        DTestPredicate go()
        {
            return match_name(std::string(Name.view()));
        }
    };

    template<DFixedString Needle>
    struct lower_predicate_helper<option<DTestMatch::name_has, val_t<Needle>>>
    {
        static
        DTestPredicate go()
        {
            return match_name_contains(std::string(Needle.view()));
        }
    };

    template<DFixedString Pattern>
    struct lower_predicate_helper<option<DTestMatch::name_re, val_t<Pattern>>>
    {
        static
        DTestPredicate go()
        {
            return match_name_regex(std::string(Pattern.view()));
        }
    };

    template<DTestTypeId Id>
    struct lower_predicate_helper<option<DTestMatch::kind_is, val_t<Id>>>
    {
        static DTestPredicate go() { return match_kind(Id); }
    };

    template<DTestStatus Status>
    struct lower_predicate_helper<option<DTestMatch::status_is, val_t<Status>>>
    {
        static DTestPredicate go() { return match_status(Status); }
    };

    template<DFixedString Tag>
    struct lower_predicate_helper<option<DTestMatch::tag_has, val_t<Tag>>>
    {
        static
        DTestPredicate go()
        {
            return match_tag(std::string(Tag.view()));
        }
    };

    template<typename... Predicates>
    struct lower_predicate_helper<option<DTestMatch::all_of, Predicates...>>
    {
        static
        DTestPredicate go()
        {
            return match_all(
                std::vector<DTestPredicate>{
                    lower_predicate_value_helper<Predicates>()... });
        }
    };

    template<typename... Predicates>
    struct lower_predicate_helper<option<DTestMatch::any_of, Predicates...>>
    {
        static
        DTestPredicate go()
        {
            return match_any_of(
                std::vector<DTestPredicate>{
                    lower_predicate_value_helper<Predicates>()... });
        }
    };

    template<typename Pred>
    struct lower_predicate_helper<option<DTestMatch::negate, Pred>>
    {
        static
        DTestPredicate go()
        {
            return match_not(lower_predicate_value_helper<Pred>());
        }
    };


    // - route override lowering --------------------------------------------

    // DApplyRouteOverrideHelper
    //   trait: fold one override option onto a DTestRoute (primary handles the
    // toggles + values the route layer supports; an unsupported key trips the
    // static_assert so it is caught at the authoring boundary).
    template<typename Override>
    struct DApplyRouteOverrideHelper
    {
        static
        void to(
            DTestRoute&
        )
        {
            static_assert(sizeof(Override) == 0,
                "test route: this option is not supported as a route "
                "override.  Routes honor numbering_/timing_/color_ (as "
                "tristate toggles), show_, document_, format_test_, and "
                "destination_/destination_add_.");
        }
    };

    template<bool On>
    struct DApplyRouteOverrideHelper<option<DTestOption::numbering, val_t<On>>>
    {
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.numbering = On ? DTestTribool::on : DTestTribool::off;
        }
    };

    template<bool On>
    struct DApplyRouteOverrideHelper<option<DTestOption::timing, val_t<On>>>
    {
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.timing = On ? DTestTribool::on : DTestTribool::off;
        }
    };

    template<bool On>
    struct DApplyRouteOverrideHelper<option<DTestOption::color, val_t<On>>>
    {
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.color = On ? DTestTribool::on : DTestTribool::off;
        }
    };

    template<DTestShow Show>
    struct DApplyRouteOverrideHelper<option<DTestOption::show, val_t<Show>>>
    {
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_show = true;
            _r.show     = Show;
        }
    };

    template<test_doc_type Doc>
    struct DApplyRouteOverrideHelper<option<DTestOption::document, val_t<Doc>>>
    {
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_document = true;
            _r.document     = Doc;
        }
    };

    template<DFixedString Fmt>
    struct DApplyRouteOverrideHelper<option<DTestOption::format_test,
                                            val_t<Fmt>>>
    {
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_format = true;
            _r.format     = std::string(Fmt.view());
        }
    };

    template<DTestSink      Sink,
             DTestSinkMode Mode>
    struct DApplyRouteOverrideHelper<
        option<DTestOption::destination, val_t<Sink>, val_t<Mode>>>
    {
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_sinks = true;
            _r.sinks     = Sink;
            _r.sink_mode = Mode;
        }
    };


    // - route lowering -----------------------------------------------------

    // lower_route_helper
    //   trait: one route_ option -> DTestRoute.  Lowers the predicate child,
    // then folds each override onto the route in order.
    template<typename Route>
    struct lower_route_helper;

    template<typename    Predicate,
             typename... Overrides>
    struct lower_route_helper<
        option<DTestRouteTag::route, Predicate, Overrides...>>
    {
        static
        DTestRoute go()
        {
            DTestRoute r =
                make_route(lower_predicate_value_helper<Predicate>());

            // fold the overrides left to right (pack-expansion over a brace
            // list sequences the side effects)
            int sink[] = { 0,
                ( DApplyRouteOverrideHelper<Overrides>::to(r), 0 )... };
            (void) sink;

            return r;
        }
    };

NS_END  // internal


// make_routes
//   function: lower a pack of route_<> authoring types to a runtime
// std::vector<DTestRoute>, in declaration order, ready to seed the `routes`
// slot.  This free function replaces the former routes_ wrapper, which existed
// only to pack multiple routes under one option_set key.
//
// Usage:
//   opts.set<DTestOption::routes>(make_routes<
//       route_<DNameHas<"perf">, timing_<true>>,
//       route_<DNameIs<"login">, DDestinationAdd<DTestSink::console>> >());
template<typename... Routes>
D_NODISCARD std::vector<DTestRoute> make_routes()
{
    return std::vector<DTestRoute>{
        internal::lower_route_helper<Routes>::go()... };
}


#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && ... NONTYPE_TEMPLATE_ARGS


NS_END  // test
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEST_OPTIONS_HPP
