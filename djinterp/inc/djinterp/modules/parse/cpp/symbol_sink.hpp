/*******************************************************************************
* djinterp [parse]                                               symbol_sink.hpp
*
* DSymbolSink: a parse context as a front end writes to it.
*   A parse context is a template on its string table, so whatever writes into
* one would have to be a template too, and compiled again for each table. A sink
* is a view of a context with that type left out: the symbol tree and the counts
* by address, and the string table and the diagnostics through two functions
* made where the context's type is known. A front end that takes a sink is
* compiled once, and serves every context.
*   A sink owns nothing and is copied freely, as a pointer is; the context must
* outlive every copy.
*
* HOW TO USE
* ----------
*   A front end takes a `const DSymbolSink&` and writes through it; its caller
* passes the context itself, which becomes a sink on the way:
*     DParseContext<> context;
*     DCppParser      parser(context);   // DCppParser takes a DSymbolSink
*   emit adds a symbol under a parent, intern gives a text's id, and
* record_error hands on a diagnostic.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Compiles from C++17; below it this file
* is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/symbol_sink.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_PARSE_SYMBOL_SINK_HPP
#define DJINTERP_PARSE_SYMBOL_SINK_HPP 1

// the floor parse_context.hpp has, whose arena needs C++17
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>       // std::string
#include <type_traits>  // std::enable_if, std::is_const, std::is_same
// djinterp
#include "../../../cpp/djinterp.hpp"               // framework root
#include "../../../cpp/container/arena/arena.hpp"  // DNodeId, null_node
#include "./parse.hpp"                             // DParseError
#include "./parse_context.hpp"                     // is_parse_context,
                                                   // DParseStats
#include "./symbol_model.hpp"                      // DSymbolData, DSymbolTree
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t,
                                                       // uint64_t


NS_DJINTERP
NS_PARSE

// DSymbolSink
//   class: a view of a parse context through which a front end writes symbols,
// strings and diagnostics, whatever the context's string table is.
class DSymbolSink
{
private:
    using intern_function = re_std::uint32_t (*)(void*, const std::string&);
    using error_function  = void (*)(void*, const DParseError&);

public:
    /**
     * @brief Views a parse context.
     *
     * @note Not explicit, so that a context may be passed wherever a sink is
     *       taken.
     *
     * @param[in] _context  the context, any type is_parse_context accepts whose
     *                      tree is a DSymbolTree; it must outlive the sink and
     *                      every copy of it.
     */
    template<typename Context,
             typename = typename std::enable_if<
                 ( is_parse_context<Context>::value &&
                   (!std::is_const<Context>::value) )>::type>
    DSymbolSink(
        Context& _context
    ) D_NOEXCEPT
        : m_context(&_context),
          m_symbols(&_context.symbols()),
          m_stats(&_context.stats()),
          m_intern(&DSymbolSink::m_intern_in<Context>),
          m_error(&DSymbolSink::m_record_in<Context>)
    {
        D_STATIC_ASSERT(
            (std::is_same<typename Context::symbol_tree_type,
                          DSymbolTree>::value),
            "DSymbolSink: the context's symbol tree must be a DSymbolTree");
    }

    /**
     * @brief The context's symbol tree.
     *
     * @return the tree; a front end may read and change it, though emit is how
     *         a symbol is added and counted.
     */
    D_NODISCARD
    DSymbolTree& symbols() const D_NOEXCEPT
    {
        return *m_symbols;
    }

    /**
     * @brief The context's running counts.
     *
     * @return the counts.
     */
    D_NODISCARD
    DParseStats& stats() const D_NOEXCEPT
    {
        return *m_stats;
    }

    /**
     * @brief The id of a text in the context's string table.
     *
     * @param[in] _text  the text.
     * @return its id; 0 for an empty text, which is what a symbol's field that
     *         holds none reads as, and is not put to the table.
     */
    D_NODISCARD
    re_std::uint32_t intern(
        const std::string& _text
    ) const
    {
        return (_text.empty()) ? 0u
                               : m_intern(m_context,
                                          _text);
    }

    /**
     * @brief Hands a diagnostic to the context, which keeps and counts it.
     *
     * @param[in] _error  the diagnostic.
     */
    void record_error(
        const DParseError& _error
    ) const
    {
        m_error(m_context,
                _error);

        return;
    }

    /**
     * @brief Adds a symbol to the tree, and counts it.
     *
     * @param[in] _stable_id  the symbol's identity across trees.
     * @param[in] _data       the symbol.
     * @param[in] _parent     the node it goes under, as its last child; or
     *                        null_node, for a root.
     * @post references to the tree's nodes may be invalid, as after any
     *       allocation of its arena; ids are not.
     * @return the new node's id.
     */
    DNodeId emit(
        re_std::uint64_t   _stable_id,
        const DSymbolData& _data,
        DNodeId            _parent
    ) const
    {
        const DNodeId id = m_symbols->allocate(_stable_id,
                                               _data);

        // a symbol inside another
        if (_parent != null_node)
        {
            m_symbols->append_child(_parent,
                                    id);
        }

        m_stats->m_symbols_emitted += 1;

        return id;
    }

private:
    /**
     * @brief Interns a text in a context of a known type.
     *
     * @param[in] _context  the context.
     * @param[in] _text     the text.
     * @return its id.
     */
    template<typename Context>
    static
    re_std::uint32_t m_intern_in(
        void*              _context,
        const std::string& _text
    )
    {
        return static_cast<Context*>(_context)->strings().intern(_text);
    }

    /**
     * @brief Records a diagnostic in a context of a known type.
     *
     * @param[in] _context  the context.
     * @param[in] _error    the diagnostic.
     */
    template<typename Context>
    static
    void m_record_in(
        void*              _context,
        const DParseError& _error
    )
    {
        static_cast<Context*>(_context)->record_error(_error);

        return;
    }

    void*           m_context;
    DSymbolTree*    m_symbols;
    DParseStats*    m_stats;
    intern_function m_intern;
    error_function  m_error;
};

NS_END  // parse
NS_END  // djinterp

#endif  // the floor


#endif  // DJINTERP_PARSE_SYMBOL_SINK_HPP
