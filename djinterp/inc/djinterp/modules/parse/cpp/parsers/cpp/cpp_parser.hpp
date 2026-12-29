/*******************************************************************************
* djinterp [parse]                                                cpp_parser.hpp
*
* DCppParser: C++ read through libclang, its declarations recorded as symbols.
*   The compiler reads the buffer as a translation unit, headers and all, and
* each declaration, macro definition and #include becomes a symbol of the parse
* context (symbol_model.hpp), under the one it stands in: a namespace's under
* the namespace, a class's bases and members under the class, a function's
* parameters, template parameters and local variables under the function. A
* symbol has its name, its type, its place, its text, its comment, its access,
* its qualifiers and an identity that is the same wherever the entity is read,
* by which a DCrossRef finds a function's definition from its declaration.
*   Its kinds are cpp.hpp's symbol_kind; a template has the kind of what it
* makes, with the template qualifier, and a union a struct's. What the compiler
* makes unasked, an implicit member or a template's instance, is not recorded.
*
* HOW TO USE
* ----------
*   Make one over a parse context, and parse; the result is the translation
* unit's node, the root of the rest:
*     DParseContext<>             context;
*     DCppParser                  parser(context);
*     DParseState<char>           state(text, length);
*     const DParseResult<DNodeId> root = parser.parse(state);
*   A parse that fails says why in its error, and what the compiler said of the
* buffer is in the context's diagnostics.
*
* OPTIONS
* -------
*   A DClangOptions (clang_options.hpp), given to the constructor: the buffer's
* name, the language's level, include paths and macros, files held in memory,
* which diagnostics refuse the parse, and what is recorded.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_LIBCLANG, set in modules/parse/config/c/cfg_parse.h: at 0, the
* default, this file is empty. At 1, a program compiles its unit,
* src/djinterp/modules/parse/cpp/parsers/cpp/cpp_parser.cpp, with clang_util.cpp
* and clang_reader.cpp beside it, and links libclang, 14 or newer; where the
* compiler finds no <clang-c/Index.h>, every parse fails with
* clang_status::unavailable. Compiles from C++17; below it this file is empty.
*   What is recorded does not depend on the LLVM, but for two things: the
* spelling of a type and of a declaration's text, which are the compiler's, and
* a concept's template parameters, which LLVM 14 does not give.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_parser.hpp
* link(s):   https://clang.llvm.org/docs/LibClang.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_CPP_PARSER_HPP
#define DJINTERP_PARSE_PARSERS_CPP_PARSER_HPP 1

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

// DCppParser
//   class: a parser of C++ declarations, whose result is the node of the
// translation unit it recorded.
class DCppParser
    : public DParserExpr<DCppParser>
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
    explicit DCppParser(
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


#endif  // DJINTERP_PARSE_PARSERS_CPP_PARSER_HPP
