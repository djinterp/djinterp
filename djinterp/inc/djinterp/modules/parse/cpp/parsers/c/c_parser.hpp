/*******************************************************************************
* djinterp [parse]                                                  c_parser.hpp
*
* C source parser (libclang-backed):
*   This header defines a concrete parser that processes C source code
* through libclang and populates a symbol_tree arena.  It derives from
* parser_base via CRTP and conforms to the standard parser structural
* contract.
*
* Interface:
*   - input_type   = char      (source text)
*   - result_type  = node_id   (root of the parsed symbol subtree)
*   - do_parse(parse_state<char>&) -> parse_result<node_id>
*
* HOW TO USE
* ----------
*   With libclang configured, make a DCParser over a DParseContext and parse C
* source; the symbols land in the context's tree.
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
* path:      /inc/djinterp/modules/parse/cpp/parsers/c/c_parser.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_C_PARSER_HPP
#define DJINTERP_PARSE_PARSERS_C_PARSER_HPP 1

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
#include "../../parse.hpp"                               // DParseResult,
                                                         // DParseState
#include "../../parser/parser.hpp"  // the parser kit the port will derive from
#include "../../parse_context.hpp"                       // DParseContext
#include "../cpp/clang_util.hpp"  // cx_to_string and the libclang helpers
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // fixed-width integers


NS_DJINTERP
NS_PARSE

// ================================================================
//  c_parser
// ================================================================

// c_parser
//   class: parses C source code via libclang and populates a
// symbol_tree arena.  Conforms to the parser_base structural
// contract.
class DCParser
    : public parser_base<DCParser>
{
public:
    using input_type  = char;
    using result_type = arena::node_id;

    explicit DCParser
    (
        DParseContext&                  _ctx,
        const char*                     _filename   = "input.c",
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


#endif  // DJINTERP_PARSE_PARSERS_C_PARSER_HPP
