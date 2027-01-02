/*******************************************************************************
* djinterp [parse]                                   clang_tests_definitions.cpp
*
*   The definitions block: the functions that DCppDefParser finds defined, and
* what it records of their bodies.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_definitions.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

// djinterp
#include "./clang_tests.hpp"  // the front ends, cl_read, cl_outline

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// std
#include <string>  // std::string


NS_DJINTERP
NS_TESTING

/*
tests_clang_definitions_found
  Verifies which functions are defined.
  Tests the following:
  - free, in a class and outside it, in a namespace, and templates of
    them,
  - one defaulted, or deleted, which is a definition without a body,
  - a constructor's initializers, which name members,
  - one only declared is not recorded, nor is anything but a function.
*/
bool
tests_clang_definitions_found()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(
        reading,
        "void declared(int);\n"
        "int variable = 1;\n"
        "int one(int a) { return a; }\n"
        "namespace n {\n"
        "struct S {\n"
        "    S() = default;\n"
        "    S(char) = delete;\n"
        "    S(int x);\n"
        "    ~S() {}\n"
        "    int in() const { return 1; }\n"
        "    int out();\n"
        "    operator int() const { return 2; }\n"
        "    template<typename T> T made(T t) { return t; }\n"
        "    int kept;\n"
        "};\n"
        "int S::out() { return 3; }\n"
        "S::S(int x) : kept(x) {}\n"
        "}\n"
        "template<typename T> void later(T) {}\n"
        "template<> void later<int>(int) {}\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "definition one : int (int) = int one(int a) def\n"
            "  parameter a : int = int a def\n"
            "  return\n"
            "  decl_ref a : int\n"
            "definition S : void () = S() = default [defaulted] def\n"
            "definition S : void (char) = S(char) = delete [deleted] def\n"
            "  parameter : char = char def\n"
            "definition ~S : void () = ~S() def\n"
            "definition in : int () const = int in() const [const] def\n"
            "  return\n"
            "definition operator int : int () const = operator int() const "
            "[const] def\n"
            "  return\n"
            "definition made : T (T) = template <typename T> T made(T t) "
            "[template] def\n"
            "  parameter t : T = T t def\n"
            "  return\n"
            "  decl_ref t : T\n"
            "definition out : int () = int S::out() def\n"
            "  return\n"
            "definition S : void (int) = S::S(int x) def\n"
            "  parameter x : int = int x def\n"
            "  member_ref kept : int\n"
            "  decl_ref x : int\n"
            "definition later : void (T) = template <typename T> void "
            "later(T) [template] def\n"
            "  parameter : T = T def\n"
            "definition later : void (int) = template<> void later<int>(int) "
            "def\n"
            "  parameter : int = int def\n"));

    return true;
}

/*
tests_clang_definitions_bodies
  Verifies what a body does, in one list.
  Tests the following:
  - the order of the text, each thing before what it holds,
  - a call, with its function's text, and what it comes to,
  - a local variable, a return, and each member and declaration that is
    named, with the type it is declared with,
  - a constructor's call, where a variable is made with one.
*/
bool
tests_clang_definitions_bodies()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(
        reading,
        "int callee(int a, int b = 7);\n"
        "struct P {\n"
        "    int field;\n"
        "    int method(int) const;\n"
        "    static int shared();\n"
        "    P(int);\n"
        "};\n"
        "int global;\n"
        "int body(int arg, P* p) {\n"
        "    int local = callee(arg);\n"
        "    P made(local);\n"
        "    p->field = made.method(2) + global;\n"
        "    int& alias = global;\n"
        "    if (local > P::shared()) { return alias; }\n"
        "    return local;\n"
        "}\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "definition body : int (int, P *) = int body(int arg, P *p)\n"
            "  parameter arg : int = int arg\n"
            "  parameter p : P * = P *p\n"
            "  local local : int = int local = callee(arg)\n"
            "  call callee : int = int callee(int a, int b = 7)\n"
            "  decl_ref callee : int (int, int)\n"
            "  decl_ref arg : int\n"
            "  local made : P = P made(local)\n"
            "  call P : P = P(int)\n"
            "  decl_ref local : int\n"
            "  member_ref field : int\n"
            "  decl_ref p : P *\n"
            "  call method : int = int method(int) const\n"
            "  member_ref method : int (int) const\n"
            "  decl_ref made : P\n"
            "  decl_ref global : int\n"
            "  local alias : int & = int &alias = global\n"
            "  decl_ref global : int\n"
            "  decl_ref local : int\n"
            "  call shared : int = static int shared()\n"
            "  decl_ref shared : int ()\n"
            "  return\n"
            "  decl_ref alias : int &\n"
            "  return\n"
            "  decl_ref local : int\n"));

    return true;
}

/*
tests_clang_definitions_nested
  Verifies functions in functions.
  Tests the following:
  - a local class's member, a definition under the one around it, with a
    list of its own,
  - a lambda's body is part of the list around it, and its parameters are
    not the function's,
  - a parameter's default is no part of what the function does,
  - a call through a pointer, which has no function's text.
*/
bool
tests_clang_definitions_nested()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(
        reading,
        "int callee(int);\n"
        "int outer(int a, int (*go)(int in) = nullptr, int b = callee(1)) {\n"
        "    struct In { int get(int own) { return callee(own); } };\n"
        "    auto lambda = [](int x) { return callee(x); };\n"
        "    go(a);\n"
        "    return lambda(In().get(b));\n"
        "}\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::signature);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "definition outer = int outer(int a, int (*go)(int) = nullptr, "
            "int b = callee(1))\n"
            "  parameter a = int a\n"
            "  parameter go = int (*go)(int) = nullptr\n"
            "  parameter b = int b = callee(1)\n"
            "  definition get = int get(int own)\n"
            "    parameter own = int own\n"
            "    return\n"
            "    call callee = int callee(int)\n"
            "    decl_ref callee\n"
            "    decl_ref own\n"
            "  local lambda = auto lambda = [](int x) {}\n"
            "  return\n"
            "  call callee = int callee(int)\n"
            "  decl_ref callee\n"
            "  decl_ref x\n"
            "  call go\n"
            "  decl_ref go\n"
            "  decl_ref a\n"
            "  return\n"
            "  call operator() = inline constexpr int operator()(int x) const\n"
            "  decl_ref lambda\n"
            "  decl_ref operator()\n"
            "  call get = int get(int own)\n"
            "  member_ref get\n"
            "  call In = inline constexpr In() noexcept\n"
            "  decl_ref b\n"));

    return true;
}

/*
tests_clang_definitions_dependent
  Verifies names that wait for a template's arguments.
  Tests the following:
  - a member's, after a point and after an arrow, with arguments of its
    own,
  - a qualified one, and one that is looked up where the template is used.
*/
bool
tests_clang_definitions_dependent()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(
        reading,
        "void callee(int);\n"
        "template<typename T> void waits(T t, T* p) {\n"
        "    t.member(1).chained();\n"
        "    p->pointed;\n"
        "    t.template shaped<int>();\n"
        "    T::other();\n"
        "    callee(t);\n"
        "    unknown(t);\n"
        "}\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::signature);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "definition waits = template <typename T> void waits(T t, T *p)\n"
            "  parameter t = T t\n"
            "  parameter p = T *p\n"
            "  call chained\n"
            "  member_ref chained\n"
            "  call member\n"
            "  member_ref member\n"
            "  decl_ref t\n"
            "  member_ref pointed\n"
            "  decl_ref p\n"
            "  call shaped\n"
            "  member_ref shaped\n"
            "  decl_ref t\n"
            "  call other\n"
            "  decl_ref other\n"
            "  call callee\n"
            "  decl_ref callee\n"
            "  decl_ref t\n"
            "  call unknown\n"
            "  decl_ref unknown\n"
            "  decl_ref t\n"));

    return true;
}

/*
tests_clang_definitions_options
  Verifies the options where definitions are read.
  Tests the following:
  - without bodies, a definition has its parameters alone, and what it covers
    still has its body,
  - bodies are not skipped, whatever is asked, and macros and #include
    directives are never recorded,
  - without signatures, a call has none either.
*/
bool
tests_clang_definitions_options()
{
    const std::string    text =
        "#define M 1\n"
        "int f(int a) { return f(M); }\n";
    DClReading           readings[3];
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_skip_bodies = true;

    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(readings[0],
                                                 text,
                                                 options));

    options.m_signatures = false;

    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(readings[1],
                                                 text,
                                                 options));

    options.m_bodies = false;

    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(readings[2],
                                                 text,
                                                 options));
    D_TEST_REQUIRE(cl_outline(readings[0], cl_field::signature) ==
                   "definition f = int f(int a)\n"
                   "  parameter a = int a\n"
                   "  return\n"
                   "  call f = int f(int a)\n"
                   "  decl_ref f\n");
    D_TEST_REQUIRE(cl_outline(readings[1], cl_field::signature) ==
                   "definition f\n"
                   "  parameter a\n"
                   "  return\n"
                   "  call f\n"
                   "  decl_ref f\n");
    D_TEST_REQUIRE(cl_outline(readings[2], cl_field::definition) ==
                   "definition f def\n"
                   "  parameter a def\n");

    const parse::DSourceLocation& place =
        readings[2].data(cl_find(readings[2], { "f" })[0]).m_location;

    D_TEST_REQUIRE(text.substr(place.m_offset, place.m_length) ==
                   "int f(int a) { return f(M); }");

    return true;
}

/*
tests_clang_definitions_deep
  Verifies that the depth of the code is no concern of the machine's stack.
  Tests the following:
  - a sum of ten thousand terms, which the compiler nests as deep, every term
    recorded.
*/
bool
tests_clang_definitions_deep()
{
    const std::size_t terms = 10000u;
    std::string       text  = "int f(int a) { return a";
    DClReading        reading;

    D_CL_NEEDS_LIBCLANG();

    // the first is there already
    for (std::size_t at = 1u; at < terms; ++at)
    {
        text += "+a";
    }

    text += "; }\n";

    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(reading,
                                                 text));

    // its parameter has the same name
    D_TEST_REQUIRE(cl_find(reading, { "f", "a" }).size() == (terms + 1u));

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
