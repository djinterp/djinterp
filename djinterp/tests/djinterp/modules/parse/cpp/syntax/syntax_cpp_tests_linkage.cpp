/*******************************************************************************
* djinterp [parse.syntax]                           syntax_cpp_tests_linkage.cpp
*
* The C++ syntax suite's "linkage" block: every function syntax_item.h
* declares, called from C++. The units that define them are built as C, so
* each call links only through the header's C linkage.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/syntax/syntax_cpp_tests_linkage.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./syntax_cpp_tests.hpp"  // corresponding header
// std
#include <cstring>  // std::memset, std::strcmp, std::strlen


/*
d_tests_syntax_cpp_names
  The spellings of kinds and statements, from C++.
  Tests the following:
  - a function definition's kind is "fn-def", a kind past the last "item"
  - a return statement is "return", no statement ""
*/
bool
d_tests_syntax_cpp_names(void)
{
    D_TEST_REQUIRE(std::strcmp(d_syntax_item_kind_name(D_SYNTAX_ITEM_FN_DEF),
                               "fn-def") == 0);
    D_TEST_REQUIRE(std::strcmp(d_syntax_item_kind_name(255u),
                               "item") == 0);
    D_TEST_REQUIRE(std::strcmp(d_syntax_statement_name(D_SYNTAX_STMT_RETURN),
                               "return") == 0);
    D_TEST_REQUIRE(std::strcmp(d_syntax_statement_name(D_SYNTAX_STMT_NONE),
                               "") == 0);

    return true;
}

/*
d_tests_syntax_cpp_items
  A C text's items, built and freed from C++.
  Tests the following:
  - d_syntax_items_build finds the definition and its return statement
  - d_syntax_items_build_with, given no options, finds the same items
  - d_syntax_items_free leaves no items
*/
bool
d_tests_syntax_cpp_items(void)
{
#if (D_INTERNAL_PARSE_HEAP == 1)
    static const char       text[]     = "int f(void)\n{\n    return 0;\n}\n";
    struct dj_source        source;
    struct dj_token         tokens[D_TESTS_SYNTAX_CPP_TOKENS];
    struct dj_syntax_groups groups;
    struct dj_syntax_items  items;
    struct dj_syntax_items  again;
    bool                    definition = false;
    bool                    returns    = false;

    std::memset(&source,
                0,
                sizeof(source));
    std::memset(&groups,
                0,
                sizeof(groups));
    std::memset(&items,
                0,
                sizeof(items));
    std::memset(&again,
                0,
                sizeof(again));
    d_source_init(&source,
                  text,
                  std::strlen(text),
                  "t.c");

    struct dj_lexer* const lexer = d_lex_c_create(&source,
                                                  0u,
                                                  D_LEX_OPT_KEYWORDS);
    const std::size_t      count = (lexer != NULL)
                                   ? d_lex_tokenize(lexer,
                                                    tokens,
                                                    D_TESTS_SYNTAX_CPP_TOKENS)
                                   : 0u;

    d_lex_destroy(lexer);
    D_TEST_REQUIRE( (count > 0u)                         &&
                    (count < D_TESTS_SYNTAX_CPP_TOKENS)  );
    D_TEST_REQUIRE(d_syntax_group(tokens,
                                  count,
                                  &groups));
    D_TEST_REQUIRE(d_syntax_items_build(tokens,
                                        count,
                                        &groups,
                                        text,
                                        &items));
    D_TEST_REQUIRE(d_syntax_items_build_with(tokens,
                                             count,
                                             &groups,
                                             text,
                                             NULL,
                                             &again));

    // the definition and the statement in its body
    for (std::size_t at = 0u; at < items.count; at++)
    {
        definition = ( (definition)                                    ||
                       (items.items[at].kind == D_SYNTAX_ITEM_FN_DEF)  );
        returns    = ( (returns)                                              ||
                       (items.items[at].statement == D_SYNTAX_STMT_RETURN)  );
    }

    const bool same = (again.count == items.count);

    d_syntax_items_free(&again);
    d_syntax_items_free(&items);
    d_syntax_groups_free(&groups);
    D_TEST_REQUIRE( (definition)  &&
                    (returns)     &&
                    (same)        );
    D_TEST_REQUIRE( (items.count == 0u)  &&
                    (again.count == 0u)  );

    return true;
#else
    D_TEST_SKIP("the parse heap is off (D_INTERNAL_PARSE_HEAP): nothing is "
                "built");
#endif  // D_INTERNAL_PARSE_HEAP
}
