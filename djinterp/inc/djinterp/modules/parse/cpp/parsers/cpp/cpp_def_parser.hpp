/*******************************************************************************
* djinterp [parse]                                            cpp_def_parser.hpp
*
* C++ definition parser (libclang-backed):
*   This header defines a parser specialized for extracting function and
* method definitions from .cpp implementation files. It captures
* everything a documentation/change-tracking tool needs about a
* definition: the body range, local variables, call expressions, and
* the relationship back to the declaration.
*
* Interface:
*   - input_type   = char      (source text)
*   - result_type  = node_id   (root of the parsed definition subtree)
*   - do_parse(parse_state<char>&) -> parse_result<node_id>
*
* Arena structure produced:
*   The root node represents the translation unit.  Each definition is
* a child of the root, carrying a definition_data payload.  Children
* of a definition node represent local declarations (variables,
* parameters) and call expressions found in the body.
*
* HOW TO USE
* ----------
*   With libclang configured, make a DCppDefParser over a DParseContext and
* parse an implementation file; each definition lands in the context's tree with
* its locals and calls.
*
* OPTIONS
* -------
*   The file name and the compiler's extra arguments are chosen at run time by
* the constructor.
*
* CONFIGURATION
* -------------
*   The D_CFG_ knobs it reads, each described where it is set:
* D_CFG_PARSE_LIBCLANG, set in modules/parse/config/c/cfg_parse.h.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_def_parser.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_CPP_DEF_PARSER_HPP
#define DJINTERP_PARSE_PARSERS_CPP_DEF_PARSER_HPP 1

// D_INTERNAL_PARSE_LIBCLANG (cfg_parse.h)
//   switch: 1 when D_CFG_PARSE_LIBCLANG is on and libclang's C API,
// <clang-c/Index.h>, is found. Off by default, so this header compiles to
// nothing until the LLVM adapter ports the parser to today's arena.
#include "../../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_LIBCLANG

#if (D_INTERNAL_PARSE_LIBCLANG == 1)

// std
#include <vector>  // std::vector
// clang
#include <clang-c/Index.h>  // libclang's C interface
// djinterp
#include "../../../../../cpp/djinterp.hpp"               // framework root
#include "../../../../../cpp/container/arena/arena.hpp"  // node_id
#include "cross_ref.hpp"  // DCrossRef, what the visitors record
#include "../../parse.hpp"                               // DParseResult,
                                                         // DParseState
#include "../../parser/parser.hpp"  // the parser kit the port will derive from
#include "../../parse_context.hpp"                       // DParseContext
#include "./clang_util.hpp"  // cx_to_string and the libclang helpers
#include "./cpp_parser.hpp"  // the C++ parser it extends
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t


NS_DJINTERP
NS_PARSE

// ================================================================
//  definition-specific symbol kinds
// ================================================================

// def_symbol_kind
//   constants: extend arena::symbol_kind for definition-internal
// nodes that only appear in the def_parser output.
namespace def_symbol_kind
{
    constexpr re_std::uint16_t function_def    = 0x0100;
    constexpr re_std::uint16_t call_expr       = 0x0101;
    constexpr re_std::uint16_t local_var       = 0x0102;
    constexpr re_std::uint16_t return_stmt     = 0x0103;
    constexpr re_std::uint16_t member_ref      = 0x0104;
    constexpr re_std::uint16_t decl_ref        = 0x0105;
};

// ================================================================
//  cpp_def_parser
// ================================================================

// cpp_def_parser
//   class: parses C++ implementation files and extracts all
// function/method definitions with their internal structure
// (parameters, local variables, call expressions, member
// references, return statements).
class DCppDefParser
    : public parser_base<DCppDefParser>
{
public:
    using input_type  = char;
    using result_type = arena::node_id;

    explicit DCppDefParser
    (
        DParseContext&                  _ctx,
        const char*                     _filename   = "input.cpp",
        const char*                     _standard   = "-std=c++17",
        const std::vector<const char*>& _extra_args = {}
    );

    DParseResult<result_type> do_parse(
        DParseState<input_type>& _state
    );

private:
    DParseContext&              m_ctx;
    const char*                 m_filename;
    std::vector<const char*>    m_args;
};

NS_END  // parse
NS_END  // djinterp

#endif  // D_INTERNAL_PARSE_LIBCLANG


#endif  // DJINTERP_PARSE_PARSERS_CPP_DEF_PARSER_HPP
