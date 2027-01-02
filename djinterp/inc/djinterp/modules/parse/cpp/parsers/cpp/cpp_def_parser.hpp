/*******************************************************************************
* djinterp [parse]                                            cpp_def_parser.hpp
*
* DCppDefParser: C++ read through libclang for the functions it defines, and
* what each one does.
*   Where DCppParser records what is declared, this records what is defined:
* under the translation unit, a symbol for each definition of a function, free
* or a member, or of a template of either, and under that its parameters and, in
* one list, in the order of the text and each thing before what it holds, what
* its body does: the functions it calls, the variables it declares, the
* variables, functions and members it names, and where it returns. A function
* that a body defines, as a local class's member, goes under the one whose body
* it is, with a list of its own; a lambda's body is part of the one around it.
*   The kinds are cpp.hpp's def_symbol_kind, but for a parameter's. A
* definition's identity is its declaration's, so a DCrossRef over this tree and
* a DCppParser's leads from the one to the other; and a call's or a reference's
* m_target is the identity of what it calls or names.
*   A call names its function too, so `f(x)` is three symbols: the call, and
* references to f and to x.
*
* HOW TO USE
* ----------
*   Make one over a parse context, and parse; the result is the translation
* unit's node, the root of the rest:
*     DParseContext<>             context;
*     DCppDefParser               parser(context);
*     DParseState<char>           state(text, length);
*     const DParseResult<DNodeId> root = parser.parse(state);
*   A parse that fails says why in its error, and what the compiler said of the
* buffer is in the context's diagnostics.
*
* OPTIONS
* -------
*   A DClangOptions (clang_options.hpp), given to the constructor: the buffer's
* name, the language's level, include paths and macros, files held in memory,
* which diagnostics refuse the parse, and what is recorded. Its m_macros and
* m_includes ask for nothing here, and m_skip_bodies is not taken.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_LIBCLANG, set in modules/parse/config/c/cfg_parse.h: at 0, the
* default, this file is empty. At 1, a program compiles its unit,
* src/djinterp/modules/parse/cpp/parsers/cpp/cpp_def_parser.cpp, with
* clang_util.cpp and clang_reader.cpp beside it, and links libclang, 14 or
* newer; where the compiler finds no <clang-c/Index.h>, every parse fails with
* clang_status::unavailable. Compiles from C++17; below it this file is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_def_parser.hpp
* link(s):   https://clang.llvm.org/docs/LibClang.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_CPP_DEF_PARSER_HPP
#define DJINTERP_PARSE_PARSERS_CPP_DEF_PARSER_HPP 1

// the floor symbol_sink.hpp has, and whether the front ends are asked for
#include "../../../../../env/env.h"       // D_ENV_LANG_*
#include "../../../config/c/cfg_parse.h"  // D_CFG_PARSE_LIBCLANG
#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// djinterp
#include "../../../../../cpp/djinterp.hpp"               // framework root
#include "../../../../../cpp/container/arena/arena.hpp"  // DNodeId
#include "../../parse.hpp"                               // DParseResult,
                                                         // DParseState
#include "../../parser/parser.hpp"                       // DParserExpr
#include "../../symbol_sink.hpp"                         // DSymbolSink
#include "./clang_options.hpp"                           // DClangOptions


NS_DJINTERP
NS_PARSE

// DCppDefParser
//   class: a parser of C++ functions' definitions, whose result is the node of
// the translation unit it recorded.
class DCppDefParser
    : public DParserExpr<DCppDefParser>
{
public:
    using input_type  = char;
    using result_type = DNodeId;

    /**
     * @brief Makes a parser that writes into a context.
     *
     * @param[in] _sink     the context, any DParseContext, which must outlive
     *                      the parser.
     * @param[in] _options  what is asked for, which the parser copies.
     */
    explicit DCppDefParser(
        const DSymbolSink&   _sink,
        const DClangOptions& _options = DClangOptions()
    )
        : m_sink(_sink),
          m_options(_options)
    {
    }

    /**
     * @brief What the parser was asked for.
     *
     * @return the options.
     */
    D_NODISCARD
    const DClangOptions& options() const D_NOEXCEPT
    {
        return m_options;
    }

    /**
     * @brief Reads the rest of a buffer as a translation unit: what parse()
     *        calls.
     *
     * @param[in,out] _state  the buffer; at its end after a parse that
     *                        succeeds, unmoved after one that fails.
     * @return the translation unit's node; or an error, of a status that
     *         clang_options.hpp describes.
     * @throws what the context's string table throws.
     */
    DParseResult<DNodeId> parse_impl(
        DParseState<char>& _state
    ) const;

private:
    DSymbolSink   m_sink;
    DClangOptions m_options;
};

NS_END  // parse
NS_END  // djinterp

#endif  // the floor, and D_CFG_PARSE_LIBCLANG


#endif  // DJINTERP_PARSE_PARSERS_CPP_DEF_PARSER_HPP
