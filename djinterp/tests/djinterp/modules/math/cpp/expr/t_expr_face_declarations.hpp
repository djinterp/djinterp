/*******************************************************************************
* djinterp [math]                                   t_expr_face_declarations.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 16: the declarations a text gives after its term, as the owner
* ruled for S661. The test includes the parts in order, one program; each
* part includes the one before it.
*   The colon a symbol; the declarations' grammar, each domain's word and a
* matrix's shape, read by expr_parse_declared; their errors, each at its
* token; expr_parse, which reads a term alone; the declarations' members and
* words, and their text; and the handle, whose parse reads them, whose
* simplify and diff read them with those given after them, whose str()
* writes them, and whose chains keep them.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_declarations.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_DECLARATIONS_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_DECLARATIONS_HPP 1

#include "./t_expr_face_derivative.hpp"    // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


namespace
{

    //==========================================================================
    // 16. THE DECLARATIONS
    //==========================================================================

    // d_tests_declared_as
    //   whether expr_parse_declared reads _text, with _syntax, as the term
    // whose text is _term and the declarations whose text is _declared.
    bool
    d_tests_declared_as(
        const char*           _text,
        const char*           _term,
        const char*           _declared,
        const m::expr_syntax& _syntax = m::expr_syntax()
    )
    {
        const m::expr_result<m::expr_declared_term> read =
            m::expr_parse_declared(_text, _syntax);

        return ( (read.is_ok())                                &&
                 (m::expr_render(read.value().term) == _term)  &&
                 (m::expr_render(read.value().declarations) == _declared) );
    }

    // d_tests_declarations_tokens
    //   the colon a symbol, at its place, in a term and after it.
    void
    d_tests_declarations_tokens()
    {
        typedef m::expr_token    tok;
        const m::expr_token_kind name      = m::expr_token_kind::name;
        const m::expr_token_kind symbol    = m::expr_token_kind::symbol;
        const m::expr_token_kind semicolon = m::expr_token_kind::semicolon;

        D_TESTS_EXPECT( d_tests_tokens_are("x; x: real",
                                           { tok(name, "x", 0),
                                             tok(semicolon, ";", 1),
                                             tok(name, "x", 3),
                                             tok(symbol, ":", 4),
                                             tok(name, "real", 6) }),
                        "x; x: real: a name, a semicolon, a name, the colon "
                        "and a name");
        D_TESTS_EXPECT( d_tests_tokens_are("a::b",
                                           { tok(name, "a", 0),
                                             tok(symbol, ":", 1),
                                             tok(symbol, ":", 2),
                                             tok(name, "b", 3) }),
                        "two colons, two symbols: no token of two");

        return;
    }

    // d_tests_declarations_grammar
    //   expr_parse_declared: the term before the first semicolon in no
    // bracket, then each declaration after a semicolon of its own, a name or
    // several, a colon and a domain's word, a matrix's shape after it where
    // given; none where no such semicolon is.
    void
    d_tests_declarations_grammar()
    {
        m::expr_syntax implied;
        m::expr_syntax bars;

        implied.implied_multiplication = true;
        bars.absolute_bars             = true;

        D_TESTS_EXPECT( (d_tests_declared_as("sqrt(x ^ 2); x: real",
                                             "sqrt(x ^ 2)",
                                             "x: real"))     &&
                        (d_tests_declared_as("x", "x", ""))  &&
                        (d_tests_declared_as("x * y; x, y: positive; "
                                             "A: matrix(2, 3)",
                                             "x * y",
                                             "x: positive; y: positive; "
                                             "A: matrix(2, 3)")),
                        "a term, then its declarations, several names to one "
                        "domain parted by commas, a matrix's shape; a term "
                        "with none");
        D_TESTS_EXPECT( (d_tests_declared_as("x+y;x:integer;y:complex",
                                             "x + y",
                                             "x: integer; y: complex"))   &&
                        (d_tests_declared_as("q * x; q: quaternion; "
                                             "A: matrix",
                                             "q * x",
                                             "q: quaternion; A: matrix")),
                        "every domain's word, spaces or none, a matrix of no "
                        "shape");
        D_TESTS_EXPECT( (d_tests_declared_as("[1, 2; 3, 4] * A; A: matrix",
                                             "[1, 2; 3, 4] * A",
                                             "A: matrix"))                &&
                        (d_tests_declared_as("f(x)[1]; x: real",
                                             "f(x)[1]",
                                             "x: real")),
                        "a semicolon in brackets parts a literal's rows, the "
                        "first in none the term from its declarations");
        D_TESTS_EXPECT( (d_tests_declared_as("real + 1; real: real",
                                             "real + 1",
                                             "real: real"))               &&
                        (d_tests_declared_as("matrix * 2; "
                                             "matrix: matrix(2, 2)",
                                             "matrix * 2",
                                             "matrix: matrix(2, 2)")),
                        "a domain's word read only after a colon: a variable "
                        "may be named by one");
        D_TESTS_EXPECT( (d_tests_declared_as("2x; x: real",
                                             "2 * x",
                                             "x: real",
                                             implied))                    &&
                        (d_tests_declared_as("|x|; x: real",
                                             "abs(x)",
                                             "x: real",
                                             bars)),
                        "the syntax's options read the term as before");

        return;
    }

    // d_tests_declarations_errors
    //   the term's errors first, then the declarations', each at its token:
    // a token out of place, a word's or a constant's name, a name declared
    // twice, unexpected; the text ending in a declaration, missing; a domain
    // the language has not, an unknown name; a matrix's rows or columns not
    // a whole number from 1, a bad shape.
    void
    d_tests_declarations_errors()
    {
        const m::expr_status unexpected = m::expr_status::unexpected_token;
        const m::expr_status missing    = m::expr_status::missing_operand;

        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x +; "
                                                                 "x: real"),
                                          missing,
                                          3,
                                          "an operand is missing before "
                                          "';'"))             &&
                        (d_tests_is_error(m::expr_parse_declared("; x: real"),
                                          missing,
                                          0,
                                          "an operand is missing before "
                                          "';'"))             &&
                        (d_tests_is_error(m::expr_parse_declared("x[1; 2]; "
                                                                 "x: real"),
                                          unexpected,
                                          3,
                                          "unexpected ';'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("(x; "
                                                                 "x: real)"),
                                          unexpected,
                                          5,
                                          "unexpected ':'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x: real"),
                                          unexpected,
                                          1,
                                          "unexpected ':'")),
                        "the term's errors first: an operand missing before "
                        "the semicolon; a semicolon or a colon in it");
        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x; "),
                                          missing,
                                          3,
                                          "a variable's name is missing at "
                                          "the end"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x; x"),
                                          missing,
                                          4,
                                          "a declaration's ':' is missing "
                                          "at the end"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x; x:"),
                                          missing,
                                          5,
                                          "a domain is missing at the "
                                          "end"))         &&
                        (d_tests_is_error(m::expr_parse_declared("x; x: real;"),
                                          missing,
                                          11,
                                          "a variable's name is missing at "
                                          "the end"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "A: matrix(2, "
                                                                 "2"),
                                          missing,
                                          17,
                                          "a matrix's shape is missing at "
                                          "the end")),
                        "the text ending in a declaration: each part "
                        "missing, at the end");
        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x; x real"),
                                          unexpected,
                                          5,
                                          "unexpected 'real'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x; 2: real"),
                                          unexpected,
                                          3,
                                          "unexpected '2'"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "x: real y"),
                                          unexpected,
                                          11,
                                          "unexpected 'y'"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "A: real(2, "
                                                                 "2)"),
                                          unexpected,
                                          10,
                                          "unexpected '('"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "A: matrix(2; "
                                                                 "2)"),
                                          unexpected,
                                          14,
                                          "unexpected ';'")),
                        "a token out of place: unexpected, at it");
        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "pi: real"),
                                          unexpected,
                                          3,
                                          "'pi' is a constant, not a "
                                          "variable to declare"))    &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "mod: real"),
                                          unexpected,
                                          3,
                                          "'mod' is an operator, not a "
                                          "variable to declare"))    &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "x: real; "
                                                                 "x: integer"),
                                          unexpected,
                                          12,
                                          "'x' is declared twice"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "x, x: real"),
                                          unexpected,
                                          6,
                                          "'x' is declared twice")),
                        "a constant's or a word's name, or a name declared "
                        "twice: no variable to declare");
        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "x: reals"),
                                          m::expr_status::unknown_name,
                                          6,
                                          "no domain named 'reals'"))  &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "A: matrix(0, "
                                                                 "2)"),
                                          m::expr_status::bad_shape,
                                          13,
                                          "a matrix's rows and columns are "
                                          "whole numbers from 1"))     &&
                        (d_tests_is_error(m::expr_parse_declared("x; "
                                                                 "A: matrix("
                                                                 "2.5, 2)"),
                                          m::expr_status::bad_shape,
                                          13,
                                          "a matrix's rows and columns are "
                                          "whole numbers from 1"))     &&
                        (d_tests_is_error(m::expr_parse_declared(
                                              "x; A: matrix(2, "
                                              "99999999999999999999999)"),
                                          m::expr_status::bad_shape,
                                          16,
                                          "a matrix's rows and columns are "
                                          "whole numbers from 1")),
                        "a domain the language has not, an unknown name; a "
                        "matrix's rows or columns 0, a fraction, or too "
                        "large, a bad shape");

        return;
    }

    // d_tests_declarations_parse
    //   expr_parse reads a term alone, as before: a semicolon in no bracket
    // unexpected, at it, after any error of the term before it; a colon in
    // a term, unexpected.
    void
    d_tests_declarations_parse()
    {
        const m::expr_status unexpected = m::expr_status::unexpected_token;

        D_TESTS_EXPECT( (d_tests_is_error(m::expr_parse("x; x: real"),
                                          unexpected,
                                          1,
                                          "unexpected ';'"))  &&
                        (d_tests_is_error(m::expr_parse("x +; x: real"),
                                          m::expr_status::missing_operand,
                                          3,
                                          "an operand is missing before "
                                          "';'"))             &&
                        (d_tests_is_error(m::expr_parse("x: real"),
                                          unexpected,
                                          1,
                                          "unexpected ':'")),
                        "expr_parse: a term alone; declarations after it "
                        "unexpected at their semicolon, after the term's "
                        "errors; a colon in the term unexpected");
        D_TESTS_EXPECT( (d_tests_same(m::expr_parse_declared("x * (1 + y)")
                                          .value()
                                          .term,
                                      m::expr_parse("x * (1 + y)").value())) &&
                        (m::expr_parse_declared("x * (1 + y)")
                             .value()
                             .declarations
                             .empty()),
                        "a text of a term alone: expr_parse's term, and no "
                        "declaration");

        return;
    }

    // d_tests_declarations_members
    //   the declarations' new members, at of a declaration and of other
    // declarations, name and declaration by index; each domain's word, both
    // ways; and declarations' text.
    void
    d_tests_declarations_members()
    {
        const m::expr_domain domains[] = { m::expr_domain::complex,
                                           m::expr_domain::real,
                                           m::expr_domain::positive,
                                           m::expr_domain::integer,
                                           m::expr_domain::quaternion,
                                           m::expr_domain::matrix };
        const char* const    words[]   = { "complex", "real", "positive",
                                           "integer", "quaternion",
                                           "matrix" };
        bool                 named     = true;
        m::expr_domain       read      = m::expr_domain::real;

        // each word, both ways
        for (std::size_t i = 0; i < 6; ++i)
        {
            m::expr_domain domain = m::expr_domain::complex;

            named = ( (named)                                   &&
                      (std::string(m::expr_domain_name(domains[i])) ==
                           words[i])                            &&
                      (m::expr_domain_named(words[i], domain))  &&
                      (domain == domains[i]) );
        }

        D_TESTS_EXPECT( (named)                                 &&
                        (!m::expr_domain_named("reals", read))  &&
                        (read == m::expr_domain::real),
                        "each domain's word, its domain's name and named by "
                        "it; no other word, the domain left as it was");

        m::expr_declarations joined =
            m::declare("x", m::expr_domain::real)
                .at("y", m::expr_domain::integer);
        m::expr_declarations shape;

        joined.at(m::declare("y", m::expr_domain::positive)
                      .at("z", m::expr_domain::quaternion));
        joined.at("A", m::expr_declaration(2, 3));
        shape.at("B", 2, 0);

        D_TESTS_EXPECT( (joined.size() == 4)            &&
                        (joined.name(0) == "x")         &&
                        (joined.name(3) == "A")         &&
                        (joined.declaration(1).domain ==
                             m::expr_domain::positive)  &&
                        (joined.declaration(3).columns == 3),
                        "at of declarations: each in turn, the later kept "
                        "where both declare a name, in the order first "
                        "declared; at of a declaration; name and declaration "
                        "by index");
        D_TESTS_EXPECT( (m::expr_render(joined) ==
                             "x: real; y: positive; z: quaternion; "
                             "A: matrix(2, 3)")                           &&
                        (m::expr_render(m::expr_declarations()).empty())  &&
                        (m::expr_render(shape) == "B: matrix"),
                        "declarations' text, each parted by a semicolon; "
                        "none, the empty string; a matrix of half a shape, "
                        "of none");

        return;
    }

    // d_tests_declarations_handle
    //   parse reads the declarations into the handle; simplify and diff read
    // them, then those given them, the given kept where both declare a name;
    // each handle they make holds the declarations it was made by; subs adds
    // the replacement's; eval reads none; str() writes them, and parse reads
    // str() back.
    void
    d_tests_declarations_handle()
    {
        const m::expr  root   = m::parse("sqrt(x ^ 2); x: real");
        const m::expr  plain  = m::parse("sqrt(x ^ 2)");
        const m::expr  bent   = m::parse("abs(x); x: real");
        const m::expr  failed = m::parse("x; x: reals");
        const char*    texts[] = { "sqrt(x ^ 2); x: real",
                                   "x * y; x, y: positive; A: matrix(2, 3)",
                                   "A * B + B * A; A, B: matrix(2, 2)",
                                   "x ^ 2",
                                   "[1, 2; 3, 4] * A; A: matrix" };
        bool           round  = true;

        D_TESTS_EXPECT( (root.ok())                             &&
                        (root.declarations().size() == 1)       &&
                        (root.declarations().find("x")->domain ==
                             m::expr_domain::real)              &&
                        (root.str() == "sqrt(x ^ 2); x: real")  &&
                        (plain.declarations().empty())          &&
                        (plain.str() == "sqrt(x ^ 2)"),
                        "parse: the term and its declarations, which str() "
                        "writes after it; none for a text of none");
        D_TESTS_EXPECT( (!failed.ok())                      &&
                        (failed.declarations().empty())     &&
                        (failed.error().status ==
                             m::expr_status::unknown_name)  &&
                        (m::try_parse("x; x: reals").is_err()),
                        "a declaration's error, the handle's and try_parse's");
        D_TESTS_EXPECT( (root.simplify().str() == "abs(x); x: real")  &&
                        (plain.simplify().str() == "sqrt(x ^ 2)")     &&
                        (plain.simplify(m::declare("x", m::expr_domain::real))
                             .str() == "abs(x); x: real")             &&
                        (m::parse("A * B + B * A; A, B: matrix(2, 2)")
                             .simplify()
                             .str() ==
                             "A * B + B * A; A: matrix(2, 2); "
                             "B: matrix(2, 2)")                       &&
                        (m::parse("A * B + B * A").simplify().str() ==
                             "2 * A * B"),
                        "simplify: the text's declarations, and those given "
                        "it, which its handle holds");
        D_TESTS_EXPECT( (bent.diff("x").str() == "sign(x); x: real")         &&
                        (!m::parse("abs(x)").diff("x").ok())                 &&
                        (bent.diff("x",
                                   m::declare("x", m::expr_domain::complex))
                             .error()
                             .status == m::expr_status::not_differentiable)  &&
                        (bent.diff("x").diff("x").str() == "0; x: real")     &&
                        (m::parse("x ^ 3; x: real").diff("x", 2).str() ==
                             "6 * x; x: real"),
                        "diff: the text's declarations, a chain's kept, "
                        "those given it kept where both declare a name");
        D_TESTS_EXPECT( (m::parse("x * y; y: real")
                             .subs("x", m::parse("z; z: positive"))
                             .str() == "z * y; y: real; z: positive")    &&
                        (m::parse("x ^ 2; x: real")
                             .eval<double>(m::at("x", 3.0))
                             .value() == 9.0),
                        "subs adds the replacement's declarations after the "
                        "handle's; eval reads none");

        // parse reads str() back as the handle
        for (std::size_t i = 0; i < 5; ++i)
        {
            const m::expr first  = m::parse(texts[i]);
            const m::expr second = m::parse(first.str());

            round = ( (round)                                      &&
                      (second.ok())                                &&
                      (d_tests_same(second.term(), first.term()))  &&
                      (m::expr_render(second.declarations()) ==
                           m::expr_render(first.declarations())) );
        }

        D_TESTS_EXPECT( round,
                        "parse(str()): the handle's term and declarations "
                        "again, of five texts");

        return;
    }

    // d_tests_declarations_types
    //   the new entries' and members' types.
    void
    d_tests_declarations_types()
    {
        const m::expr       h = m::parse("x");
        m::expr_declarations d;

        D_STATIC_ASSERT( (std::is_same<decltype(m::expr_parse_declared("x")),
                                       m::expr_result<
                                           m::expr_declared_term> >::value)  &&
                         (std::is_same<decltype(h.declarations()),
                                       const m::expr_declarations&>::value)  &&
                         (std::is_same<decltype(m::expr_render(d)),
                                       std::string>::value)                  &&
                         (std::is_same<decltype(d.at(d)),
                                       m::expr_declarations&>::value),
                         "expr_parse_declared, declarations(), expr_render of "
                         "declarations, at of declarations");
        D_STATIC_ASSERT( (std::is_constructible<m::expr,
                                                m::expr_term,
                                                m::expr_declarations>::value),
                         "a handle of a term and declarations");
        static_cast<void>(h);
        static_cast<void>(d);

        D_TESTS_EXPECT( true,
                        "the types asserted");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_DECLARATIONS_HPP
