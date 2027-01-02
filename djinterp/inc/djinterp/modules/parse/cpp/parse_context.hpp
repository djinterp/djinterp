/*******************************************************************************
* djinterp [parse]                                             parse_context.hpp
*
* Parse session bundle.
*   `DParseContext` is the per-session bundle threaded through a
* parser invocation.  It owns the output (a `DSymbolTree`), the
* string table the symbol payload's *_id fields index into, the
* diagnostics accumulated during the parse, and the running parse
* statistics.  Multiple parsers — libclang frontends, cpp_scanner,
* and any future parser writing into the symbol model — share one
* context for a session so the symbol tree and string table stay
* coherent and diagnostics aggregate in one place.
*
*   The context is *not* a DParserExpr.  It does not appear in the
* parse function `P A = Σ* → maybe⟨A × Σ*⟩` — the formal carrier is
* unchanged.  The context is the *side-effecting* face of a parse:
* writes to the symbol_tree, reads/writes to the string_table, and
* diagnostics are the I/O surface that lives outside the pure
* DParserExpr CRTP composition.  Pure parsing (parser combinators
* over parse_state<E>) does not touch parse_context; the boundary
* is the frontend / scanner that knows which symbol_data to emit
* on a successful parse.
*
*   STRING TABLE.  The `DSymbolData` payload (symbol_model.hpp)
* carries uint32_t `*_id` fields — `name_id`, `type_id`,
* `signature_id`, `comment_id` — that index into a string table.
* The exact string_table type is project-specific and not visible
* from here, so parse_context is templated on the string-table
* type with the convention that the table exposes
*
*       re_std::uint32_t intern(const std::string& s);
*       const std::string& lookup(re_std::uint32_t id) const;
*
* — anything providing those two members works.  Id 0 is the empty
* text's: it is what a field holding no text reads as.  Callers
* supplying a project string_table get a strongly-typed context;
* callers who don't can default to the supplied identity stub.
*
*   FRONT ENDS.  A front end that is compiled once for every string
* table takes a DSymbolSink (symbol_sink.hpp), which a context
* becomes on the way, in place of the context.
*
*   DIAGNOSTICS.  `DParseError` from parse.hpp is the diagnostic
* type.  The context owns a vector of them; record_error appends
* and clear_errors resets.  When a scanner-side wrapper translates
* a scan failure into a context diagnostic, it carries the
* parse_error directly — same type, no conversion.
*
* CONTENTS
*   I.    parse_stats                       per-session counters
*   II.   identity_string_table             default string-table stub
*   III.  parse_context<StringTable>        the session bundle
*   IV.   accessors / mutators              symbol_tree, string_table,
*                                           diagnostics, stats
*   V.    is_parse_context + concept
*
* HOW TO USE
* ----------
*   Make one DParseContext for a session and hand it to each parser that writes
* into the symbol model; read the tree, the strings and the diagnostics from it
* afterwards.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parse_context.hpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DParseStats
    -----------
2.  DIdentityStringTable
    ---------------------
3.  DParseContext
    -------------
4.  identity traits + concept
    -------------------------
*/

#ifndef DJINTERP_PARSE_CONTEXT_HPP
#define DJINTERP_PARSE_CONTEXT_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but core/container/arena/arena.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>        // std::size_t
#include <string>         // std::string
#include <unordered_map>  // std::unordered_map
#include <vector>         // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"           // framework root
#include "../../../cpp/meta/type_utility.hpp"  // void_t, clean_t
#include "./parse.hpp"                         // DParseStatus, DParseError
#include "./symbol_model.hpp"                  // DSymbolTree
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  parse_stats
//==============================================================================

// DParseStats
//   struct: running counters maintained by a parser writing into
// a parse_context.  Symbols emitted, diagnostics raised, files
// fully consumed, bytes consumed across all files in this session.
struct DParseStats
{
    std::size_t m_symbols_emitted;
    std::size_t m_diagnostics_raised;
    std::size_t m_files_consumed;
    std::size_t m_bytes_consumed;

    DParseStats()
        : m_symbols_emitted   (0),
          m_diagnostics_raised(0),
          m_files_consumed    (0),
          m_bytes_consumed    (0)
    {
    }
};


//==============================================================================
// 2.  identity_string_table
//==============================================================================

// DIdentityStringTable
//   class: the default string-table stub.  Interns strings into a
// growing vector and returns their index.  Has the two-method
// surface (`intern`, `lookup`) parse_context expects; callers
// supplying their own string_table type may use any conforming
// implementation in its place.
//
//   This is a no-frills default — adequate for tests and small
// frontends, replaced by a project string_table for the real
// libclang / cpp_scanner pipeline.
class DIdentityStringTable
{
public:
    DIdentityStringTable()
        : m_strings(),
          m_index  ()
    {
        // Reserve slot 0 for the empty string so a zero id is a
        // valid "no payload" marker.
        m_strings.push_back(std::string());
        m_index[std::string()] = 0;
    }

    // intern
    //   method: interns _s, returning its uint32_t id.  Repeat
    // calls with the same string return the same id.
    D_NODISCARD
    re_std::uint32_t intern(
        const std::string& _s
    )
    {
        std::unordered_map<std::string, re_std::uint32_t>::const_iterator it =
            m_index.find(_s);

        if (it != m_index.end())
        {
            return (it->second);
        }

        re_std::uint32_t id =
            static_cast<re_std::uint32_t>(m_strings.size());

        m_strings.push_back(_s);
        m_index[_s] = id;

        return id;
    }

    // lookup
    //   method: returns the string at _id.  Precondition: _id is a
    // value previously returned by intern (or zero for empty).
    D_NODISCARD
    const std::string& lookup(
        re_std::uint32_t _id
    ) const
    {
        return m_strings[_id];
    }

    // size
    //   method: number of interned strings (including the empty
    // sentinel at id 0).
    D_NODISCARD
    std::size_t size() const D_NOEXCEPT
    {
        return m_strings.size();
    }

    // clear
    //   method: resets to the post-construction state — empty
    // sentinel at id 0, nothing else.
    void clear()
    {
        m_strings.clear();
        m_index  .clear();

        m_strings.push_back(std::string());
        m_index[std::string()] = 0;

        return;
    }

private:
    std::vector<std::string>                          m_strings;
    std::unordered_map<std::string, re_std::uint32_t> m_index;
};


//==============================================================================
// 3.  parse_context
//==============================================================================

// DParseContext
//   class: the per-session bundle.  Owns the symbol_tree, the
// string_table, the diagnostics, and the parse_stats; threaded
// through frontends / scanners by reference so a single session
// accumulates one coherent set of outputs.
//
//   Templated on StringTable so projects with their own
// string_table type bind directly; the default
// `DIdentityStringTable` provides a working stub for tests and
// simple frontends.
//
//   No copy: a parse_context owns mutable state, including the
// symbol_tree arena, and copying it would silently fork the
// session.  Move is left implicit on the underlying members.
template<typename StringTable = DIdentityStringTable>
class DParseContext
{
public:
    using string_table_type = StringTable;
    using symbol_tree_type  = DSymbolTree;
    using diagnostic_type   = DParseError;
    using diagnostics_type  = std::vector<DParseError>;
    using stats_type        = DParseStats;

    DParseContext()
        : m_symbols    (),
          m_strings    (),
          m_diagnostics(),
          m_stats      ()
    {
    }

    // ----------------------------------------------------------
    //  symbol_tree access
    // ----------------------------------------------------------

    // symbols
    //   accessor: the output symbol tree.  Mutable so frontends
    // can allocate into it.
    D_NODISCARD
    symbol_tree_type&
    symbols() D_NOEXCEPT
    {
        return m_symbols;
    }

    D_NODISCARD
    const symbol_tree_type&
    symbols() const D_NOEXCEPT
    {
        return m_symbols;
    }

    // ----------------------------------------------------------
    //  string_table access
    // ----------------------------------------------------------

    // strings
    //   accessor: the string table for symbol_data's *_id fields.
    D_NODISCARD
    string_table_type&
    strings() D_NOEXCEPT
    {
        return m_strings;
    }

    D_NODISCARD
    const string_table_type&
    strings() const D_NOEXCEPT
    {
        return m_strings;
    }

    // intern
    //   convenience: forwards to m_strings.intern.  The vast
    // majority of frontend code interns strings directly through
    // the context, so this saves the verbose `ctx.strings().
    // intern(s)` at every call site.
    D_NODISCARD
    re_std::uint32_t
    intern(
        const std::string& _s
    )
    {
        return m_strings.intern(_s);
    }

    // ----------------------------------------------------------
    //  DDiagnostics
    // ----------------------------------------------------------

    // diagnostics
    //   accessor: the accumulated diagnostics for this session.
    D_NODISCARD
    const diagnostics_type&
    diagnostics() const D_NOEXCEPT
    {
        return m_diagnostics;
    }

    // record_error
    //   method: appends a parse_error to the diagnostics and bumps
    // diagnostics_raised.
    void
    record_error(
        const DParseError& _error
    )
    {
        m_diagnostics.push_back(_error);
        m_stats.m_diagnostics_raised += 1;

        return;
    }

    // record_error  (status + offset + message)
    //   method: convenience for the common case where the caller
    // has the parts but not a constructed parse_error.
    void
    record_error(
        DParseStatus       _status,
        std::size_t        _offset,
        const std::string& _message
    )
    {
        record_error(DParseError(_status, _offset, _message));

        return;
    }

    // clear_diagnostics
    //   method: drops accumulated diagnostics.  Does not reset the
    // diagnostics_raised counter on m_stats — stats track the
    // session history, diagnostics track the current snapshot.
    void
    clear_diagnostics()
    {
        m_diagnostics.clear();

        return;
    }

    // has_errors
    //   method: true iff at least one diagnostic has been recorded
    // since the last clear_diagnostics.
    D_NODISCARD
    bool
    has_errors() const D_NOEXCEPT
    {
        return (!m_diagnostics.empty());
    }

    // ----------------------------------------------------------
    //  stats
    // ----------------------------------------------------------

    // stats
    //   accessor: the running stats.  Mutable so frontends bump
    // counters directly.
    D_NODISCARD
    stats_type&
    stats() D_NOEXCEPT
    {
        return m_stats;
    }

    D_NODISCARD
    const stats_type&
    stats() const D_NOEXCEPT
    {
        return m_stats;
    }

    // ----------------------------------------------------------
    //  reset
    // ----------------------------------------------------------

    // reset
    //   method: returns the context to post-construction state —
    // empties the symbol tree, clears the string table back to
    // its empty sentinel, drops diagnostics, zeros stats.
    void
    reset()
    {
        m_symbols    .clear();
        m_strings    .clear();
        m_diagnostics.clear();
        m_stats      = stats_type();

        return;
    }

private:
    // No copy — a parse_context owns mutable state.
    DParseContext(
        const DParseContext& _other
    );
    DParseContext& operator=(
        const DParseContext& _other
    );

    symbol_tree_type  m_symbols;
    string_table_type m_strings;
    diagnostics_type  m_diagnostics;
    stats_type        m_stats;
};


//==============================================================================
// 4.  identity traits + concept
//==============================================================================

NS_INTERNAL

    // is_parse_context_helper
    template<typename T,
             typename = void>
    struct is_parse_context_helper : std::false_type
    {};

    template<typename T>
    struct is_parse_context_helper<
        T,
        void_t<typename clean_t<T>::string_table_type,
               typename clean_t<T>::symbol_tree_type,
               typename clean_t<T>::diagnostics_type,
               typename clean_t<T>::stats_type>
    > : std::true_type
    {};

NS_END  // internal

// is_parse_context
//   trait: structural check for parse_context conformance.  A
// project may roll its own parse_context-like type; what matters
// downstream is the four nested typedefs above plus the standard
// accessors symbols / strings / diagnostics / stats.
template<typename T>
struct is_parse_context : internal::is_parse_context_helper<T>
{
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    static constexpr bool is_parse_context_v =
        is_parse_context<T>::value;
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // parse_context_concept
    //   concept: a parse session bundle — has the four nested
    // typedefs and corresponding accessors.
    template<typename T>
    concept parse_context_concept = is_parse_context<T>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_CONTEXT_HPP
