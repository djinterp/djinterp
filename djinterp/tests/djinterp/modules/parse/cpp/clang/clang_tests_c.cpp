/*******************************************************************************
* djinterp [parse]                                             clang_tests_c.cpp
*
*   The c block: what DCParser records of C's declarations and macros, each test
* a buffer and the outline of all that it holds.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_c.cpp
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
tests_clang_c_records
  Verifies structs, unions and enumerations.
  Tests the following:
  - a tag and a typedef of it; a union, of a kind of its own,
  - bit-fields, unnamed members and a flexible array,
  - a value written and counted.
*/
bool
tests_clang_c_records()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCParser>(
        reading,
        "struct Later;\n"
        "typedef struct Tag {\n"
        "    int a : 3;\n"
        "    struct { int in; };\n"
        "    int data[];\n"
        "} Tag;\n"
        "union U { int i; float f; };\n"
        "struct Has { union In { int one; } u; enum Inner { x } e; };\n"
        "enum Counted { first, fifth = 5, sixth };\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "struct Later : struct Later = struct Later\n"
            "struct Tag : struct Tag = struct Tag def\n"
            "  field a : int = int a : 3 def\n"
            "  struct = struct def\n"
            "    field in : int = int in def\n"
            "  field data : int[] = int data[] def\n"
            "typedef Tag : struct Tag = typedef struct Tag Tag def\n"
            "union U : union U = union U def\n"
            "  field i : int = int i def\n"
            "  field f : float = float f def\n"
            "struct Has : struct Has = struct Has def\n"
            "  union In : union In = union In def\n"
            "    field one : int = int one def\n"
            "  field u : union In = union In u def\n"
            "  enum Inner : enum Inner = enum Inner def\n"
            "    enum_constant x : int = x = 0 def\n"
            "  field e : enum Inner = enum Inner e def\n"
            "enum Counted : enum Counted = enum Counted def\n"
            "  enum_constant first : int = first = 0 def\n"
            "  enum_constant fifth : int = fifth = 5 def\n"
            "  enum_constant sixth : int = sixth = 6 def\n"));

    return true;
}

/*
tests_clang_c_functions
  Verifies functions.
  Tests the following:
  - static, inline and extern, and what does not return,
  - parameters, a pointer to a function's own ones left out,
  - a function without a prototype is one,
  - a static assertion is none of C's kinds.
*/
bool
tests_clang_c_functions()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCParser>(
        reading,
        "static inline int both(int a) { return a; }\n"
        "extern int out(const char* text, ...);\n"
        "_Noreturn void ends(int);\n"
        "__attribute__((noreturn)) void stops(int);\n"
        "__attribute__((deprecated)) int old(int);\n"
        "int takes(int (*call)(int inner), int count);\n"
        "int defined(int a) { static int kept; int local = a; return a; }\n"
        "_Static_assert(sizeof(int) == 4, \"int\");\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "function both : int (int) = static inline int both(int a) "
            "[static inline] def\n"
            "  parameter a : int = int a def\n"
            "function out : int (const char *, ...) = extern int out(const "
            "char *text, ...) [extern]\n"
            "  parameter text : const char * = const char *text def\n"
            "function ends : void (int) = _Noreturn void ends(int) [noreturn]\n"
            "  parameter : int = int def\n"
            "function stops : void (int) __attribute__((noreturn)) = void "
            "stops(int) [noreturn]\n"
            "  parameter : int = int def\n"
            "function old : int (int) = int old(int) [deprecated]\n"
            "  parameter : int = int def\n"
            "function takes : int (int (*)(int), int) = int takes(int "
            "(*call)(int), int count)\n"
            "  parameter call : int (*)(int) = int (*call)(int) def\n"
            "  parameter count : int = int count def\n"
            "function defined : int (int) = int defined(int a) def\n"
            "  parameter a : int = int a def\n"
            "  variable kept : int = static int kept [static] def\n"
            "  variable local : int = int local = a def\n"));

    return true;
}

/*
tests_clang_c_variables
  Verifies variables, and C's own qualifiers.
  Tests the following:
  - const, volatile, restrict and _Atomic,
  - a tentative definition, which defines nothing yet,
  - a type that a typedef makes const.
*/
bool
tests_clang_c_variables()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCParser>(
        reading,
        "int tentative;\n"
        "int defined = 1;\n"
        "extern int outside;\n"
        "static int inside = 2;\n"
        "_Atomic int counted = 0;\n"
        "int* restrict alone = 0;\n"
        "const volatile int table[3] = { 1, 2, 3 };\n"
        "typedef const int Fixed;\n"
        "Fixed fixed = 3;\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "variable tentative : int = int tentative\n"
            "variable defined : int = int defined = 1 def\n"
            "variable outside : int = extern int outside [extern]\n"
            "variable inside : int = static int inside = 2 [static] def\n"
            "variable counted : _Atomic(int) = _Atomic(int) counted = 0 "
            "[atomic] def\n"
            "variable alone : int *restrict = int *restrict alone = 0 "
            "[restrict] def\n"
            "variable table : const volatile int[3] = const volatile int "
            "table[3] = {1, 2, 3} def\n"
            "typedef Fixed : const int = typedef const int Fixed def\n"
            "variable fixed : Fixed = Fixed fixed = 3 [const] def\n"));

    return true;
}

/*
tests_clang_c_macros
  Verifies macros' text.
  Tests the following:
  - with and without parameters, and with nothing after the name,
  - a definition over several lines, joined, a string kept as it is,
  - one defined again,
  - each before the declarations, wherever it stands.
*/
bool
tests_clang_c_macros()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCParser>(
        reading,
        "#define OBJECT 1\n"
        "#define CALL(x, y) \\\n"
        "    ((x) + \\\n"
        "     (y))\n"
        "int between;\n"
        "#define EMPTY\n"
        "#define TEXT \"a  b\"   /* after */\n"
        "#undef OBJECT\n"
        "#define OBJECT 2\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::signature |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "macro OBJECT = OBJECT 1 def\n"
            "macro CALL = CALL(x, y) ((x) + (y)) def\n"
            "macro EMPTY = EMPTY def\n"
            "macro TEXT = TEXT \"a  b\" def\n"
            "macro OBJECT = OBJECT 2 def\n"
            "variable between = int between\n"));

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
