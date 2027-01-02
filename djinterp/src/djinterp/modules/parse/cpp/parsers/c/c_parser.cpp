/*******************************************************************************
* djinterp [parse]                                                  c_parser.cpp
*
*   DCParser's parse, declared in c_parser.hpp: clang_read over C's kinds.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/modules/parse/cpp/parsers/c/c_parser.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/c/c_parser.hpp"  // corresponding header

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// djinterp
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/clang_util.hpp"  // clang_read, cx_symbol_kind_c


NS_DJINTERP
NS_PARSE

#if (D_INTERNAL_PARSE_LIBCLANG == 1)

/*
DCParser::parse_impl
  C17 where the options name no level.
*/
DParseResult<DNodeId> DCParser::parse_impl(
    DParseState<char>& _state
) const
{
    const DClangFrontEnd front_end = { "c",
                                       "c17",
                                       "input.c",
                                       &cx_symbol_kind_c,
                                       nullptr,
                                       nullptr,
                                       false };

    return clang_read(_state,
                      m_sink,
                      m_options,
                      front_end);
}

#else

/*
DCParser::parse_impl
  The build found no libclang.
*/
DParseResult<DNodeId> DCParser::parse_impl(
    DParseState<char>& _state
) const
{
    return DParseResult<DNodeId>(clang_unavailable(_state.m_offset));
}

#endif  // D_INTERNAL_PARSE_LIBCLANG

NS_END  // parse
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
