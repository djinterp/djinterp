/*******************************************************************************
* djinterp [parse]                                       symbols_tests_model.cpp
*
*   The model block: the symbol a front end fills (symbol_model.hpp), as it is
* made and as its qualifiers and flags are set.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/symbols/symbols_tests_model.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

// djinterp
#include "./symbols_tests.hpp"  // the headers under test, D_TEST_REQUIRE

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


NS_DJINTERP
NS_TESTING

/*
tests_symbols_model_made
  Verifies a symbol as it is made.
  Tests the following:
  - it is of no kind, no access and no qualifier, and refers to nothing,
  - its texts are all the empty one's id,
  - it stands nowhere.
*/
bool
tests_symbols_model_made()
{
    const parse::DSymbolData data;

    D_TEST_REQUIRE(data.m_kind == symbol_kind::unknown);
    D_TEST_REQUIRE(data.m_access == access_specifier::unspecified);
    D_TEST_REQUIRE(data.m_qualifiers == qualifier::none);
    D_TEST_REQUIRE(data.m_reserved == parse::symbol_flag::none);
    D_TEST_REQUIRE(data.m_target == 0u);
    D_TEST_REQUIRE( (data.m_name_id == 0u)       &&
                    (data.m_type_id == 0u)       &&
                    (data.m_signature_id == 0u)  &&
                    (data.m_comment_id == 0u) );
    D_TEST_REQUIRE( (data.m_location.m_file_id == 0u)  &&
                    (data.m_location.m_line == 0u)     &&
                    (data.m_location.m_column == 0u)   &&
                    (data.m_location.m_offset == 0u)   &&
                    (data.m_location.m_length == 0u) );

    return true;
}

/*
tests_symbols_model_definition
  Verifies the flag that tells a definition.
  Tests the following:
  - it is not set on a symbol just made,
  - it is set and taken away, and the byte's other bits are kept,
  - the qualifiers have no part in it.
*/
bool
tests_symbols_model_definition()
{
    parse::DSymbolData data;

    D_TEST_REQUIRE(!data.is_definition());

    data.m_reserved = 0x40u;
    data.set_definition(true);

    D_TEST_REQUIRE(data.is_definition());
    D_TEST_REQUIRE(data.m_reserved ==
                   (0x40u | parse::symbol_flag::definition));
    D_TEST_REQUIRE(data.m_qualifiers == qualifier::none);

    data.set_definition(true);

    D_TEST_REQUIRE(data.is_definition());

    data.set_definition(false);

    D_TEST_REQUIRE(!data.is_definition());
    D_TEST_REQUIRE(data.m_reserved == 0x40u);

    return true;
}

/*
tests_symbols_model_qualifiers
  Verifies the qualifiers' questions.
  Tests the following:
  - each answers for its own bit and no other's,
  - one set twice is set once.
*/
bool
tests_symbols_model_qualifiers()
{
    parse::DSymbolData data;

    data.set_qualifier(qualifier::const_ | qualifier::noexcept_);
    data.set_qualifier(qualifier::const_);

    D_TEST_REQUIRE(data.m_qualifiers ==
                   (qualifier::const_ | qualifier::noexcept_));
    D_TEST_REQUIRE( (data.is_const()) &&
                    (data.is_noexcept()) );
    D_TEST_REQUIRE( (!data.is_static())     &&
                    (!data.is_virtual())    &&
                    (!data.is_constexpr())  &&
                    (!data.is_inline())     &&
                    (!data.is_template()) );

    data.set_qualifier(qualifier::static_    | qualifier::virtual_ |
                       qualifier::constexpr_ | qualifier::inline_  |
                       qualifier::template_);

    D_TEST_REQUIRE( (data.is_static())     &&
                    (data.is_virtual())    &&
                    (data.is_constexpr())  &&
                    (data.is_inline())     &&
                    (data.is_template()) );
    D_TEST_REQUIRE(!data.has_qualifier(qualifier::deleted_));

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor
