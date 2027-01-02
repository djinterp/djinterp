/*******************************************************************************
* djinterp [math]                                         t_expr_face_places.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 17: the places a text may declare its variables' domains in, and
* what a name declared twice does, each the caller's choice by an
* expr_syntax, as the owner's rulings of 2026.12.21 on S678 and S680 asked
* (S691 to S698). The test includes the parts in order, one program; each
* part includes the one before it.
*   The syntax's defaults, cfg_expr.h's knobs; each place read alone and with
* the others, and the word of one's choice; their errors, in the text's
* order; expr_parse, which finds each unexpected; each of the four answers to
* a name declared twice; the term and its declarations written for each
* place and read back; the handle's str(syntax) and its chains; and the new
* entries' types.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_places.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_PLACES_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_PLACES_HPP 1

#include "./t_expr_face_declarations.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


namespace
{

    //==========================================================================
    // 17. THE PLACES
    //==========================================================================

    // d_tests_places
    //   a syntax whose declarations are _places, whose word is _word and
    // whose redeclaration is _again; the rest as made by default.
    m::expr_syntax
    d_tests_places(
        unsigned              _places,
        const char*           _word  = "where",
        m::expr_redeclaration _again = m::expr_redeclaration::refuse
    )
    {
        m::expr_syntax syntax;

        syntax.declarations     = _places;
        syntax.declaration_word = _word;
        syntax.redeclaration    = _again;

        return syntax;
    }

    // d_tests_places_written
    //   whether the handle parse makes of _text, with the syntax made by
    // default, is written for _syntax as _written, and parse reads that
    // back, with _syntax, as the same handle: its term and its
    // declarations written after it as _back.
    bool
    d_tests_places_written(
        const char*           _text,
        const m::expr_syntax& _syntax,
        const char*           _written,
        const char*           _back
    )
    {
        const m::expr     handle = m::parse(_text);
        const std::string text   = handle.str(_syntax);
        const m::expr     again  = m::parse(text, _syntax);

        return ( (handle.ok())       &&
                 (text == _written)  &&
                 (again.ok())        &&
                 (again.str() == _back) );
    }

    // d_tests_places_syntax
    //   a syntax made by default: its declarations, word and redeclaration
    // cfg_expr.h's knobs', after the term alone, "where" and refused as
    // built here; the places' flags and the answers' values.
    void
    d_tests_places_syntax()
    {
        const m::expr_syntax syntax;
        const unsigned       knobs =
            ( ( (D_CFG_MATH_EXPR_DECLARE_AFTER)  ? 1u : 0u ) |
              ( (D_CFG_MATH_EXPR_DECLARE_WHERE)  ? 2u : 0u ) |
              ( (D_CFG_MATH_EXPR_DECLARE_BEFORE) ? 4u : 0u ) |
              ( (D_CFG_MATH_EXPR_DECLARE_INLINE) ? 8u : 0u ) );

        D_TESTS_EXPECT( (syntax.declarations == knobs)      &&
                        (std::string(syntax.declaration_word) ==
                             D_CFG_MATH_EXPR_DECLARE_WORD)  &&
                        (static_cast<int>(syntax.redeclaration) ==
                             D_CFG_MATH_EXPR_REDECLARE)     &&
                        (!syntax.implied_multiplication)    &&
                        (!syntax.absolute_bars),
                        "a syntax made by default: the knobs' places, word "
                        "and redeclaration, implied multiplication and "
                        "absolute bars off");
        D_TESTS_EXPECT( (syntax.declarations == m::expr_declare_after)     &&
                        (std::string(syntax.declaration_word) == "where")  &&
                        (syntax.redeclaration ==
                             m::expr_redeclaration::refuse),
                        "the knobs' defaults: after the term alone, "
                        "\"where\", refused");
        D_TESTS_EXPECT( (m::expr_declare_none == 0u)                &&
                        (m::expr_declare_after == 1u)               &&
                        (m::expr_declare_where == 2u)               &&
                        (m::expr_declare_before == 4u)              &&
                        (m::expr_declare_inline == 8u)              &&
                        (m::expr_declare_every ==
                             ( m::expr_declare_after  |
                               m::expr_declare_where  |
                               m::expr_declare_before |
                               m::expr_declare_inline ))            &&
                        (static_cast<int>(
                             m::expr_redeclaration::refuse) ==
                             D_CFG_MATH_EXPR_REDECLARE_REFUSE)      &&
                        (static_cast<int>(
                             m::expr_redeclaration::keep_last) ==
                             D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST)   &&
                        (static_cast<int>(
                             m::expr_redeclaration::keep_first) ==
                             D_CFG_MATH_EXPR_REDECLARE_KEEP_FIRST)  &&
                        (static_cast<int>(
                             m::expr_redeclaration::refuse_different) ==
                             D_CFG_MATH_EXPR_REDECLARE_REFUSE_DIFFERENT),
                        "the places' four flags and every, and the four "
                        "answers, cfg_expr.h's values");

        return;
    }

    // d_tests_places_grammar
    //   each place alone: after a semicolon, after the word or a word of
    // one's choice, before the term, at a variable's place in a group, a
    // call, a matrix literal and before an index; the four together, the
    // declarations in the text's order; and a syntax of no place.
    void
    d_tests_places_grammar()
    {
        const m::expr_syntax after  = d_tests_places(m::expr_declare_after);
        const m::expr_syntax where  = d_tests_places(m::expr_declare_where);
        const m::expr_syntax before = d_tests_places(m::expr_declare_before);
        const m::expr_syntax marks  = d_tests_places(m::expr_declare_inline);
        const m::expr_syntax every  = d_tests_places(m::expr_declare_every);

        D_TESTS_EXPECT( (d_tests_declared_as("sqrt(x ^ 2); x, y: real",
                                             "sqrt(x ^ 2)",
                                             "x: real; y: real",
                                             after))            &&
                        (d_tests_declared_as("sqrt(x ^ 2) where x, y: real; "
                                             "A: matrix(2, 2)",
                                             "sqrt(x ^ 2)",
                                             "x: real; y: real; "
                                             "A: matrix(2, 2)",
                                             where))            &&
                        (d_tests_declared_as("x ^ 2 assuming x: real",
                                             "x ^ 2",
                                             "x: real",
                                             d_tests_places(
                                                 m::expr_declare_where,
                                                 "assuming")))  &&
                        (d_tests_declared_as("x, y: real; A: matrix(2, 2); "
                                             "x * y + A[1, 1]",
                                             "x * y + A[1, 1]",
                                             "x: real; y: real; "
                                             "A: matrix(2, 2)",
                                             before)),
                        "after a semicolon, after the word or a word of "
                        "one's choice, before the term, each alone");
        D_TESTS_EXPECT( (d_tests_declared_as("(x: real) ^ 2",
                                             "x ^ 2",
                                             "x: real",
                                             marks))  &&
                        (d_tests_declared_as("sin(x: real) + atan2(y, "
                                             "z: positive)",
                                             "sin(x) + atan2(y, z)",
                                             "x: real; z: positive",
                                             marks))  &&
                        (d_tests_declared_as("[x: integer, 2; 3, y: real]",
                                             "[x, 2; 3, y]",
                                             "x: integer; y: real",
                                             marks))  &&
                        (d_tests_declared_as("(A: matrix(2, 2))[1, 2]",
                                             "A[1, 2]",
                                             "A: matrix(2, 2)",
                                             marks)),
                        "at a variable's place: a group, a call's "
                        "arguments, a matrix literal's elements, before an "
                        "index");
        D_TESTS_EXPECT( (d_tests_declared_as("w: positive; (x: real) * y * "
                                             "w where y: integer; "
                                             "z: real",
                                             "x * y * w",
                                             "w: positive; x: real; "
                                             "y: integer; z: real",
                                             every))  &&
                        (d_tests_declared_as("w: positive; x * w; "
                                             "x: real",
                                             "x * w",
                                             "w: positive; x: real",
                                             every))  &&
                        (d_tests_declared_as("where + 1; where: real",
                                             "where + 1",
                                             "where: real",
                                             after))  &&
                        (d_tests_declared_as("x ^ 2",
                                             "x ^ 2",
                                             "",
                                             d_tests_places(
                                                 m::expr_declare_none))),
                        "the four together, the declarations in the "
                        "text's order; the word a name where its place is "
                        "off; a term with no declaration at no place");

        return;
    }

    // d_tests_places_errors
    //   each place's errors in the text's order: those before the term
    // first, missing before its semicolon; then a variable's place's, read
    // with the term's tokens, a mark not a whole item unexpected at its
    // next token; then the term's; then those after it, the word's list
    // among them; an operand missing before the word; a semicolon no place
    // reads, and a place off, as the language read them before.
    void
    d_tests_places_errors()
    {
        const m::expr_status unexpected = m::expr_status::unexpected_token;
        const m::expr_status missing    = m::expr_status::missing_operand;
        const m::expr_status unknown    = m::expr_status::unknown_name;
        const m::expr_syntax where      = d_tests_places(m::expr_declare_where);
        const m::expr_syntax before     =
            d_tests_places(m::expr_declare_before);
        const m::expr_syntax marks      =
            d_tests_places(m::expr_declare_inline);
        const m::expr_syntax every      = d_tests_places(m::expr_declare_every);

        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x: ; x",
                                                                 before),
                                          missing,
                                          3,
                                          "a domain is missing before "
                                          "';'"))                      &&
                        (d_tests_is_error(m::expr_parse_declared("x: reals; "
                                                                 "x +",
                                                                 before),
                                          unknown,
                                          3,
                                          "no domain named 'reals'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x: real; "
                                                                 "x +",
                                                                 before),
                                          missing,
                                          12,
                                          "an operand is missing at the "
                                          "end")),
                        "before the term: its errors first, what is "
                        "missing missing before its semicolon; then the "
                        "term's");
        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("sin(x: "
                                                                 "reals)",
                                                                 marks),
                                          unknown,
                                          7,
                                          "no domain named 'reals'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("sin(x: real "
                                                                 "y)",
                                                                 marks),
                                          unexpected,
                                          12,
                                          "unexpected 'y'"))           &&
                        (d_tests_is_error(m::expr_parse_declared("x + * "
                                                                 "sin(y: "
                                                                 "reals)",
                                                                 marks),
                                          unknown,
                                          13,
                                          "no domain named 'reals'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x + * "
                                                                 "sin(y: "
                                                                 "real)",
                                                                 marks),
                                          unexpected,
                                          4,
                                          "unexpected '*'"))           &&
                        (d_tests_is_error(m::expr_parse_declared("sin(y: "
                                                                 "reals) + * "
                                                                 "x",
                                                                 marks),
                                          unknown,
                                          7,
                                          "no domain named 'reals'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x + y: real",
                                                                 marks),
                                          unexpected,
                                          5,
                                          "unexpected ':'")),
                        "at a variable's place: its errors before the "
                        "term's, read with its tokens; a mark not a whole "
                        "item unexpected at its next token; a colon in no "
                        "bracket no mark");
        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x + where "
                                                                 "x: real",
                                                                 where),
                                          missing,
                                          4,
                                          "an operand is missing before "
                                          "'where'"))            &&
                        (d_tests_is_error(m::expr_parse_declared("x where",
                                                                 where),
                                          missing,
                                          7,
                                          "a variable's name is missing "
                                          "at the end"))         &&
                        (d_tests_is_error(m::expr_parse_declared("x where "
                                                                 "x: real; "
                                                                 "y real",
                                                                 where),
                                          unexpected,
                                          19,
                                          "unexpected 'real'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x ^ 2; "
                                                                 "x: real",
                                                                 where),
                                          unexpected,
                                          5,
                                          "unexpected ';'"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x: real; "
                                                                 "x; y: real",
                                                                 before),
                                          unexpected,
                                          10,
                                          "unexpected ';'"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x where "
                                                                 "x: real"),
                                          unexpected,
                                          9,
                                          "unexpected ':'"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x; x: real",
                                                                 d_tests_places(
                                                                     0u)),
                                          unexpected,
                                          1,
                                          "unexpected ';'")),
                        "after the word: an operand missing before it, its "
                        "list's errors; a semicolon no place reads; a place "
                        "off, as before");
        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x: reals; "
                                                                 "(y: reals) "
                                                                 "where "
                                                                 "z: reals",
                                                                 every),
                                          unknown,
                                          3,
                                          "no domain named 'reals'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x: real; "
                                                                 "(y: reals) "
                                                                 "where "
                                                                 "z: reals",
                                                                 every),
                                          unknown,
                                          13,
                                          "no domain named 'reals'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x: real; "
                                                                 "(y: real) "
                                                                 "where "
                                                                 "z: reals",
                                                                 every),
                                          unknown,
                                          28,
                                          "no domain named 'reals'")),
                        "the four together: the first in the text's order");

        return;
    }

    // d_tests_places_parse
    //   expr_parse, a term alone: a declaration at any of the syntax's
    // places unexpected at its first mark, the semicolon, the word or a
    // colon, after any error of the term.
    void
    d_tests_places_parse()
    {
        const m::expr_status unexpected = m::expr_status::unexpected_token;
        const m::expr_status missing    = m::expr_status::missing_operand;
        const m::expr_syntax every      = d_tests_places(m::expr_declare_every);

        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse("x; x: real", every),
                                          unexpected,
                                          1,
                                          "unexpected ';'"))      &&
                        (d_tests_is_error(m::expr_parse("x where x: real",
                                                        every),
                                          unexpected,
                                          2,
                                          "unexpected 'where'"))  &&
                        (d_tests_is_error(m::expr_parse("x: real; x",
                                                        every),
                                          unexpected,
                                          1,
                                          "unexpected ':'"))      &&
                        (d_tests_is_error(m::expr_parse("sin(x: real)",
                                                        every),
                                          unexpected,
                                          5,
                                          "unexpected ':'"))      &&
                        (d_tests_is_error(m::expr_parse("x + where x: real",
                                                        every),
                                          missing,
                                          4,
                                          "an operand is missing before "
                                          "'where'"))             &&
                        (m::expr_parse("x ^ 2", every).is_ok()),
                        "expr_parse: each place's declaration unexpected at "
                        "its first mark, after the term's error");

        return;
    }

    // d_tests_places_redeclaration
    //   a name declared twice, across the places, in the text's order:
    // refused at the second; its last kept; its first kept; kept where
    // both say the same, refused where they differ, the two named.
    void
    d_tests_places_redeclaration()
    {
        const m::expr_status unexpected = m::expr_status::unexpected_token;
        const unsigned       places     = ( m::expr_declare_after  |
                                            m::expr_declare_before |
                                            m::expr_declare_inline );
        const char*          text       = "x: real; (x: integer) + y; "
                                          "x: positive";

        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared(
                                              text,
                                              d_tests_places(places)),
                                          unexpected,
                                          10,
                                          "'x' is declared twice"))  &&
                        (d_tests_declared_as(text,
                                             "x + y",
                                             "x: positive",
                                             d_tests_places(
                                                 places,
                                                 "where",
                                                 m::expr_redeclaration::
                                                     keep_last)))    &&
                        (d_tests_declared_as(text,
                                             "x + y",
                                             "x: real",
                                             d_tests_places(
                                                 places,
                                                 "where",
                                                 m::expr_redeclaration::
                                                     keep_first))),
                        "refused at the second, its last kept, its first "
                        "kept");
        D_TESTS_EXPECT( (d_tests_declared_as("x: real; (x: real) + y; "
                                             "x, y: real",
                                             "x + y",
                                             "x: real; y: real",
                                             d_tests_places(
                                                 places,
                                                 "where",
                                                 m::expr_redeclaration::
                                                     refuse_different)))  &&
                        (d_tests_is_error(m::expr_parse_declared(
                                              text,
                                              d_tests_places(
                                                  places,
                                                  "where",
                                                  m::expr_redeclaration::
                                                      refuse_different)),
                                          unexpected,
                                          10,
                                          "'x' is declared twice, as real "
                                          "and as integer"))              &&
                        (d_tests_is_error(m::expr_parse_declared(
                                              "A; A: matrix(2, 2); "
                                              "A: matrix(3, 3)",
                                              d_tests_places(
                                                  places,
                                                  "where",
                                                  m::expr_redeclaration::
                                                      refuse_different)),
                                          unexpected,
                                          20,
                                          "'A' is declared twice, as "
                                          "matrix(2, 2) and as "
                                          "matrix(3, 3)"))                &&
                        (d_tests_is_error(m::expr_parse_declared("x; x, x: "
                                                                 "real"),
                                          unexpected,
                                          6,
                                          "'x' is declared twice")),
                        "kept where both say the same, refused where they "
                        "differ, a matrix's shapes named; a name twice in "
                        "one declaration refused by default");

        return;
    }

    // d_tests_places_render
    //   a term and its declarations written for each place, the first of a
    // syntax's in the order after, the word, before, the variables'; a
    // mark bare where its variable is a bracket's whole item, else in
    // brackets of its own; a name the term lacks left out where the
    // variables' places are the syntax's alone; the term alone where
    // there is no declaration, or no place; each read back.
    void
    d_tests_places_render()
    {
        const char* text = "sqrt(x ^ 2) + A[1, 1] + sin(y); x, y: real; "
                           "A: matrix(2, 2)";

        D_TESTS_EXPECT( (d_tests_places_written(
                            text,
                            d_tests_places(m::expr_declare_every),
                            "sqrt(x ^ 2) + A[1, 1] + sin(y); x: real; "
                            "y: real; A: matrix(2, 2)",
                            "sqrt(x ^ 2) + A[1, 1] + sin(y); x: real; "
                            "y: real; A: matrix(2, 2)"))  &&
                        (d_tests_places_written(
                            text,
                            d_tests_places(m::expr_declare_where |
                                           m::expr_declare_before),
                            "sqrt(x ^ 2) + A[1, 1] + sin(y) where x: real; "
                            "y: real; A: matrix(2, 2)",
                            "sqrt(x ^ 2) + A[1, 1] + sin(y); x: real; "
                            "y: real; A: matrix(2, 2)"))  &&
                        (d_tests_places_written(
                            text,
                            d_tests_places(m::expr_declare_where,
                                           "assuming"),
                            "sqrt(x ^ 2) + A[1, 1] + sin(y) assuming "
                            "x: real; y: real; A: matrix(2, 2)",
                            "sqrt(x ^ 2) + A[1, 1] + sin(y); x: real; "
                            "y: real; A: matrix(2, 2)"))  &&
                        (d_tests_places_written(
                            text,
                            d_tests_places(m::expr_declare_before |
                                           m::expr_declare_inline),
                            "x: real; y: real; A: matrix(2, 2); "
                            "sqrt(x ^ 2) + A[1, 1] + sin(y)",
                            "sqrt(x ^ 2) + A[1, 1] + sin(y); x: real; "
                            "y: real; A: matrix(2, 2)")),
                        "the first place of the syntax's: after, the word, "
                        "before; each read back");
        D_TESTS_EXPECT( (d_tests_places_written(
                            text,
                            d_tests_places(m::expr_declare_inline),
                            "sqrt((x: real) ^ 2) + (A: matrix(2, 2))[1, 1] "
                            "+ sin(y: real)",
                            "sqrt(x ^ 2) + A[1, 1] + sin(y); x: real; "
                            "A: matrix(2, 2); y: real"))  &&
                        (d_tests_places_written(
                            "x ^ 2; x: real; z: integer",
                            d_tests_places(m::expr_declare_inline),
                            "(x: real) ^ 2",
                            "x ^ 2; x: real"))            &&
                        (d_tests_places_written(
                            "x ^ 2; x: real",
                            d_tests_places(m::expr_declare_none),
                            "x ^ 2",
                            "x ^ 2"))                     &&
                        (d_tests_places_written(
                            "x ^ 2",
                            d_tests_places(m::expr_declare_every),
                            "x ^ 2",
                            "x ^ 2")),
                        "at the variables' places: bare as a whole item, "
                        "else bracketed; a name the term lacks left out; "
                        "no place, or no declaration, the term alone");

        return;
    }

    // d_tests_places_handle
    //   the handle: parse reads each place with its syntax; str() writes
    // the declarations after the term, as before; simplify and diff read
    // them and their chains keep them, str(syntax) writing them at the
    // syntax's place; a handle of an error writes its message.
    void
    d_tests_places_handle()
    {
        const m::expr_syntax where = d_tests_places(m::expr_declare_where);
        const m::expr_syntax marks = d_tests_places(m::expr_declare_inline);
        const m::expr        bad   = m::parse("x where", where);

        D_TESTS_EXPECT( (m::parse("sqrt(x ^ 2) where x: real",
                                  where).str() == "sqrt(x ^ 2); x: real")  &&
                        (m::parse("sqrt(x ^ 2) where x: real",
                                  where).simplify().str(where) ==
                             "abs(x) where x: real")                       &&
                        (m::parse("abs(x: real)",
                                  marks).diff("x").str(marks) ==
                             "sign(x: real)")                              &&
                        (m::parse("sin(x: real) ^ 2",
                                  marks).diff("x").simplify().str() ==
                             m::parse("sin(x) ^ 2; x: real").diff("x")
                                 .simplify().str())                        &&
                        (!bad.ok())                                        &&
                        (bad.str(where) == bad.str()),
                        "the handle: each place read with its syntax; "
                        "str() after the term; the chains keep them; "
                        "str(syntax) at its place; an error its message");

        return;
    }

    // d_tests_places_types
    //   the new entries' and members' types, asserted.
    void
    d_tests_places_types()
    {
        const m::expr              h = m::parse("x");
        const m::expr_syntax       s;
        const m::expr_term         t;
        const m::expr_declarations d;

        D_STATIC_ASSERT( (std::is_same<decltype(h.str(s)),
                                       std::string>::value)  &&
                         (std::is_same<decltype(m::expr_render(t, d, s)),
                                       std::string>::value)  &&
                         (std::is_same<decltype(s.declarations),
                                       unsigned>::value)     &&
                         (std::is_same<decltype(s.declaration_word),
                                       const char*>::value)  &&
                         (std::is_same<decltype(s.redeclaration),
                                       m::expr_redeclaration>::value),
                         "str(syntax), expr_render of a term and its "
                         "declarations for a syntax, the syntax's new "
                         "fields");
        static_cast<void>(h);
        static_cast<void>(s);
        static_cast<void>(t);
        static_cast<void>(d);

        D_TESTS_EXPECT( true,
                        "the types asserted");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_PLACES_HPP
