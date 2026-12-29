/*******************************************************************************
* djinterp [parse]                                            cpp_def_parser.cpp
*
*   DCppDefParser's parse, declared in cpp_def_parser.hpp: clang_read's
* definitions, over the kinds of what a body does.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/modules/parse/cpp/parsers/cpp/cpp_def_parser.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_def_parser.hpp"  // corresponding header

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// djinterp
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/clang_util.hpp"  // clang_read, cx_symbol_kind_body


NS_DJINTERP
NS_PARSE

#if (D_INTERNAL_PARSE_LIBCLANG == 1)

/**
 * @brief Gives a call and a reference what is known of what they name.
 *
 * @param[in]     _cursor  the cursor.
 * @param[in,out] _data    the symbol: a call's signature becomes its
 *                         function's, and a reference's type the one its
 *                         declaration has.
 * @param[in]     _sink    where the text is interned.
 * @param[in]     _user    a bool: whether signatures are asked for.
 *
 * An expression's own type is less than its declaration's: it has no reference,
 * so that `int& x` would be named as an int, and a member function's is none.
 */
static
void
clang_enrich_body(
    CXCursor           _cursor,
    DSymbolData&       _data,
    const DSymbolSink& _sink,
    void*              _user
)
{
    const CXCursor named      = clang_getCursorReferenced(_cursor);
    const bool     signatures = *static_cast<const bool*>(_user);

    // a call of a pointer names no function, and a dependent name nothing yet
    if ( (clang_Cursor_isNull(named)) ||
         (!clang_isDeclaration(clang_getCursorKind(named))) )
    {
        return;
    }

    // a call, whose type is what it comes to, and which may go through a
    // pointer; or a name
    if ( (_data.m_kind == def_symbol_kind::call_expr) &&
         (signatures) )
    {
        const re_std::uint16_t callee = cx_symbol_kind_cpp(named);

        _data.m_signature_id = (is_callable_kind(callee))
            ? _sink.intern(cx_signature(named,
                                        false))
            : 0u;
    }
    else if ( (_data.m_kind == def_symbol_kind::decl_ref) ||
              (_data.m_kind == def_symbol_kind::member_ref) )
    {
        _data.m_type_id = _sink.intern(cx_type_spelling(named));
    }

    return;
}

/*
DCppDefParser::parse_impl
  C++17 where the options name no level.
*/
DParseResult<DNodeId> DCppDefParser::parse_impl(
    DParseState<char>& _state
) const
{
    bool                 signatures = m_options.m_signatures;
    const DClangFrontEnd front_end  = { "c++",
                                        "c++17",
                                        "input.cpp",
                                        &cx_symbol_kind_body,
                                        &clang_enrich_body,
                                        &signatures,
                                        true };

    return clang_read(_state,
                      m_sink,
                      m_options,
                      front_end);
}

#else

/*
DCppDefParser::parse_impl
  The build found no libclang.
*/
DParseResult<DNodeId> DCppDefParser::parse_impl(
    DParseState<char>& _state
) const
{
    return DParseResult<DNodeId>(clang_unavailable(_state.m_offset));
}

#endif  // D_INTERNAL_PARSE_LIBCLANG

NS_END  // parse
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
