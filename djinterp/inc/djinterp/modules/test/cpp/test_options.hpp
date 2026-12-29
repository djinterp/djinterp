/*******************************************************************************
* djinterp [test]                                               test_options.hpp
*
* DTest's configuration vocabulary.
*   A configuration is a DTestOptionSet: one type at every level from the
* module's floor (C++11) up, a struct with a named member for each aspect, and
* keyed access to the same members, `get<DTestOption::K>()` and
* `set<DTestOption::K>(v)`. The framework reads it through free accessors.
*
*   One shape (2026.11.05). Until then the set was a DOptionSet<> from C++20
* and a plain struct below, so a level changed what a shared type was, which
* the C++ guide rules out ("no level changes what a shared type is"), and code
* that wrote an option needed an #if at each site: three runner tests broke at
* C++20 on it. The struct is now the type at every level, and keyed access is
* a pair of member templates over a trait for each key's slot, which C++11 can
* express; DOptionSet<> needs C++17. Both spellings,
* `opts.set<DTestOption::show>(v)` and `opts.show = v`, compile everywhere.
*
*   Three parts. Section 1, the run-time core (C++11, ungated), is what every
* other test module compiles against: the value enums the knobs range over,
* the DMatchContext a node presents to a route, the run-time DTestPredicate
* (and the builders of its values), DTestRoute (and make_route), and
* DTestResolved. They carry no auto non-type parameter, no carrier and no
* DOption<> of their own, so they sit at the framework's C++11 floor:
* test_kind.hpp holds a `const DTestOptionSet*` and test_session.hpp owns one.
* Section 2, the configuration set (one shape): DTestOption keys a member for
* each aspect; DTestOptionSet holds them, and its get<> and set<> reach a
* member by key. A layer of free accessors (line_width(opts), routes(opts) and
* the rest) is what the rest of the framework reads with.
* default_test_options() gives the framework's defaults, which the struct's
* constructor carries, and resolve() folds the routes for one node into a
* flat DTestResolved. Section 3, writing routes (C++20): the type-level
* vocabulary for the list of conditional overrides, a DTestMatch vocabulary of
* predicates and DRoute, which make_routes<...>() lowers to the
* std::vector<DTestRoute> the `routes` slot takes. Routes were always
* structural (a predicate is a tree; the list is ordered and repeatable), so
* they were never DOptionGenerator's concern; its flat stream of keys and
* values does not model them.
*
*   Writing knobs. Knobs are set on a default_test_options() result,
* `opts.set<DTestOption::line_width>(100)` or `opts.line_width = 100`, as
* several slots (output_file, the format_* templates, routes, and the
* compress_opts and archive_opts aggregates) carry run-time values of
* std::string, std::vector or class type. set<> covers every knob at every
* level.
*
*   Packing the output (compress_options.hpp, archive_options.hpp). A
* configuration can ask for the report file to be compressed or archived once
* the run is done. The knobs that choose (pack, compressor, archive_format)
* are slots of their own; the whole tuning of each codec and format rides two
* aggregate slots, compress_opts and archive_opts, which are all of
* compress_options.hpp and archive_options.hpp. Packing is decided for the
* whole report, so it sits on the set beside output_file and is left out of
* the per-node DTestResolved on purpose.
*
*   Sections 1 and 2 are C++11 (the module's floor), and the same at every
* level above it. Section 3 carries fixed_string literals and keeps the
* stricter D_ENV_CPP_FEATURE_LANG_NONTYPE_TEMPLATE_ARGS gate: a feature that
* exists from the level that can express it, beside a type that does not
* change. Below C++11 this header is empty.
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
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.19
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RUN-TIME CORE
    -----------------
    1.  The value enums
    2.  DMatchContext
    3.  DTestPredicate
    4.  The predicate builders
    5.  DTestRoute
    6.  DTestResolved
2.  THE CONFIGURATION SET
    ---------------------
    1.  DTestOption
    2.  DTestOptionSet
    3.  The slots
    4.  The accessors
    5.  Writing the console report
    6.  default_test_options
    7.  resolve
3.  WRITING ROUTES
    --------------
    1.  The payloads
    2.  The overrides
    3.  The predicates
    4.  DRoute
    5.  Lowering
    6.  make_routes
*/

#ifndef DJINTERP_TEST_OPTIONS_HPP
#define DJINTERP_TEST_OPTIONS_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstdarg>  // va_list, va_start, va_copy, va_end
#include <cstddef>  // std::size_t
#include <cstdio>   // std::FILE, std::fwrite, std::vsnprintf
#include <regex>    // std::regex
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                         // framework root
#include "../../../cpp/util/document/document_format.hpp"    // DDocumentFormat
#include "../../../cpp/util/compress/compress_options.hpp"   // DCompressOptions
#include "../../../cpp/util/archive/archive_options.hpp"     // DArchiveOptions
#include "../config/cpp/cfg_test_options.h"                  // packing defaults
#include "../config/c/cfg_test_suite.h"                      // the run's knobs
#include "../../../c/util/ostream/ostream.h"                 // dj_ostream
#include "./test_common.hpp"                                 // DTestStatus
#if ( D_ENV_LANG_IS_CPP20_OR_HIGHER &&                                        \
      D_ENV_CPP_FEATURE_LANG_NONTYPE_TEMPLATE_ARGS )
    // djinterp
    #include "../../../cpp/meta/carrier.hpp"       // val_t<>
    #include "../../../cpp/meta/fixed_string.hpp"  // DFixedString
    #include "../../../cpp/option/option.hpp"      // DOption<>
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && ... NONTYPE_TEMPLATE_ARGS


NS_DJINTERP
NS_TEST

// forward declarations
struct DTestOptionSet;  // defined in 2.2


//==============================================================================
// 1.  THE RUN-TIME CORE
//==============================================================================
//   C++11, ungated: what every other test module compiles against.

// 1.1    The value enums
//------------------------------------------------------------------------------
// test_doc_type
//   type: the format a report is rendered as: an alias of the framework's one
// format selector, DDocumentFormat. It was an enum of DTest's own, spelling a
// subset of the same idea, which needed a switch written by hand to bridge to
// the emit layer's doc_format and to output_packaging; the alias retires the
// bridge and, with it, the bugs of keeping three orders in step by hand.
//
//   One spelling changed: the plain default is `text`, not `txt` (the core
// enum's spelling wins, and "txt" survives as an alias format_from_name
// accepts in configuration strings). `xml`, `html` and `pdf` are unchanged, so
// a runner that only ever chose PDF is untouched. `markdown`, `tex` and `wiki`
// can be chosen here now for nothing: the emit layer already renders
// markdown, and had no way to be asked for it.
using test_doc_type = ::djinterp::DDocumentFormat;

// DTestSink
//   enum: a set of bits, one for each output destination: a report can be
// written to more than one at once (the console and a file), so the
// enumerators are powers of two and combine with the operators below.
enum class DTestSink : unsigned
{
    none    = 0u,
    console = 1u << 0,
    file    = 1u << 1
};

/**
 * @brief Gives the union of two sink sets.
 *
 * @param[in] _a  a set.
 * @param[in] _b  another.
 * @return every sink in either.
 */
D_NODISCARD D_CONSTEXPR
DTestSink
operator|(
    DTestSink _a,
    DTestSink _b
)
{
    return static_cast<DTestSink>(static_cast<unsigned>(_a)
                                  | static_cast<unsigned>(_b));
}

/**
 * @brief Gives the intersection of two sink sets.
 *
 * @param[in] _a  a set.
 * @param[in] _b  another.
 * @return every sink in both.
 */
D_NODISCARD D_CONSTEXPR
DTestSink
operator&(
    DTestSink _a,
    DTestSink _b
)
{
    return static_cast<DTestSink>(static_cast<unsigned>(_a)
                                  & static_cast<unsigned>(_b));
}

/**
 * @brief Gives the complement of a sink set, within the bits defined.
 *
 * @param[in] _a  the set.
 * @return every defined sink not in it.
 */
D_NODISCARD D_CONSTEXPR
DTestSink
operator~(
    DTestSink _a
)
{
    return static_cast<DTestSink>(
        ~static_cast<unsigned>(_a) &
        ( static_cast<unsigned>(DTestSink::console) |
          static_cast<unsigned>(DTestSink::file) ));
}

/**
 * @brief Adds the sinks of `_b` to `_a`.
 *
 * @param[in,out] _a  the set added to.
 * @param[in]     _b  the sinks to add.
 * @return `_a`.
 */
D_INLINE
DTestSink&
operator|=(
    DTestSink& _a,
    DTestSink  _b
)
{
    _a = (_a | _b);

    return _a;
}

/**
 * @brief Says whether `_set` holds every bit of `_bit`: the boolean question
 *        the scoped enum cannot answer by itself.
 *
 * @param[in] _set  the set.
 * @param[in] _bit  the sinks asked about.
 * @return `true` when `_set` holds them all and `_bit` is not none.
 */
D_NODISCARD D_CONSTEXPR
bool
test_sink_has(
    DTestSink _set,
    DTestSink _bit
)
{
    return ( ( (static_cast<unsigned>(_set) & static_cast<unsigned>(_bit)) ==
               static_cast<unsigned>(_bit) ) &&
             ( static_cast<unsigned>(_bit) != 0u ) );
}

// DTestSinkMode
//   enum: how a route's sinks combine with what it inherits: `add` unites
// them, `replace` overrides.
enum class DTestSinkMode
{
    add,
    replace
};

// DTestShow
//   enum: which results reach the report: `all` shows every test;
// `failures_only` and `failures_and_skipped` filter; `summary_only` writes
// only the closing counts; `silent` writes no report at all.
enum class DTestShow
{
    all,
    failures_only,
    failures_and_skipped,
    summary_only,
    silent
};

// DTestNumberStyle
//   enum: how tests are numbered: `none` leaves numbers out; `ordinal` is a
// flat 1, 2, 3; `hierarchical` is a dotted path that follows the tree.
enum class DTestNumberStyle
{
    none,
    ordinal,
    hierarchical
};

// DTestTimeUnit
//   enum: the unit times are shown in; `automatic` picks a readable unit for
// each magnitude.
enum class DTestTimeUnit
{
    ns,
    us,
    ms,
    s,
    automatic
};

// DTestWrapMode
//   enum: how a line too long for `line_width` is broken: `none` leaves it
// long; `word` breaks between words; `hard` breaks at the column.
enum class DTestWrapMode
{
    none,
    word,
    hard
};

// DTestTribool
//   enum: a route's toggle, with a state to inherit: `inherit` leaves the
// value inherited alone; `off` and `on` force it.
enum class DTestTribool
{
    inherit,
    off,
    on
};

// DTestColor
//   enum: when the report is in colour, value for value the C face's
// D_TEST_SUITE_COLOR_*. `automatic` is colour on a terminal that shows it,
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
// process, killed at its limit (`isolate`, built with D_CFG_TEST_ISOLATE).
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

// DTestBreak
//   enum: whether a failing check a test makes stops the program in a
// debugger, value for value the C face's D_TEST_SUITE_BREAK_*: never, when
// one is attached, or always.
enum class DTestBreak
{
    never    = 0,
    attached = 1,
    always   = 2
};

// DTestKeepTemp
//   enum: whether a test's temporary directory is kept when the test ends,
// value for value the C face's D_TEST_SUITE_KEEP_TEMP_*: never, when it
// failed, or always.
enum class DTestKeepTemp
{
    never  = 0,
    failed = 1,
    always = 2
};

// DTestJobsMode
//   enum: how a run's jobs run (test_jobs.h), value for value the C face's
// D_TEST_JOBS_AUTO and kin: a pool of worker processes where the system
// forks (`automatic`, the default); worker processes forked once (`pool`);
// a child process for each test (`child`); or threads (`thread`).
enum class DTestJobsMode
{
    automatic = 0,
    pool      = 1,
    child     = 2,
    thread    = 3
};

// DTestJobsReport
//   enum: how a run's jobs are told, value for value the C face's
// D_TEST_JOBS_ORDERED and _ENDED: in the run's order, or as each ends.
enum class DTestJobsReport
{
    ordered = 0,
    ended   = 1
};

// DTestJobsOrder
//   enum: the order a run's jobs are handed out in within a block, value for
// value the C face's D_TEST_JOBS_LONGEST and _RUN: the longest first by the
// state file's last times, or the run's order.
enum class DTestJobsOrder
{
    longest = 0,
    run     = 1
};

// DTestOutputPack
//   enum: what becomes of the report file once the run is done: `none` writes
// it as it is; `compress` runs it through one codec; `archive` puts it in a
// container as the one entry. The default is `none`, or the build's
// D_CFG_TEST_OUTPUT_PACK (cfg_test_options.h).
enum class DTestOutputPack
{
    none,
    compress,
    archive
};

// DTestOutputSplit
//   enum: whether a run writes one document (the whole report) or one for each
// module. It is apart from `pack`: per_module with archive is N documents in
// one container, with none N loose files, with compress N documents each
// through the codec. whole_run by default.
enum class DTestOutputSplit
{
    whole_run,
    per_module
};

// DTestCompressor
//   enum: the codec applied when `pack` is `compress`. `store` passes the
// bytes through; the rest each need their backend at run time. The
// framework's default is `gzip`, or the build's D_CFG_TEST_OUTPUT_CODEC; the
// fine tuning of each codec rides compress_opts.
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
//   enum: the container used when `pack` is `archive`. Each needs its backend
// at run time; making a `rar` needs the tool. The framework's default is
// `zip`, or the build's D_CFG_TEST_OUTPUT_FORMAT. The container's tuning
// rides archive_opts: store_only chooses stored or compressed entries, level
// the effort, and zip.method and sevenzip.method the method.
enum class DTestArchiveFormat
{
    zip,       // .zip
    tar,       // .tar (uncompressed)
    tar_gz,    // .tar.gz (gzip-compressed tarball)
    gz,        // .gz (single-entry gzip stream)
    sevenzip,  // .7z
    rar        // .rar (creation is tool-only)
};

// 1.2    DMatchContext
//------------------------------------------------------------------------------
// DMatchContext
//   struct: the facts one test node presents to a route's predicate when the
// options are resolved for it. A predicate reads only from here, so matching
// is a pure function of the context.
struct DMatchContext
{
    /**
     * @brief Makes an empty context: no name, id 0, pending, no tags.
     */
    DMatchContext()
        : name(),
          type_id(0),
          status(DTestStatus::pending),
          tags()
    {}

    std::string              name;     // the node's name
    DTestTypeId              type_id;  // its kind
    DTestStatus              status;   // its status
    std::vector<std::string> tags;     // its tags
};

// 1.3    DTestPredicate
//------------------------------------------------------------------------------
// DTestMatchKind
//   enum: the kind of a run-time predicate node: one value for each way of
// matching a node, the boolean combinators (all_of, any_of, negate) among
// them.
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
//   struct: the run-time form of a match: `kind` chooses which fields count.
// It is a tree of values, the shape a route carries and a `.dj` parser (or
// make_routes) would give.
struct DTestPredicate
{
    /**
     * @brief Makes the predicate that is always true (kind `any`).
     */
    DTestPredicate()
        : kind(DTestMatchKind::any),
          text(),
          type_id(0),
          status(DTestStatus::pending),
          kids()
    {}

    /**
     * @brief Says whether this predicate matches `_ctx`.
     *
     * @param[in] _ctx  the node's facts.
     * @return `true` when it matches.
     *
     * Pure; the combinators recurse over `kids`. name_re compiles `text` as a
     * std::regex.
     */
    D_NODISCARD
    bool evaluate(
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
                const std::regex re(text);

                return std::regex_search(_ctx.name,
                                         re);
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
                // a node matches when any of its tags is the operand
                for (std::size_t i = 0; i < _ctx.tags.size(); ++i)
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
                // and: one miss fails the whole
                for (std::size_t i = 0; i < kids.size(); ++i)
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
                // or: one hit satisfies the whole
                for (std::size_t i = 0; i < kids.size(); ++i)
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

    DTestMatchKind              kind;     // which fields count
    std::string                 text;     // a name, a pattern or a tag
    DTestTypeId                 type_id;  // a kind
    DTestStatus                 status;   // a status
    std::vector<DTestPredicate> kids;     // the children of a combinator
};

// 1.4    The predicate builders
//------------------------------------------------------------------------------
//   free constructors, each giving a DTestPredicate, so a configuration's
// routes can be put together by hand or by a parser without section 3's
// type-level vocabulary.

/**
 * @brief Makes the predicate that is always true.
 *
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_any()
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::any;

    return p;
}

/**
 * @brief Makes the predicate that is always false.
 *
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_none()
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::none;

    return p;
}

/**
 * @brief Makes a predicate matching a node named `_name`.
 *
 * @param[in] _name  the name; moved in.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_name(
    std::string _name
)
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::name_eq;
    p.text = static_cast<std::string&&>(_name);

    return p;
}

/**
 * @brief Makes a predicate matching a node whose name contains `_needle`.
 *
 * @param[in] _needle  the text; moved in.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_name_contains(
    std::string _needle
)
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::name_has;
    p.text = static_cast<std::string&&>(_needle);

    return p;
}

/**
 * @brief Makes a predicate matching a node whose name the std::regex
 *        `_pattern` finds.
 *
 * @param[in] _pattern  the pattern; moved in.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_name_regex(
    std::string _pattern
)
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::name_re;
    p.text = static_cast<std::string&&>(_pattern);

    return p;
}

/**
 * @brief Makes a predicate matching a node whose DTestTypeId is `_id`.
 *
 * @param[in] _id  the id.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_kind(
    DTestTypeId _id
)
{
    DTestPredicate p{};

    p.kind    = DTestMatchKind::kind_is;
    p.type_id = _id;

    return p;
}

/**
 * @brief Makes a predicate matching a node whose status is `_status`.
 *
 * @param[in] _status  the status.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_status(
    DTestStatus _status
)
{
    DTestPredicate p{};

    p.kind   = DTestMatchKind::status_is;
    p.status = _status;

    return p;
}

/**
 * @brief Makes a predicate matching a node with the tag `_tag`.
 *
 * @param[in] _tag  the tag; moved in.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_tag(
    std::string _tag
)
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::tag_has;
    p.text = static_cast<std::string&&>(_tag);

    return p;
}

/**
 * @brief Makes the and of `_kids`: it matches when every child does.
 *
 * @param[in] _kids  the children; moved in.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_all(
    std::vector<DTestPredicate> _kids
)
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::all_of;
    p.kids = static_cast<std::vector<DTestPredicate>&&>(_kids);

    return p;
}

/**
 * @brief Makes the or of `_kids`: it matches when some child does.
 *
 * @param[in] _kids  the children; moved in.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_any_of(
    std::vector<DTestPredicate> _kids
)
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::any_of;
    p.kids = static_cast<std::vector<DTestPredicate>&&>(_kids);

    return p;
}

/**
 * @brief Makes the negation of `_child`.
 *
 * @param[in] _child  the child; moved in.
 * @return the predicate.
 */
D_NODISCARD D_INLINE
DTestPredicate
match_not(
    DTestPredicate _child
)
{
    DTestPredicate p{};

    p.kind = DTestMatchKind::negate;
    p.kids.push_back(static_cast<DTestPredicate&&>(_child));

    return p;
}

// 1.5    DTestRoute
//------------------------------------------------------------------------------
// DTestRoute
//   struct: one conditional override. When `match` matches a node, the route
// adds the fields it sets to that node's resolved configuration. Toggles have
// three states; a value it overrides has a `has_*` guard, so a field unset is
// truly no opinion; `sinks` has, besides, a `sink_mode` of add or replace.
// Routes apply in the order declared (see resolve), so a later route that
// matches wins on any value it sets.
struct DTestRoute
{
    /**
     * @brief Makes a route that matches everything and overrides nothing:
     *        every toggle inherits, every guard is false.
     */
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

    DTestPredicate match;  // the nodes it applies to

    bool          has_sinks;  // whether it sets the sinks
    DTestSink     sinks;      // the sinks it sets
    DTestSinkMode sink_mode;  // added to, or replacing, those inherited

    DTestTribool timing;     // timing, forced or inherited
    DTestTribool numbering;  // numbering, forced or inherited
    DTestTribool color;      // colour, forced or inherited

    bool      has_show;  // whether it sets what is shown
    DTestShow show;      // what is shown

    bool        has_format;  // whether it sets the line's format
    std::string format;      // the format

    bool          has_document;  // whether it sets the document format
    test_doc_type document;      // the document format
};

/**
 * @brief Makes a route guarded by `_match`, overriding nothing yet.
 *
 * @param[in] _match  the predicate; moved in.
 * @return the route; set the fields wanted on it, a plain aggregate of public
 *         fields.
 *
 *     DTestRoute r = make_route(match_name_contains("perf"));
 *
 *     r.timing = DTestTribool::on;
 */
D_NODISCARD D_INLINE
DTestRoute
make_route(
    DTestPredicate _match
)
{
    DTestRoute r{};

    r.match = static_cast<DTestPredicate&&>(_match);

    return r;
}

// 1.6    DTestResolved
//------------------------------------------------------------------------------
// DTestResolved
//   struct: the flat configuration decided for one node: what the handler and
// the printer read once the base knobs and every route that matches are
// folded together. No guards and no third states are left.
struct DTestResolved
{
    bool             number_tests;  // whether it is numbered
    DTestNumberStyle number_style;  // how
    bool             show_timing;   // whether it is timed
    DTestTimeUnit    time_unit;     // in what unit
    bool             color;         // whether it is in colour
    DTestSink        sinks;         // where it goes
    DTestShow        show;          // what is shown
    test_doc_type    document;      // the document format
    std::string      format;        // the line's format
    std::size_t      line_width;    // the width of a line
    bool             word_wrap;     // whether lines wrap
    DTestWrapMode    wrap_mode;     // how
    std::size_t      indent_width;  // the width of a level
};

NS_INTERNAL

    /**
     * @brief Folds a route's toggle onto a value inherited.
     *
     * @param[in] _base  the value inherited.
     * @param[in] _t     the toggle.
     * @return `_base` for inherit; otherwise whether the toggle is on.
     */
    D_NODISCARD D_INLINE
    bool
    apply_tribool_helper(
        bool         _base,
        DTestTribool _t
    )
    {
        // inherit keeps the base
        if (_t == DTestTribool::inherit)
        {
            return _base;
        }

        return (_t == DTestTribool::on);
    }

NS_END  // internal


//==============================================================================
// 2.  THE CONFIGURATION SET
//==============================================================================
//   one shape, at every level.

// 2.1    DTestOption
//------------------------------------------------------------------------------
// DTestOption
//   enum: one value for each aspect that can be configured: the key of a
// DTestOptionSet member, as get<DTestOption::K>() and set<DTestOption::K>()
// take it. The packing aggregates (compress_opts, archive_opts) are slots in
// their own right carrying the whole tuning surface; the list of routes is one
// slot of std::vector<DTestRoute>. Each comment names the member's type.
enum class DTestOption
{
    // numbering and timing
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
    report_tap,       // field<std::string>    (a TAP stream's path, or -)
    report_json,      // field<std::string>    (a JSON stream's path, or -)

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
    break_on,         // field<DTestBreak>     (stop in a debugger)
    keep_temp,        // field<DTestKeepTemp>  (keep a test's directory)
    leak_check,       // field<bool>           (check each test for leaks)
    list,             // field<bool>           (name the tests, run none)
    shuffle,          // field<bool>           (a shuffled order)
    seed,             // field<re_std::uint32_t> (0 for the clock's)
    state,            // field<std::string>    (a state file's path)
    rerun_failed,     // field<bool>           (last time's failures only)
    failed_first,     // field<bool>           (last time's failures first)
    value_width,      // field<std::size_t>    (a value shown; 0 all of it)
    xpass_fails,      // field<bool>           (an unexpected pass fails)
    each,             // field<int>            (D_TEST_EACH_*: a table's cases)
    snapshot,         // field<int>            (D_TEST_SNAPSHOT_*)
    snapshot_path,    // field<std::string>    (a snapshot's path's template)
    snapshot_redact,  // field<std::string>    (a snapshot's rules)
    retries,          // field<std::size_t>    (more runs of a failing test)
    flaky_fails,      // field<bool>           (a flaky test fails the run)
    quarantine,       // field<std::string>    (failures that count not)
    assume,           // field<std::string>    (probes held to hold)
    deny,             // field<std::string>    (probes held not to)
    unknown_probe_fails,  // field<bool>       (asking an unknown one fails)
    list_probes,      // field<bool>           (print the probes, run none)
    jobs,             // field<std::size_t>    (tests at a time; 0 the cores)
    jobs_mode,        // field<DTestJobsMode>  (how they run)
    jobs_report,      // field<DTestJobsReport> (how they are told)
    jobs_order,       // field<DTestJobsOrder> (the order handed out)
    progress,         // field<int>            (D_TEST_SUITE_PROGRESS_*)
    durations,        // field<std::size_t>    (the slowest listed; 0 none)
    focus_fails,      // field<bool>           (focus forbidden: it fails)
    watch,            // field<bool>           (run again after a change)
    watch_paths,      // field<std::string>    (what a watch watches)
    watch_run,        // field<std::string>    (a command before it does)
    watch_interval,   // field<unsigned long>  (how often it looks, in ms)
    shard,            // field<std::string>    (K/N of a split run; "" all)
    shard_by,         // field<int>            (D_TEST_SUITE_SHARD_BY_*)
    shard_env,        // field<bool>           (with none, Bazel's shard)
    list_format,      // field<int>            (D_TEST_SUITE_LIST_*)
    type_names,       // field<bool>           (typed cases by their types)
    clock_step,       // field<unsigned long>  (a test clock's step, in us)
    clock_rate,       // field<unsigned long>  (its rate, in thousandths)
    clock_scope,      // field<int>            (D_TEST_CLOCK_THREAD, _PROCESS)
    child,            // field<int>            (D_TEST_CHILD_FORK, _EXEC)
    mock_calls,       // field<int>            (D_TEST_MOCK_CALLS_*)
    transcript_shell, // field<std::string>    (a transcript's shell)

    // formats ({key} placeholder templates)
    format_test,      // field<std::string>
    format_module,    // field<std::string>
    format_summary,   // field<std::string>

    // output packing
    pack,             // field<DTestOutputPack>
    compressor,       // field<DTestCompressor>
    archive_format,   // field<DTestArchiveFormat>
    compress_opts,    // field<DCompressOptions>   (complete codec tuning)
    archive_opts,     // field<DArchiveOptions>     (complete container tuning)
    split,            // field<DTestOutputSplit>   (whole-run vs per-module)

    // conditional overrides (the ordered list, as one slot)
    routes            // field<std::vector<DTestRoute>>
};

// 2.2    DTestOptionSet
//------------------------------------------------------------------------------
// DTestOstreamPtr
//   type: the ostream slot's value, a pointer to c/util/ostream's stream,
// named so that a `const` read of the slot qualifies the pointer.
typedef ::dj_ostream* DTestOstreamPtr;

// DTestConsolePtr
//   type: the console slot's value, the C stream the console report goes to
// when no ostream is set, named as DTestOstreamPtr is.
typedef std::FILE* DTestConsolePtr;

NS_INTERNAL

    // DTestOptionSlot
    //   struct: the member a DTestOption key names: its value_type, and a
    // reference to it. It is specialized once for each key after
    // DTestOptionSet; the primary is declared and never defined, so a key with
    // no slot fails to compile where it is first used.
    template<DTestOption Key>
    struct DTestOptionSlot;

NS_END  // internal

// DTestOptionSet
//   struct: the run-time configuration at every level: a named member for
// each aspect, made with the framework's defaults, and keyed access to the
// same members through get<>() and set<>().
struct DTestOptionSet
{
    /**
     * @brief Makes the framework's defaults.
     *
     * @warning Allocates.
     *
     * Numbered, ordinal, plain text wrapped by word at 80 columns, to the
     * console (no ostream), unpacked. The run's settings take the C face's
     * knobs (cfg_test_suite.h), so both faces run alike: with none set, every
     * result shown, the results table, colour on a terminal, untimed in the
     * automatic unit, no stop and no cap on failures, no filter, one run, no
     * update, no time limit (checked after the test when one is set),
     * listeners told, a failed setup skipping what it guards, a paused run's
     * tests reported, the first difference listed, no JUnit report, and
     * stdout. The packing slots take the build's defaults
     * (cfg_test_options.h): with no knob set, unpacked, with gzip and zip
     * primed, and archive_opts left to the archive's own defaults.
     */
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
          break_on(static_cast<DTestBreak>(D_INTERNAL_TEST_SUITE_BREAK)),
          keep_temp(
              static_cast<DTestKeepTemp>(D_INTERNAL_TEST_SUITE_KEEP_TEMP)),
          leak_check(D_INTERNAL_TEST_SUITE_LEAK_CHECK != 0),
          list(false),
          shuffle(D_INTERNAL_TEST_SUITE_SHUFFLE != 0),
          seed(static_cast<re_std::uint32_t>(
              D_INTERNAL_TEST_SUITE_SEED)),
          rerun_failed(false),
          failed_first(D_INTERNAL_TEST_SUITE_FAILED_FIRST != 0),
          value_width(
              static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_VALUE_WIDTH)),
          xpass_fails(D_INTERNAL_TEST_SUITE_XPASS_FAILS != 0),
          each(D_INTERNAL_TEST_SUITE_EACH),
          snapshot(D_INTERNAL_TEST_SUITE_SNAPSHOT),
          snapshot_path(D_CFG_TEST_SNAPSHOT_PATH),
          snapshot_redact(D_CFG_TEST_SNAPSHOT_REDACT),
          retries(static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_RETRIES)),
          flaky_fails(D_INTERNAL_TEST_SUITE_FLAKY_FAILS != 0),
          quarantine(D_CFG_TEST_QUARANTINE),
          assume(D_CFG_TEST_ASSUME),
          deny(D_CFG_TEST_DENY),
          unknown_probe_fails(D_INTERNAL_TEST_SUITE_UNKNOWN_PROBE_FAILS != 0),
          list_probes(false),
          jobs(static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_JOBS)),
          jobs_mode(static_cast<DTestJobsMode>(
              D_INTERNAL_TEST_SUITE_JOBS_MODE)),
          jobs_report(static_cast<DTestJobsReport>(
              D_INTERNAL_TEST_SUITE_JOBS_REPORT)),
          jobs_order(static_cast<DTestJobsOrder>(
              D_INTERNAL_TEST_SUITE_JOBS_ORDER)),
          progress(D_INTERNAL_TEST_SUITE_PROGRESS),
          durations(
              static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_DURATIONS)),
          focus_fails(D_INTERNAL_TEST_SUITE_FOCUS_FAILS != 0),
          watch(D_INTERNAL_TEST_SUITE_WATCH != 0),
          watch_paths(D_CFG_TEST_WATCH_PATHS),
          watch_run(D_CFG_TEST_WATCH_RUN),
          watch_interval(static_cast<unsigned long>(
              D_INTERNAL_TEST_SUITE_WATCH_INTERVAL)),
          shard(D_CFG_TEST_SHARD),
          shard_by(D_INTERNAL_TEST_SUITE_SHARD_BY),
          shard_env(D_INTERNAL_TEST_SUITE_SHARD_ENV != 0),
          list_format(D_INTERNAL_TEST_SUITE_LIST_FORMAT),
          type_names(D_INTERNAL_TEST_SUITE_TYPE_NAMES != 0),
          clock_step(static_cast<unsigned long>(
              D_INTERNAL_TEST_SUITE_CLOCK_STEP_US)),
          clock_rate(static_cast<unsigned long>(
              D_INTERNAL_TEST_SUITE_CLOCK_RATE)),
          clock_scope(D_INTERNAL_TEST_SUITE_CLOCK_SCOPE),
          child(D_INTERNAL_TEST_SUITE_CHILD),
          mock_calls(D_INTERNAL_TEST_SUITE_MOCK_CALLS),
          transcript_shell(D_CFG_TEST_TRANSCRIPT_SHELL),
          report_junit(),
          report_tap(),
          report_json(),
          state(),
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
          // compress_opts and archive_opts are made with the backends'
          // defaults
    {
        // a build that chose stored or compressed entries for DTest's
        // container sets the knob; -1 leaves it to the archive's default
#if ( D_INTERNAL_TEST_OUTPUT_STORE_ONLY >= 0 )
        archive_opts.store_only = D_INTERNAL_TEST_OUTPUT_STORE_ONLY;
#endif  // D_INTERNAL_TEST_OUTPUT_STORE_ONLY >= 0

        // so too the container's effort
#if ( D_INTERNAL_TEST_OUTPUT_LEVEL >= 0 )
        archive_opts.level = D_INTERNAL_TEST_OUTPUT_LEVEL;
#endif  // D_INTERNAL_TEST_OUTPUT_LEVEL >= 0
    }

    /**
     * @brief Gives the member `Key` names.
     *
     * @return the member, read-only.
     */
    template<DTestOption Key>
    D_NODISCARD
    const typename internal::DTestOptionSlot<Key>::value_type& get() const
    {
        return internal::DTestOptionSlot<Key>::of(*this);
    }

    /**
     * @brief Sets the member `Key` names.
     *
     * @param[in] _value  the value; copied.
     */
    template<DTestOption Key>
    void set(
        const typename internal::DTestOptionSlot<Key>::value_type& _value
    )
    {
        internal::DTestOptionSlot<Key>::of(*this) = _value;

        return;
    }

    bool                    number_tests;     // numbering
    DTestNumberStyle        number_style;     // number_style
    bool                    show_timing;      // timing
    DTestTimeUnit           time_unit;        // time_unit
    std::size_t             line_width;       // line_width
    bool                    word_wrap;        // word_wrap
    DTestWrapMode           wrap_mode;        // wrap_mode
    std::size_t             indent_width;     // indent_width
    DTestColor              color;            // color
    test_doc_type           document;         // document
    bool                    table;            // table
    DTestSink               sinks;            // destination
    std::string             output_path;      // output_file
    DTestOstreamPtr         ostream;          // ostream
    DTestConsolePtr         console;          // console
    DTestShow               show;             // show
    std::size_t             max_failures;     // max_failures
    bool                    stop_on_failure;  // stop_on_failure
    std::string             filter;           // filter
    std::size_t             repeat;           // repeat
    DTestRepeatUntil        repeat_until;     // repeat_until
    bool                    update;           // update
    unsigned long           timeout_ms;       // timeout_ms
    DTestTimeoutMode        timeout_mode;     // timeout_mode
    bool                    listeners;        // listeners
    DTestHookFailure        hook_failure;     // hook_failure
    DTestPausedTests        paused_tests;     // paused_tests
    std::size_t             array_diffs;      // array_diffs
    DTestBreak              break_on;         // break_on
    DTestKeepTemp           keep_temp;        // keep_temp
    bool                    leak_check;       // leak_check
    bool                    list;             // list
    bool                    shuffle;          // shuffle
    re_std::uint32_t        seed;             // seed
    bool                    rerun_failed;     // rerun_failed
    bool                    failed_first;     // failed_first
    std::size_t             value_width;      // value_width
    bool                    xpass_fails;      // xpass_fails
    int                     each;             // each
    int                     snapshot;         // snapshot
    std::string             snapshot_path;    // snapshot_path
    std::string             snapshot_redact;  // snapshot_redact
    std::size_t             retries;          // retries
    bool                    flaky_fails;      // flaky_fails
    std::string             quarantine;       // quarantine
    std::string             assume;           // assume
    std::string             deny;             // deny
    bool                    unknown_probe_fails;  // unknown_probe_fails
    bool                    list_probes;      // list_probes
    std::size_t             jobs;             // jobs
    DTestJobsMode           jobs_mode;        // jobs_mode
    DTestJobsReport         jobs_report;      // jobs_report
    DTestJobsOrder          jobs_order;       // jobs_order
    int                     progress;         // progress
    std::size_t             durations;        // durations
    bool                    focus_fails;      // focus_fails
    bool                    watch;            // watch
    std::string             watch_paths;      // watch_paths
    std::string             watch_run;        // watch_run
    unsigned long           watch_interval;   // watch_interval
    std::string             shard;            // shard
    int                     shard_by;         // shard_by
    bool                    shard_env;        // shard_env
    int                     list_format;      // list_format
    bool                    type_names;       // type_names
    unsigned long           clock_step;       // clock_step
    unsigned long           clock_rate;       // clock_rate
    int                     clock_scope;      // clock_scope
    int                     child;            // child
    int                     mock_calls;       // mock_calls
    std::string             transcript_shell; // transcript_shell
    std::string             report_junit;     // report_junit
    std::string             report_tap;       // report_tap
    std::string             report_json;      // report_json
    std::string             state;            // state
    std::string             format_test;      // format_test
    std::string             format_module;    // format_module
    std::string             format_summary;   // format_summary
    DTestOutputPack         pack;             // pack
    DTestCompressor         compressor;       // compressor
    DTestArchiveFormat      archive_format;   // archive_format
    DCompressOptions        compress_opts;    // compress_opts
    DArchiveOptions         archive_opts;     // archive_opts
    DTestOutputSplit        split;            // split
    std::vector<DTestRoute> routes;           // routes
};

// 2.3    The slots
//------------------------------------------------------------------------------
NS_INTERNAL

    // D_INTERNAL_TEST_SLOT
    //   macro: one key's slot: a DTestOptionSlot specialization giving the
    // member's value type and, through of(), the member of a set, writable or
    // read-only.
    #define D_INTERNAL_TEST_SLOT(_key, _member, _type)                        \
        template<>                                                            \
        struct DTestOptionSlot<DTestOption::_key>                             \
        {                                                                     \
            typedef _type value_type;                                         \
                                                                              \
            static                                                            \
            value_type& of(                                                   \
                DTestOptionSet& _o                                            \
            )                                                                 \
            {                                                                 \
                return _o._member;                                            \
            }                                                                 \
                                                                              \
            static                                                            \
            const value_type& of(                                             \
                const DTestOptionSet& _o                                      \
            )                                                                 \
            {                                                                 \
                return _o._member;                                            \
            }                                                                 \
        };

    D_INTERNAL_TEST_SLOT(numbering,
                         number_tests,
                         bool)
    D_INTERNAL_TEST_SLOT(number_style,
                         number_style,
                         DTestNumberStyle)
    D_INTERNAL_TEST_SLOT(timing,
                         show_timing,
                         bool)
    D_INTERNAL_TEST_SLOT(time_unit,
                         time_unit,
                         DTestTimeUnit)
    D_INTERNAL_TEST_SLOT(line_width,
                         line_width,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(word_wrap,
                         word_wrap,
                         bool)
    D_INTERNAL_TEST_SLOT(wrap_mode,
                         wrap_mode,
                         DTestWrapMode)
    D_INTERNAL_TEST_SLOT(indent_width,
                         indent_width,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(color,
                         color,
                         DTestColor)
    D_INTERNAL_TEST_SLOT(document,
                         document,
                         test_doc_type)
    D_INTERNAL_TEST_SLOT(table,
                         table,
                         bool)
    D_INTERNAL_TEST_SLOT(destination,
                         sinks,
                         DTestSink)
    D_INTERNAL_TEST_SLOT(output_file,
                         output_path,
                         std::string)
    D_INTERNAL_TEST_SLOT(ostream,
                         ostream,
                         DTestOstreamPtr)
    D_INTERNAL_TEST_SLOT(console,
                         console,
                         DTestConsolePtr)
    D_INTERNAL_TEST_SLOT(report_junit,
                         report_junit,
                         std::string)
    D_INTERNAL_TEST_SLOT(report_tap,
                         report_tap,
                         std::string)
    D_INTERNAL_TEST_SLOT(report_json,
                         report_json,
                         std::string)
    D_INTERNAL_TEST_SLOT(show,
                         show,
                         DTestShow)
    D_INTERNAL_TEST_SLOT(max_failures,
                         max_failures,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(stop_on_failure,
                         stop_on_failure,
                         bool)
    D_INTERNAL_TEST_SLOT(filter,
                         filter,
                         std::string)
    D_INTERNAL_TEST_SLOT(repeat,
                         repeat,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(repeat_until,
                         repeat_until,
                         DTestRepeatUntil)
    D_INTERNAL_TEST_SLOT(update,
                         update,
                         bool)
    D_INTERNAL_TEST_SLOT(timeout_ms,
                         timeout_ms,
                         unsigned long)
    D_INTERNAL_TEST_SLOT(timeout_mode,
                         timeout_mode,
                         DTestTimeoutMode)
    D_INTERNAL_TEST_SLOT(listeners,
                         listeners,
                         bool)
    D_INTERNAL_TEST_SLOT(hook_failure,
                         hook_failure,
                         DTestHookFailure)
    D_INTERNAL_TEST_SLOT(paused_tests,
                         paused_tests,
                         DTestPausedTests)
    D_INTERNAL_TEST_SLOT(array_diffs,
                         array_diffs,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(break_on,
                         break_on,
                         DTestBreak)
    D_INTERNAL_TEST_SLOT(keep_temp,
                         keep_temp,
                         DTestKeepTemp)
    D_INTERNAL_TEST_SLOT(leak_check,
                         leak_check,
                         bool)
    D_INTERNAL_TEST_SLOT(list,
                         list,
                         bool)
    D_INTERNAL_TEST_SLOT(shuffle,
                         shuffle,
                         bool)
    D_INTERNAL_TEST_SLOT(seed,
                         seed,
                         re_std::uint32_t)
    D_INTERNAL_TEST_SLOT(state,
                         state,
                         std::string)
    D_INTERNAL_TEST_SLOT(rerun_failed,
                         rerun_failed,
                         bool)
    D_INTERNAL_TEST_SLOT(failed_first,
                         failed_first,
                         bool)
    D_INTERNAL_TEST_SLOT(value_width,
                         value_width,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(xpass_fails,
                         xpass_fails,
                         bool)
    D_INTERNAL_TEST_SLOT(each,
                         each,
                         int)
    D_INTERNAL_TEST_SLOT(snapshot,
                         snapshot,
                         int)
    D_INTERNAL_TEST_SLOT(snapshot_path,
                         snapshot_path,
                         std::string)
    D_INTERNAL_TEST_SLOT(snapshot_redact,
                         snapshot_redact,
                         std::string)
    D_INTERNAL_TEST_SLOT(retries,
                         retries,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(flaky_fails,
                         flaky_fails,
                         bool)
    D_INTERNAL_TEST_SLOT(quarantine,
                         quarantine,
                         std::string)
    D_INTERNAL_TEST_SLOT(assume,
                         assume,
                         std::string)
    D_INTERNAL_TEST_SLOT(deny,
                         deny,
                         std::string)
    D_INTERNAL_TEST_SLOT(unknown_probe_fails,
                         unknown_probe_fails,
                         bool)
    D_INTERNAL_TEST_SLOT(list_probes,
                         list_probes,
                         bool)
    D_INTERNAL_TEST_SLOT(jobs,
                         jobs,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(jobs_mode,
                         jobs_mode,
                         DTestJobsMode)
    D_INTERNAL_TEST_SLOT(jobs_report,
                         jobs_report,
                         DTestJobsReport)
    D_INTERNAL_TEST_SLOT(jobs_order,
                         jobs_order,
                         DTestJobsOrder)
    D_INTERNAL_TEST_SLOT(progress,
                         progress,
                         int)
    D_INTERNAL_TEST_SLOT(durations,
                         durations,
                         std::size_t)
    D_INTERNAL_TEST_SLOT(focus_fails,
                         focus_fails,
                         bool)
    D_INTERNAL_TEST_SLOT(watch,
                         watch,
                         bool)
    D_INTERNAL_TEST_SLOT(watch_paths,
                         watch_paths,
                         std::string)
    D_INTERNAL_TEST_SLOT(watch_run,
                         watch_run,
                         std::string)
    D_INTERNAL_TEST_SLOT(watch_interval,
                         watch_interval,
                         unsigned long)
    D_INTERNAL_TEST_SLOT(shard,
                         shard,
                         std::string)
    D_INTERNAL_TEST_SLOT(shard_by,
                         shard_by,
                         int)
    D_INTERNAL_TEST_SLOT(shard_env,
                         shard_env,
                         bool)
    D_INTERNAL_TEST_SLOT(list_format,
                         list_format,
                         int)
    D_INTERNAL_TEST_SLOT(type_names,
                         type_names,
                         bool)
    D_INTERNAL_TEST_SLOT(clock_step,
                         clock_step,
                         unsigned long)
    D_INTERNAL_TEST_SLOT(clock_rate,
                         clock_rate,
                         unsigned long)
    D_INTERNAL_TEST_SLOT(clock_scope,
                         clock_scope,
                         int)
    D_INTERNAL_TEST_SLOT(child,
                         child,
                         int)
    D_INTERNAL_TEST_SLOT(mock_calls,
                         mock_calls,
                         int)
    D_INTERNAL_TEST_SLOT(transcript_shell,
                         transcript_shell,
                         std::string)
    D_INTERNAL_TEST_SLOT(format_test,
                         format_test,
                         std::string)
    D_INTERNAL_TEST_SLOT(format_module,
                         format_module,
                         std::string)
    D_INTERNAL_TEST_SLOT(format_summary,
                         format_summary,
                         std::string)
    D_INTERNAL_TEST_SLOT(pack,
                         pack,
                         DTestOutputPack)
    D_INTERNAL_TEST_SLOT(compressor,
                         compressor,
                         DTestCompressor)
    D_INTERNAL_TEST_SLOT(archive_format,
                         archive_format,
                         DTestArchiveFormat)
    D_INTERNAL_TEST_SLOT(compress_opts,
                         compress_opts,
                         DCompressOptions)
    D_INTERNAL_TEST_SLOT(archive_opts,
                         archive_opts,
                         DArchiveOptions)
    D_INTERNAL_TEST_SLOT(split,
                         split,
                         DTestOutputSplit)
    D_INTERNAL_TEST_SLOT(routes,
                         routes,
                         std::vector<DTestRoute>)

    #undef D_INTERNAL_TEST_SLOT

NS_END  // internal

// 2.4    The accessors
//------------------------------------------------------------------------------
//   one accessor to read each knob: the surface the rest of the framework
// reads with. Each is spelled with an explicit `const T&`, so C++11 needs no
// deduction of the return type.

// D_INTERNAL_TEST_RO
//   macro: defines an accessor `_accessor` reading the member `_member` of
// type `_type`; `_key`, the slot key the member answers to, is kept in the
// table as its index.
#define D_INTERNAL_TEST_RO(_accessor, _key, _member, _type)                   \
    D_NODISCARD                                                               \
    D_INLINE                                                                  \
    const _type&                                                              \
    _accessor(                                                                \
        const DTestOptionSet& _o                                              \
    )                                                                         \
    {                                                                         \
        return _o._member;                                                    \
    }

// the table: the accessor, the slot's key, the member and the value's type
D_INTERNAL_TEST_RO(numbering,
                   DTestOption::numbering,
                   number_tests,
                   bool)
D_INTERNAL_TEST_RO(number_style,
                   DTestOption::number_style,
                   number_style,
                   DTestNumberStyle)
D_INTERNAL_TEST_RO(show_timing,
                   DTestOption::timing,
                   show_timing,
                   bool)
D_INTERNAL_TEST_RO(time_unit,
                   DTestOption::time_unit,
                   time_unit,
                   DTestTimeUnit)
D_INTERNAL_TEST_RO(line_width,
                   DTestOption::line_width,
                   line_width,
                   std::size_t)
D_INTERNAL_TEST_RO(word_wrap,
                   DTestOption::word_wrap,
                   word_wrap,
                   bool)
D_INTERNAL_TEST_RO(wrap_mode,
                   DTestOption::wrap_mode,
                   wrap_mode,
                   DTestWrapMode)
D_INTERNAL_TEST_RO(indent_width,
                   DTestOption::indent_width,
                   indent_width,
                   std::size_t)
D_INTERNAL_TEST_RO(color,
                   DTestOption::color,
                   color,
                   DTestColor)
D_INTERNAL_TEST_RO(document,
                   DTestOption::document,
                   document,
                   test_doc_type)
D_INTERNAL_TEST_RO(show_table,
                   DTestOption::table,
                   table,
                   bool)
D_INTERNAL_TEST_RO(sinks,
                   DTestOption::destination,
                   sinks,
                   DTestSink)
D_INTERNAL_TEST_RO(output_path,
                   DTestOption::output_file,
                   output_path,
                   std::string)
D_INTERNAL_TEST_RO(report_ostream,
                   DTestOption::ostream,
                   ostream,
                   DTestOstreamPtr)
D_INTERNAL_TEST_RO(report_console,
                   DTestOption::console,
                   console,
                   DTestConsolePtr)
D_INTERNAL_TEST_RO(report_junit,
                   DTestOption::report_junit,
                   report_junit,
                   std::string)
D_INTERNAL_TEST_RO(report_tap,
                   DTestOption::report_tap,
                   report_tap,
                   std::string)
D_INTERNAL_TEST_RO(report_json,
                   DTestOption::report_json,
                   report_json,
                   std::string)
D_INTERNAL_TEST_RO(show,
                   DTestOption::show,
                   show,
                   DTestShow)
D_INTERNAL_TEST_RO(max_failures,
                   DTestOption::max_failures,
                   max_failures,
                   std::size_t)
D_INTERNAL_TEST_RO(stop_on_failure,
                   DTestOption::stop_on_failure,
                   stop_on_failure,
                   bool)
D_INTERNAL_TEST_RO(run_filter,
                   DTestOption::filter,
                   filter,
                   std::string)
D_INTERNAL_TEST_RO(run_repeat,
                   DTestOption::repeat,
                   repeat,
                   std::size_t)
D_INTERNAL_TEST_RO(run_repeat_until,
                   DTestOption::repeat_until,
                   repeat_until,
                   DTestRepeatUntil)
D_INTERNAL_TEST_RO(run_update,
                   DTestOption::update,
                   update,
                   bool)
D_INTERNAL_TEST_RO(run_timeout_ms,
                   DTestOption::timeout_ms,
                   timeout_ms,
                   unsigned long)
D_INTERNAL_TEST_RO(run_timeout_mode,
                   DTestOption::timeout_mode,
                   timeout_mode,
                   DTestTimeoutMode)
D_INTERNAL_TEST_RO(run_listeners,
                   DTestOption::listeners,
                   listeners,
                   bool)
D_INTERNAL_TEST_RO(run_hook_failure,
                   DTestOption::hook_failure,
                   hook_failure,
                   DTestHookFailure)
D_INTERNAL_TEST_RO(run_paused_tests,
                   DTestOption::paused_tests,
                   paused_tests,
                   DTestPausedTests)
D_INTERNAL_TEST_RO(run_array_diffs,
                   DTestOption::array_diffs,
                   array_diffs,
                   std::size_t)
D_INTERNAL_TEST_RO(run_break,
                   DTestOption::break_on,
                   break_on,
                   DTestBreak)
D_INTERNAL_TEST_RO(run_keep_temp,
                   DTestOption::keep_temp,
                   keep_temp,
                   DTestKeepTemp)
D_INTERNAL_TEST_RO(run_leak_check,
                   DTestOption::leak_check,
                   leak_check,
                   bool)
D_INTERNAL_TEST_RO(run_list,
                   DTestOption::list,
                   list,
                   bool)
D_INTERNAL_TEST_RO(run_shuffle,
                   DTestOption::shuffle,
                   shuffle,
                   bool)
D_INTERNAL_TEST_RO(run_seed,
                   DTestOption::seed,
                   seed,
                   re_std::uint32_t)
D_INTERNAL_TEST_RO(run_state,
                   DTestOption::state,
                   state,
                   std::string)
D_INTERNAL_TEST_RO(run_rerun_failed,
                   DTestOption::rerun_failed,
                   rerun_failed,
                   bool)
D_INTERNAL_TEST_RO(run_failed_first,
                   DTestOption::failed_first,
                   failed_first,
                   bool)
D_INTERNAL_TEST_RO(run_value_width,
                   DTestOption::value_width,
                   value_width,
                   std::size_t)
D_INTERNAL_TEST_RO(run_xpass_fails,
                   DTestOption::xpass_fails,
                   xpass_fails,
                   bool)
D_INTERNAL_TEST_RO(run_each,
                   DTestOption::each,
                   each,
                   int)
D_INTERNAL_TEST_RO(run_snapshot,
                   DTestOption::snapshot,
                   snapshot,
                   int)
D_INTERNAL_TEST_RO(run_snapshot_path,
                   DTestOption::snapshot_path,
                   snapshot_path,
                   std::string)
D_INTERNAL_TEST_RO(run_snapshot_redact,
                   DTestOption::snapshot_redact,
                   snapshot_redact,
                   std::string)
D_INTERNAL_TEST_RO(run_retries,
                   DTestOption::retries,
                   retries,
                   std::size_t)
D_INTERNAL_TEST_RO(run_flaky_fails,
                   DTestOption::flaky_fails,
                   flaky_fails,
                   bool)
D_INTERNAL_TEST_RO(run_quarantine,
                   DTestOption::quarantine,
                   quarantine,
                   std::string)
D_INTERNAL_TEST_RO(run_assume,
                   DTestOption::assume,
                   assume,
                   std::string)
D_INTERNAL_TEST_RO(run_deny,
                   DTestOption::deny,
                   deny,
                   std::string)
D_INTERNAL_TEST_RO(run_unknown_probe_fails,
                   DTestOption::unknown_probe_fails,
                   unknown_probe_fails,
                   bool)
D_INTERNAL_TEST_RO(run_list_probes,
                   DTestOption::list_probes,
                   list_probes,
                   bool)
D_INTERNAL_TEST_RO(run_jobs,
                   DTestOption::jobs,
                   jobs,
                   std::size_t)
D_INTERNAL_TEST_RO(run_jobs_mode,
                   DTestOption::jobs_mode,
                   jobs_mode,
                   DTestJobsMode)
D_INTERNAL_TEST_RO(run_jobs_report,
                   DTestOption::jobs_report,
                   jobs_report,
                   DTestJobsReport)
D_INTERNAL_TEST_RO(run_jobs_order,
                   DTestOption::jobs_order,
                   jobs_order,
                   DTestJobsOrder)
D_INTERNAL_TEST_RO(run_progress,
                   DTestOption::progress,
                   progress,
                   int)
D_INTERNAL_TEST_RO(run_durations,
                   DTestOption::durations,
                   durations,
                   std::size_t)
D_INTERNAL_TEST_RO(run_focus_fails,
                   DTestOption::focus_fails,
                   focus_fails,
                   bool)
D_INTERNAL_TEST_RO(run_watch,
                   DTestOption::watch,
                   watch,
                   bool)
D_INTERNAL_TEST_RO(run_watch_paths,
                   DTestOption::watch_paths,
                   watch_paths,
                   std::string)
D_INTERNAL_TEST_RO(run_watch_run,
                   DTestOption::watch_run,
                   watch_run,
                   std::string)
D_INTERNAL_TEST_RO(run_watch_interval,
                   DTestOption::watch_interval,
                   watch_interval,
                   unsigned long)
D_INTERNAL_TEST_RO(run_shard,
                   DTestOption::shard,
                   shard,
                   std::string)
D_INTERNAL_TEST_RO(run_shard_by,
                   DTestOption::shard_by,
                   shard_by,
                   int)
D_INTERNAL_TEST_RO(run_shard_env,
                   DTestOption::shard_env,
                   shard_env,
                   bool)
D_INTERNAL_TEST_RO(run_list_format,
                   DTestOption::list_format,
                   list_format,
                   int)
D_INTERNAL_TEST_RO(run_type_names,
                   DTestOption::type_names,
                   type_names,
                   bool)
D_INTERNAL_TEST_RO(run_clock_step,
                   DTestOption::clock_step,
                   clock_step,
                   unsigned long)
D_INTERNAL_TEST_RO(run_clock_rate,
                   DTestOption::clock_rate,
                   clock_rate,
                   unsigned long)
D_INTERNAL_TEST_RO(run_clock_scope,
                   DTestOption::clock_scope,
                   clock_scope,
                   int)
D_INTERNAL_TEST_RO(run_child,
                   DTestOption::child,
                   child,
                   int)
D_INTERNAL_TEST_RO(run_mock_calls,
                   DTestOption::mock_calls,
                   mock_calls,
                   int)
D_INTERNAL_TEST_RO(run_transcript_shell,
                   DTestOption::transcript_shell,
                   transcript_shell,
                   std::string)
D_INTERNAL_TEST_RO(format_test,
                   DTestOption::format_test,
                   format_test,
                   std::string)
D_INTERNAL_TEST_RO(format_module,
                   DTestOption::format_module,
                   format_module,
                   std::string)
D_INTERNAL_TEST_RO(format_summary,
                   DTestOption::format_summary,
                   format_summary,
                   std::string)
D_INTERNAL_TEST_RO(pack,
                   DTestOption::pack,
                   pack,
                   DTestOutputPack)
D_INTERNAL_TEST_RO(compressor,
                   DTestOption::compressor,
                   compressor,
                   DTestCompressor)
D_INTERNAL_TEST_RO(archive_format,
                   DTestOption::archive_format,
                   archive_format,
                   DTestArchiveFormat)
D_INTERNAL_TEST_RO(compress_opts,
                   DTestOption::compress_opts,
                   compress_opts,
                   DCompressOptions)
D_INTERNAL_TEST_RO(archive_opts,
                   DTestOption::archive_opts,
                   archive_opts,
                   DArchiveOptions)
D_INTERNAL_TEST_RO(split,
                   DTestOption::split,
                   split,
                   DTestOutputSplit)
D_INTERNAL_TEST_RO(routes,
                   DTestOption::routes,
                   routes,
                   std::vector<DTestRoute>)

#undef D_INTERNAL_TEST_RO

// 2.5    Writing the console report
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Writes `_length` bytes of `_text` where a run's console report
     *        goes: the options' ostream when one is set, which wins, and
     *        otherwise `_file` (stdout, unless the caller chose another); with
     *        neither, nowhere.
     *
     * @param[in] _o       the options.
     * @param[in] _file    the C stream asked for; stdout gives way to the
     *                     options' console.
     * @param[in] _text    the bytes.
     * @param[in] _length  how many.
     *
     * It is the one seam every C++ console writer goes through, so an ostream
     * set on the options reaches them all (the owner's ruling of 2026-11-17).
     */
    inline
    void
    write_report(
        const DTestOptionSet& _o,
        std::FILE*            _file,
        const char*           _text,
        std::size_t           _length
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

        // the ostream, or the C stream
        if (_o.ostream != nullptr)
        {
            (void)d_ostream_write(_o.ostream,
                                  _text,
                                  _length);
        }
        else if (to != nullptr)
        {
            (void)std::fwrite(_text,
                              1,
                              _length,
                              to);
        }

        return;
    }

    /**
     * @brief write_report of text formatted as printf does, of any length: a
     *        line that outgrows the buffer on the stack is formatted again
     *        into one that fits.
     *
     * @warning Allocates for a long line.
     *
     * @param[in] _o       the options.
     * @param[in] _file    the C stream asked for.
     * @param[in] _format  the printf format.
     * @param[in] ...      its arguments.
     */
    inline
    void
    write_reportf(
        const DTestOptionSet& _o,
        std::FILE*            _file,
        const char*           _format,
        ...
    )
    {
        char    line[256] = {};
        va_list args;   // filled by va_start
        va_list again;  // filled by va_copy

        va_start(args,
                 _format);
        va_copy(again,
                args);

        const int n = std::vsnprintf(line,
                                     sizeof(line),
                                     _format,
                                     args);

        va_end(args);

        // a formatting error writes nothing
        if (n < 0)
        {
            va_end(again);

            return;
        }

        // a line that fit is written
        if (static_cast<std::size_t>(n) < sizeof(line))
        {
            va_end(again);
            write_report(_o,
                         _file,
                         line,
                         static_cast<std::size_t>(n));

            return;
        }

        std::string longer(static_cast<std::size_t>(n) + 1,
                           '\0');

        (void)std::vsnprintf(&longer[0],
                             longer.size(),
                             _format,
                             again);
        va_end(again);
        write_report(_o,
                     _file,
                     longer.data(),
                     static_cast<std::size_t>(n));

        return;
    }

    /**
     * @brief Flushes the options' ostream, when one is set, so a report
     *        written to it has reached its destination when a run returns.
     *
     * @param[in] _o  the options.
     */
    inline
    void
    flush_report(
        const DTestOptionSet& _o
    )
    {
        // an ostream to flush
        if (_o.ostream != nullptr)
        {
            (void)d_ostream_flush(_o.ostream);
        }

        return;
    }

NS_END  // internal

// 2.6    default_test_options
//------------------------------------------------------------------------------
/**
 * @brief Gives the framework's default configuration: numbered, ordinal,
 *        untimed, plain text wrapped by word at 80 columns, to the console,
 *        every result shown, no cap on failures, unpacked.
 *
 * @warning Allocates.
 *
 * @return the configuration, whole and ready to use.
 *
 * The struct's constructor carries the defaults; this is the spelling
 * runners use.
 */
D_NODISCARD D_INLINE
DTestOptionSet
default_test_options()
{
    return DTestOptionSet();
}

// 2.7    resolve
//------------------------------------------------------------------------------
/**
 * @brief Gives the flat configuration of the node `_ctx` describes.
 *
 * @warning Allocates.
 *
 * @param[in] _opts  the configuration.
 * @param[in] _ctx   the node's facts.
 * @return the node's configuration, decided.
 *
 * It starts from the base knobs, read through the accessors, then folds every
 * route whose predicate matches `_ctx`, in the order declared: toggles fold
 * through their three states; guarded values overwrite (the later wins);
 * sinks unite (add) or replace (replace) those inherited. It is free, not a
 * member, as it reads through the accessors, as every consumer of the set
 * does.
 */
D_NODISCARD D_INLINE
DTestResolved
resolve(
    const DTestOptionSet& _opts,
    const DMatchContext&  _ctx
)
{
    DTestResolved r{};

    // the base knobs, through the accessors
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

    // every route that matches, in the order declared
    for (std::size_t i = 0; i < rts.size(); ++i)
    {
        const DTestRoute& rt = rts[i];

        // a route adds nothing unless its predicate matches
        if (!rt.match.evaluate(_ctx))
        {
            continue;
        }

        r.number_tests = internal::apply_tribool_helper(r.number_tests,
                                                        rt.numbering);
        r.show_timing  = internal::apply_tribool_helper(r.show_timing,
                                                        rt.timing);
        r.color        = internal::apply_tribool_helper(r.color,
                                                        rt.color);

        // guarded values: the later route that matches wins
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

        // sinks: united or replaced, as the route's mode says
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


//==============================================================================
// 3.  WRITING ROUTES
//==============================================================================
//   from C++20: the type-level vocabulary for the list of conditional
// overrides, lowered to the std::vector<DTestRoute> the `routes` slot takes.
// Routes are structural (a predicate is a tree; the list is ordered), so they
// ride the explicit DOption<> spelling, not DOptionGenerator's flat stream. The
// scalar knobs are not written here: they are set on the set (section 2).

#if ( D_ENV_LANG_IS_CPP20_OR_HIGHER &&                                        \
      D_ENV_CPP_FEATURE_LANG_NONTYPE_TEMPLATE_ARGS )

// 3.1    The payloads
//------------------------------------------------------------------------------
//   each payload is a val_t<V> (meta/carrier.hpp), the framework's general
// carrier of one value. DText carries a fixed_string written at the literal;
// the lowering reads its view().

// DFlag
//   type: a boolean payload (a toggle's state).
template<bool B>
using DFlag = val_t<B>;

// DChoice
//   type: a payload of an enumerated value (a show mode, a sink, a document
// format).
template<auto Value>
using DChoice = val_t<Value>;

// DText
//   type: a string payload, carried as the fixed_string written.
template<DFixedString Str>
using DText = val_t<Str>;

// 3.2    The overrides
//------------------------------------------------------------------------------
//   the aliases a route honors as overrides: exactly what the route layer
// folds onto a DTestRoute (the scalar knobs are set on the set, so their
// aliases are retired). Toggles read here as having three states.

// DNumbering
//   type: numbering forced on or off for the tests that match.
template<bool On = true>
using DNumbering = DOption<DTestOption::numbering, DFlag<On>>;

// DTiming
//   type: timing forced on or off for the tests that match.
template<bool On = true>
using DTiming = DOption<DTestOption::timing, DFlag<On>>;

// DColor
//   type: colour forced on or off for the tests that match.
template<bool On = true>
using DColor = DOption<DTestOption::color, DFlag<On>>;

// DShow
//   type: which results reach the report for the tests that match.
template<DTestShow Show>
using DShow = DOption<DTestOption::show, DChoice<Show>>;

// DDocument
//   type: the document format for the tests that match.
template<test_doc_type Doc>
using DDocument = DOption<DTestOption::document, DChoice<Doc>>;

// DFormatTest
//   type: the line's format for the tests that match.
template<DFixedString Fmt>
using DFormatTest = DOption<DTestOption::format_test, DText<Fmt>>;

// DDestination
//   type: the destination that replaces the one inherited, for the tests that
// match: they go there alone.
template<DTestSink Sink>
using DDestination =
    DOption<DTestOption::destination,
            DChoice<Sink>,
            DChoice<DTestSinkMode::replace>>;

// DDestinationAdd
//   type: a destination added for the tests that match: they go there too,
// while everything else goes on to the sinks it inherits.
template<DTestSink Sink>
using DDestinationAdd =
    DOption<DTestOption::destination,
            DChoice<Sink>,
            DChoice<DTestSinkMode::add>>;

// 3.3    The predicates
//------------------------------------------------------------------------------
// DTestMatch
//   enum: the kind of a type-level predicate node, beside the run-time
// DTestMatchKind. A predicate is `DOption<DTestMatch::K, payload or child...>`.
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
//   type: the predicate that is always true.
using DAnyTest = DOption<DTestMatch::any>;

// DNoTest
//   type: the predicate that is always false.
using DNoTest = DOption<DTestMatch::none>;

// DNameIs
//   type: matches a node named Name.
template<DFixedString Name>
using DNameIs = DOption<DTestMatch::name_eq, DText<Name>>;

// DNameHas
//   type: matches a node whose name contains Needle.
template<DFixedString Needle>
using DNameHas = DOption<DTestMatch::name_has, DText<Needle>>;

// DNameRe
//   type: matches a node whose name the regex Pattern finds.
template<DFixedString Pattern>
using DNameRe = DOption<DTestMatch::name_re, DText<Pattern>>;

// DKindIs
//   type: matches a node whose DTestTypeId is Id.
template<DTestTypeId Id>
using DKindIs = DOption<DTestMatch::kind_is, DChoice<Id>>;

// DStatusIs
//   type: matches a node whose status is Status.
template<DTestStatus Status>
using DStatusIs = DOption<DTestMatch::status_is, DChoice<Status>>;

// DTagIs
//   type: matches a node with the tag Tag.
template<DFixedString Tag>
using DTagIs = DOption<DTestMatch::tag_has, DText<Tag>>;

// DAllOf
//   type: the and of the child predicates Predicates.
template<typename... Predicates>
using DAllOf = DOption<DTestMatch::all_of, Predicates...>;

// DAnyOf
//   type: the or of the child predicates Predicates.
template<typename... Predicates>
using DAnyOf = DOption<DTestMatch::any_of, Predicates...>;

// DNot
//   type: the negation of the child predicate Pred.
template<typename Pred>
using DNot = DOption<DTestMatch::negate, Pred>;

// 3.4    DRoute
//------------------------------------------------------------------------------
// DTestRouteTag
//   enum: the key of the type a route is written as. It is apart from
// DTestOption (a route is not a slot of an option_set: the `routes` slot holds
// the lowered std::vector<DTestRoute>), so DRoute never collides with a
// configuration key.
enum class DTestRouteTag
{
    route
};

// DRoute
//   type: one conditional override: a predicate, then the overrides.
// Predicate is a predicate of section 3.3, and each Override an alias of 3.2 (a
// toggle read as having three states, or a guarded value). The arguments are
// an opaque, ordered pack; make_routes lowers it to a DTestRoute.
//
//     DRoute<DNameHas<"perf">, DTiming<true>>
//     DRoute<DNameIs<"login">, DDestinationAdd<DTestSink::console>>
template<typename    Predicate,
         typename... Overrides>
using DRoute = DOption<DTestRouteTag::route, Predicate, Overrides...>;

// 3.5    Lowering
//------------------------------------------------------------------------------
NS_INTERNAL

    // DLowerPredicateHelper
    //   struct: lowers a type-level predicate (a DTestMatch tree) to a
    // DTestPredicate; it is specialized for each kind of node below.
    template<typename Pred>
    struct DLowerPredicateHelper;

    /**
     * @brief DLowerPredicateHelper<Pred>::go() as a function, so a child
     *        predicate lowers in line inside a combinator's braced list.
     *
     * @return the predicate.
     */
    template<typename Pred>
    D_NODISCARD
    DTestPredicate
    lower_predicate_value_helper()
    {
        return DLowerPredicateHelper<Pred>::go();
    }

    // DLowerPredicateHelper specialization (any)
    //   struct: the predicate that is always true.
    template<>
    struct DLowerPredicateHelper<DOption<DTestMatch::any>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_any().
         */
        static
        DTestPredicate go()
        {
            return match_any();
        }
    };

    // DLowerPredicateHelper specialization (none)
    //   struct: the predicate that is always false.
    template<>
    struct DLowerPredicateHelper<DOption<DTestMatch::none>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_none().
         */
        static
        DTestPredicate go()
        {
            return match_none();
        }
    };

    // DLowerPredicateHelper specialization (name_eq)
    //   struct: a node named Name.
    template<DFixedString Name>
    struct DLowerPredicateHelper<DOption<DTestMatch::name_eq, val_t<Name>>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_name(Name).
         */
        static
        DTestPredicate go()
        {
            return match_name(std::string(Name.view()));
        }
    };

    // DLowerPredicateHelper specialization (name_has)
    //   struct: a node whose name contains Needle.
    template<DFixedString Needle>
    struct DLowerPredicateHelper<DOption<DTestMatch::name_has, val_t<Needle>>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_name_contains(Needle).
         */
        static
        DTestPredicate go()
        {
            return match_name_contains(std::string(Needle.view()));
        }
    };

    // DLowerPredicateHelper specialization (name_re)
    //   struct: a node whose name the regex Pattern finds.
    template<DFixedString Pattern>
    struct DLowerPredicateHelper<DOption<DTestMatch::name_re, val_t<Pattern>>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_name_regex(Pattern).
         */
        static
        DTestPredicate go()
        {
            return match_name_regex(std::string(Pattern.view()));
        }
    };

    // DLowerPredicateHelper specialization (kind_is)
    //   struct: a node of kind Id.
    template<DTestTypeId Id>
    struct DLowerPredicateHelper<DOption<DTestMatch::kind_is, val_t<Id>>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_kind(Id).
         */
        static
        DTestPredicate go()
        {
            return match_kind(Id);
        }
    };

    // DLowerPredicateHelper specialization (status_is)
    //   struct: a node of status Status.
    template<DTestStatus Status>
    struct DLowerPredicateHelper<DOption<DTestMatch::status_is, val_t<Status>>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_status(Status).
         */
        static
        DTestPredicate go()
        {
            return match_status(Status);
        }
    };

    // DLowerPredicateHelper specialization (tag_has)
    //   struct: a node with the tag Tag.
    template<DFixedString Tag>
    struct DLowerPredicateHelper<DOption<DTestMatch::tag_has, val_t<Tag>>>
    {
        /**
         * @brief Lowers it.
         *
         * @return match_tag(Tag).
         */
        static
        DTestPredicate go()
        {
            return match_tag(std::string(Tag.view()));
        }
    };

    // DLowerPredicateHelper specialization (all_of)
    //   struct: the and of Predicates.
    template<typename... Predicates>
    struct DLowerPredicateHelper<DOption<DTestMatch::all_of, Predicates...>>
    {
        /**
         * @brief Lowers it, and each child.
         *
         * @return match_all() of the children.
         */
        static
        DTestPredicate go()
        {
            return match_all(
                std::vector<DTestPredicate>{
                    lower_predicate_value_helper<Predicates>()... });
        }
    };

    // DLowerPredicateHelper specialization (any_of)
    //   struct: the or of Predicates.
    template<typename... Predicates>
    struct DLowerPredicateHelper<DOption<DTestMatch::any_of, Predicates...>>
    {
        /**
         * @brief Lowers it, and each child.
         *
         * @return match_any_of() of the children.
         */
        static
        DTestPredicate go()
        {
            return match_any_of(
                std::vector<DTestPredicate>{
                    lower_predicate_value_helper<Predicates>()... });
        }
    };

    // DLowerPredicateHelper specialization (negate)
    //   struct: the negation of Pred.
    template<typename Pred>
    struct DLowerPredicateHelper<DOption<DTestMatch::negate, Pred>>
    {
        /**
         * @brief Lowers it, and its child.
         *
         * @return match_not() of the child.
         */
        static
        DTestPredicate go()
        {
            return match_not(lower_predicate_value_helper<Pred>());
        }
    };

    // DApplyRouteOverrideHelper
    //   struct: folds one override onto a DTestRoute. The primary takes a key
    // the route layer does not honor, and its static_assert catches it where
    // the route is written; the specializations below take the toggles and
    // values it does.
    template<typename Override>
    struct DApplyRouteOverrideHelper
    {
        /**
         * @brief Refuses the override, at compile time.
         */
        static
        void to(
            DTestRoute&
        )
        {
            D_STATIC_ASSERT(sizeof(Override) == 0,
                            "test route: this option is not supported as a "
                            "route override.  Routes honor DNumbering, DTiming "
                            "and DColor (as tristate toggles), DShow, "
                            "DDocument, DFormatTest, and DDestination and "
                            "DDestinationAdd.");

            return;
        }
    };

    // DApplyRouteOverrideHelper specialization (numbering)
    //   struct: numbering forced on or off.
    template<bool On>
    struct DApplyRouteOverrideHelper<DOption<DTestOption::numbering, val_t<On>>>
    {
        /**
         * @brief Sets the route's numbering toggle.
         *
         * @param[in,out] _r  the route.
         */
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.numbering = On ? DTestTribool::on : DTestTribool::off;

            return;
        }
    };

    // DApplyRouteOverrideHelper specialization (timing)
    //   struct: timing forced on or off.
    template<bool On>
    struct DApplyRouteOverrideHelper<DOption<DTestOption::timing, val_t<On>>>
    {
        /**
         * @brief Sets the route's timing toggle.
         *
         * @param[in,out] _r  the route.
         */
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.timing = On ? DTestTribool::on : DTestTribool::off;

            return;
        }
    };

    // DApplyRouteOverrideHelper specialization (color)
    //   struct: colour forced on or off.
    template<bool On>
    struct DApplyRouteOverrideHelper<DOption<DTestOption::color, val_t<On>>>
    {
        /**
         * @brief Sets the route's colour toggle.
         *
         * @param[in,out] _r  the route.
         */
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.color = On ? DTestTribool::on : DTestTribool::off;

            return;
        }
    };

    // DApplyRouteOverrideHelper specialization (show)
    //   struct: which results are shown.
    template<DTestShow Show>
    struct DApplyRouteOverrideHelper<DOption<DTestOption::show, val_t<Show>>>
    {
        /**
         * @brief Sets the route's show, guarded.
         *
         * @param[in,out] _r  the route.
         */
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_show = true;
            _r.show     = Show;

            return;
        }
    };

    // DApplyRouteOverrideHelper specialization (document)
    //   struct: the document format.
    template<test_doc_type Doc>
    struct DApplyRouteOverrideHelper<DOption<DTestOption::document, val_t<Doc>>>
    {
        /**
         * @brief Sets the route's document format, guarded.
         *
         * @param[in,out] _r  the route.
         */
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_document = true;
            _r.document     = Doc;

            return;
        }
    };

    // DApplyRouteOverrideHelper specialization (format_test)
    //   struct: the line's format.
    template<DFixedString Fmt>
    struct DApplyRouteOverrideHelper<DOption<DTestOption::format_test,
                                             val_t<Fmt>>>
    {
        /**
         * @brief Sets the route's format, guarded.
         *
         * @param[in,out] _r  the route.
         */
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_format = true;
            _r.format     = std::string(Fmt.view());

            return;
        }
    };

    // DApplyRouteOverrideHelper specialization (destination)
    //   struct: the sinks, added or replacing.
    template<DTestSink     Sink,
             DTestSinkMode Mode>
    struct DApplyRouteOverrideHelper<
        DOption<DTestOption::destination, val_t<Sink>, val_t<Mode>>>
    {
        /**
         * @brief Sets the route's sinks and their mode, guarded.
         *
         * @param[in,out] _r  the route.
         */
        static
        void to(
            DTestRoute& _r
        )
        {
            _r.has_sinks = true;
            _r.sinks     = Sink;
            _r.sink_mode = Mode;

            return;
        }
    };

    // DLowerRouteHelper
    //   struct: lowers one DRoute to a DTestRoute: its predicate first, then
    // each override folded onto the route in order.
    template<typename Route>
    struct DLowerRouteHelper;

    // DLowerRouteHelper specialization (a DRoute)
    //   struct: a predicate and its overrides.
    template<typename    Predicate,
             typename... Overrides>
    struct DLowerRouteHelper<
        DOption<DTestRouteTag::route, Predicate, Overrides...>>
    {
        /**
         * @brief Lowers the route.
         *
         * @warning Allocates.
         *
         * @return the route.
         */
        static
        DTestRoute go()
        {
            DTestRoute r =
                make_route(lower_predicate_value_helper<Predicate>());

            // the overrides, folded left to right (expanding the pack in a
            // braced list orders the side effects)
            int sink[] = { 0,
                ( DApplyRouteOverrideHelper<Overrides>::to(r), 0 )... };
            (void) sink;

            return r;
        }
    };

NS_END  // internal

// 3.6    make_routes
//------------------------------------------------------------------------------
/**
 * @brief Lowers a pack of DRoute types to a run-time std::vector<DTestRoute>,
 *        in the order declared, ready for the `routes` slot.
 *
 * @warning Allocates.
 *
 * @return the routes.
 *
 * It replaces the old routes_ wrapper, which was there only to pack several
 * routes under one option_set key.
 *
 *     opts.set<DTestOption::routes>(make_routes<
 *         DRoute<DNameHas<"perf">, DTiming<true>>,
 *         DRoute<DNameIs<"login">, DDestinationAdd<DTestSink::console>> >());
 */
template<typename... Routes>
D_NODISCARD
std::vector<DTestRoute>
make_routes()
{
    return std::vector<DTestRoute>{
        internal::DLowerRouteHelper<Routes>::go()... };
}

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && ... NONTYPE_TEMPLATE_ARGS

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_OPTIONS_HPP
