/*******************************************************************************
* djinterp [functional]                              interpolate_tests_piece.cpp
*
* Section 1 - scan-event vocabulary: DPieceKind and the `DPiece` token every
* scanner emits (its default state, the literal vs key faces, is_key(), and the
* framework typedefs a piece exposes).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/interpolate_tests_piece.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "interpolate_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
test_piece_defaults
  A default-constructed piece is an empty literal.
*/
bool
test_piece_defaults()
{
    ::djinterp::DPiece<char> _p;

    D_INTERP_CHECK(!_p.is_key());
    D_INTERP_CHECK(_p.m_kind == ::djinterp::DPieceKind::literal);
    D_INTERP_CHECK(_p.m_span.empty());
    D_INTERP_CHECK(_p.m_key.empty());
    D_INTERP_CHECK(_p.m_raw.empty());

    return true;
}

/*
test_piece_literal
  A literal piece reports not-a-key and carries its span.
*/
bool
test_piece_literal()
{
    ::djinterp::DPiece<char> _p;
    _p.m_kind = ::djinterp::DPieceKind::literal;
    _p.m_span = sv("hello");

    D_INTERP_CHECK(!_p.is_key());
    D_INTERP_CHECK(_p.m_span == "hello");

    return true;
}

/*
test_piece_key
  A key piece reports is_key and carries both the trimmed name and the raw
slice.
*/
bool
test_piece_key()
{
    ::djinterp::DPiece<char> _p;
    _p.m_kind = ::djinterp::DPieceKind::key;
    _p.m_key  = sv("name");
    _p.m_raw  = sv("{name}");

    D_INTERP_CHECK(_p.is_key());
    D_INTERP_CHECK(_p.m_key == "name");
    D_INTERP_CHECK(_p.m_raw == "{name}");

    return true;
}

/*
test_piece_typedefs
  The piece exposes the framework token typedefs.
*/
bool
test_piece_typedefs()
{
    using piece_t = ::djinterp::DPiece<char>;

    D_STATIC_ASSERT((std::is_same<piece_t::char_type, char>::value),
                    "piece char_type is the element type");
    D_STATIC_ASSERT((std::is_same<piece_t::value_type, sv>::value),
                    "piece value_type is the view");
    D_STATIC_ASSERT((std::is_same<piece_t::kind_type,
                                  ::djinterp::DPieceKind>::value),
                    "piece kind_type is piece_kind");
    D_STATIC_ASSERT((std::is_same<piece_t::view_type, sv>::value),
                    "piece view_type is the view");

    // the two kinds are distinct
    D_INTERP_CHECK(::djinterp::DPieceKind::literal !=
                   ::djinterp::DPieceKind::key);

    return true;
}

/*
test_piece_constexpr
  is_key() is a constant expression (the token is usable at compile time).
*/
bool
test_piece_constexpr()
{
    constexpr ::djinterp::DPiece<char> _lit {};
    D_STATIC_ASSERT(!_lit.is_key(),
                    "a default piece is a literal at compile time");

    return true;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
piece_block
  This file's block of the suite: its name, what it covers and its tests.
*/
dt::DBlockSpec
piece_block()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    return dt::DBlockSpec{
        "piece",
        "the piece scan-event token and piece_kind",
        {
            { "defaults",  "a default piece is an empty literal",                 &test_piece_defaults },
            { "literal",   "a literal piece reports not-a-key and carries a span", &test_piece_literal },
            { "key",       "a key piece reports is_key and carries name + raw",    &test_piece_key },
            { "typedefs",  "value_type is the view and kind_type is piece_kind",   &test_piece_typedefs },
            { "constexpr", "is_key() is usable in a constant expression",          &test_piece_constexpr }
        }
    };
#else
    return dt::DBlockSpec{ "piece",
                           "scan-event vocabulary (requires C++17)",
                           {} };
#endif
}

NS_END  // testing
NS_END  // djinterp
