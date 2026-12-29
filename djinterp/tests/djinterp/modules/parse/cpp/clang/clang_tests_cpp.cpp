/*******************************************************************************
* djinterp [parse]                                           clang_tests_cpp.cpp
*
*   The cpp block: what DCppParser records of C++'s declarations, each test a
* buffer and the outline of all that it holds.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_cpp.cpp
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
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/clang_util.hpp"  // CXCursor_LastExtraDecl


NS_DJINTERP
NS_TESTING

/*
tests_clang_cpp_scopes
  Verifies namespaces, and what stands in them.
  Tests the following:
  - one named, opened twice, nested, inline and unnamed,
  - an alias, whose type is the namespace,
  - a linkage block is looked through, whether or not it has braces.
*/
bool
tests_clang_cpp_scopes()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "namespace a { namespace b { int x; } }\n"
        "namespace a { inline namespace v1 { int y; } }\n"
        "namespace { int z; }\n"
        "namespace ab = a::b;\n"
        "extern \"C\" { int c1; }\n"
        "extern \"C\" int c2(int);\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "namespace a = namespace a def\n"
            "  namespace b = namespace b def\n"
            "    variable x : int = int x def\n"
            "namespace a = namespace a def\n"
            "  namespace v1 = inline namespace v1 def\n"
            "    variable y : int = int y def\n"
            "namespace = namespace def\n"
            "  variable z : int = int z def\n"
            "namespace ab : a::b = namespace ab = a::b\n"
            "variable c1 : int = int c1 def\n"
            "function c2 : int (int) = int c2(int)\n"
            "  parameter : int = int def\n"));

    return true;
}

/*
tests_clang_cpp_records
  Verifies records, their bases and their members.
  Tests the following:
  - a declaration and its definition, each its own symbol,
  - each member's access, a bit-field and a mutable one among them,
  - a static member, defined outside its class, is static there too,
  - a base's access and whether it is virtual, given or not,
  - a final class; a union, which is a struct.
*/
bool
tests_clang_cpp_records()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "struct Later;\n"
        "struct Mixed {};\n"
        "class A {\n"
        "    int hidden;\n"
        "protected:\n"
        "    int kept;\n"
        "public:\n"
        "    int bits : 3;\n"
        "    mutable int seen = 1;\n"
        "    static int shared;\n"
        "    struct In { int deep; };\n"
        "    union Either { int i; float f; };\n"
        "};\n"
        "struct B {};\n"
        "class C final : public A, protected virtual B, private Mixed {};\n"
        "struct D : B {};\n"
        "class E : B {};\n"
        "struct Later {};\n"
        "int A::shared = 0;\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::access |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "struct Later = struct Later\n"
            "struct Mixed = struct Mixed def\n"
            "class A = class A def\n"
            "  private field hidden = int hidden def\n"
            "  protected field kept = int kept def\n"
            "  public field bits = int bits : 3 def\n"
            "  public field seen = mutable int seen = 1 [mutable] def\n"
            "  public variable shared = static int shared [static]\n"
            "  public struct In = struct In def\n"
            "    public field deep = int deep def\n"
            "  public struct Either = union Either def\n"
            "    public field i = int i def\n"
            "    public field f = float f def\n"
            "struct B = struct B def\n"
            "class C = class C final : public A, virtual protected B, "
            "private Mixed [final] def\n"
            "  public base_specifier A = public A\n"
            "  protected base_specifier B = virtual protected B\n"
            "  private base_specifier Mixed = private Mixed\n"
            "struct D = struct D : B def\n"
            "  public base_specifier B = public B\n"
            "class E = class E : B def\n"
            "  private base_specifier B = private B\n"
            "struct Later = struct Later def\n"
            "public variable shared = int shared = 0 [static] def\n"));

    return true;
}

/*
tests_clang_cpp_unnamed
  Verifies what has no name, and what is defined in a declarator.
  Tests the following:
  - an unnamed type has no name, though libclang makes it one,
  - a type is recorded once, before the variables declared with it,
  - members of an unnamed member,
  - a name that a typedef gives.
*/
bool
tests_clang_cpp_unnamed()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "struct { int in; } one, *two;\n"
        "struct O {\n"
        "    struct { int a; };\n"
        "    union { int b; float c; };\n"
        "    struct N { int d; } n;\n"
        "};\n"
        "typedef struct { int named; } T;\n"
        "enum { E1, E2 } e;\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::access |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "struct def\n"
            "  public field in def\n"
            "variable one def\n"
            "variable two def\n"
            "struct O def\n"
            "  public struct def\n"
            "    public field a def\n"
            "  public struct def\n"
            "    public field b def\n"
            "    public field c def\n"
            "  public struct N def\n"
            "    public field d def\n"
            "  public field n def\n"
            "struct T def\n"
            "  public field named def\n"
            "typedef T def\n"
            "enum def\n"
            "  enum_constant E1 def\n"
            "  enum_constant E2 def\n"
            "variable e def\n"));

    return true;
}

/*
tests_clang_cpp_functions
  Verifies functions' text and qualifiers.
  Tests the following:
  - parameters, a default among them, whose spaces are kept,
  - specifiers, and the attributes that are qualifiers,
  - a function whose declarator is wrapped around its name, and one
    whose return type follows it,
  - a parameter of a pointer's own type is not the function's.
*/
bool
tests_clang_cpp_functions()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "void plain(int a, const char* b = \"x  y\", ...);\n"
        "static inline int both(int) { return 1; }\n"
        "extern int out(int);\n"
        "constexpr int fixed(int) { return 2; }\n"
        "[[noreturn]] void ends(int);\n"
        "[[deprecated(\"why\")]] int old(int);\n"
        "int (*pointer(int a))(char b);\n"
        "auto trailing(int a) -> int (*)(const char* b);\n"
        "int&& moved(int& l, int&& r);\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "function plain = void plain(int a, const char *b = \"x  y\", "
            "...)\n"
            "  parameter a = int a def\n"
            "  parameter b = const char *b = \"x  y\" def\n"
            "function both = static inline int both(int) [static inline] def\n"
            "  parameter = int def\n"
            "function out = extern int out(int) [extern]\n"
            "  parameter = int def\n"
            "function fixed = constexpr int fixed(int) [constexpr] def\n"
            "  parameter = int def\n"
            "function ends = void ends(int) [noreturn]\n"
            "  parameter = int def\n"
            "function old = int old(int) [deprecated]\n"
            "  parameter = int def\n"
            "function pointer = int (*pointer(int a))(char)\n"
            "  parameter a = int a def\n"
            "function trailing = auto trailing(int a) -> int (*)(const char "
            "*)\n"
            "  parameter a = int a def\n"
            "function moved = int &&moved(int &l, int &&r)\n"
            "  parameter l = int &l [&] def\n"
            "  parameter r = int &&r [&&] def\n"));

    return true;
}

/*
tests_clang_cpp_members
  Verifies member functions' text and qualifiers.
  Tests the following:
  - cv- and ref-qualifiers, and those of a function that returns a
    pointer to one, which are its own,
  - virtual, by the word and by what is overridden; pure, override and
    final,
  - defaulted and deleted, which are definitions,
  - operators' and conversions' names,
  - static, where the class says so and the definition cannot.
*/
bool
tests_clang_cpp_members()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "struct S {\n"
        "    explicit S(int);\n"
        "    S(const S&) = delete;\n"
        "    S& operator=(const S&) & = default;\n"
        "    virtual ~S();\n"
        "    virtual int pure(int) const volatile & = 0;\n"
        "    virtual void over() &&;\n"
        "    static int shared(int);\n"
        "    void (*taken(int) const)(int);\n"
        "    operator bool() const;\n"
        "    operator const char*();\n"
        "    int operator()(int) const;\n"
        "    bool operator<(int) const;\n"
        "    int operator[](int);\n"
        "};\n"
        "struct D : S {\n"
        "    void over() && final;\n"
        "    int pure(int) const volatile & override;\n"
        "    ~D() override;\n"
        "};\n"
        "int S::shared(int) { return 0; }\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "struct S = struct S def\n"
            "  constructor S = explicit S(int) [explicit]\n"
            "    parameter = int def\n"
            "  constructor S = S(const S &) = delete [deleted] def\n"
            "    parameter = const S & [&] def\n"
            "  method operator= = S &operator=(const S &) & = default [& "
            "defaulted] def\n"
            "    parameter = const S & [&] def\n"
            "  destructor ~S = virtual ~S() [virtual]\n"
            "  method pure = virtual int pure(int) const volatile & = 0 "
            "[const volatile & virtual pure]\n"
            "    parameter = int def\n"
            "  method over = virtual void over() && [&& virtual]\n"
            "  method shared = static int shared(int) [static]\n"
            "    parameter = int def\n"
            "  method taken = void (*taken(int) const)(int) [const]\n"
            "    parameter = int def\n"
            "  method operator bool = operator bool() const [const]\n"
            "  method operator const char * = operator const char *()\n"
            "  method operator() = int operator()(int) const [const]\n"
            "    parameter = int def\n"
            "  method operator< = bool operator<(int) const [const]\n"
            "    parameter = int def\n"
            "  method operator[] = int operator[](int)\n"
            "    parameter = int def\n"
            "struct D = struct D : S def\n"
            "  base_specifier S = public S\n"
            "  method over = void over() && final [&& virtual final]\n"
            "  method pure = int pure(int) const volatile & override [const "
            "volatile & virtual override]\n"
            "    parameter = int def\n"
            "  destructor ~D = ~D() override [virtual override]\n"
            "method shared = int S::shared(int) [static] def\n"
            "  parameter = int def\n"));

    return true;
}

/*
tests_clang_cpp_noexcept
  Verifies which functions are noexcept, from C++17.
  Tests the following:
  - one without a condition, one whose condition holds, and throw(),
  - one whose condition does not hold,
  - one that waits for a template's arguments,
  - a destructor's and a defaulted function's, only where it is written,
    whatever the rest of the file has the compiler work out.
*/
bool
tests_clang_cpp_noexcept()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "void none();\n"
        "void all() noexcept;\n"
        "void yes() noexcept(sizeof(int) > 1);\n"
        "void no() noexcept(sizeof(int) < 1);\n"
        "void never() noexcept(false);\n"
        "void old() throw();\n"
        "template<typename T> void maybe(T) noexcept(noexcept(T()));\n"
        "struct S {\n"
        "    S() = default;\n"
        "    S(const S&) noexcept = default;\n"
        "    ~S();\n"
        "};\n"
        "struct D { ~D() noexcept; };\n"
        "void use() { S s; S t(s); static_assert(noexcept(S())); }\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::qualifiers);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "function none\n"
            "function all [noexcept]\n"
            "function yes [noexcept]\n"
            "function no\n"
            "function never\n"
            "function old [noexcept]\n"
            "function maybe [noexcept template]\n"
            "  template_param T\n"
            "  parameter\n"
            "struct S\n"
            "  constructor S [defaulted]\n"
            "  constructor S [noexcept defaulted]\n"
            "    parameter [&]\n"
            "  destructor ~S\n"
            "struct D\n"
            "  destructor ~D [noexcept]\n"
            "function use\n"
            "  variable s\n"
            "  variable t\n"
            "  static_assert\n"));

    return true;
}

/*
tests_clang_cpp_variables
  Verifies variables, their types, their text and their qualifiers.
  Tests the following:
  - static, extern, inline and constexpr, and an inline in a comment, which
    is none,
  - const at the top of a type, and not under a pointer; an array's, which
    is its elements',
  - references, a pointer to a function, and one per thread,
  - a declaration, and a definition.
*/
bool
tests_clang_cpp_variables()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "int plain;\n"
        "extern int outside;\n"
        "static int inside = 1;\n"
        "inline int shared = 2;\n"
        "inline constexpr int fixed = 3;\n"
        "/* inline */ int not_inline = 4;\n"
        "const int* pointer = nullptr;\n"
        "int* const fast = nullptr;\n"
        "const volatile int table[2][2] = {};\n"
        "int& left = plain;\n"
        "int&& right = 5;\n"
        "int (*call)(int, const char*);\n"
        "thread_local int each;\n"
        "[[deprecated]] int old;\n"
        "struct K {\n"
        "    static const int in = 6;\n"
        "    static inline int here = 7;\n"
        "};\n"
        "const int K::in;\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "variable plain : int = int plain def\n"
            "variable outside : int = extern int outside [extern]\n"
            "variable inside : int = static int inside = 1 [static] def\n"
            "variable shared : int = inline int shared = 2 [inline] def\n"
            "variable fixed : const int = inline constexpr int fixed = 3 "
            "[const inline constexpr] def\n"
            "variable not_inline : int = int not_inline = 4 def\n"
            "variable pointer : const int * = const int *pointer = nullptr "
            "def\n"
            "variable fast : int *const = int *const fast = nullptr [const] "
            "def\n"
            "variable table : const volatile int[2][2] = const volatile int "
            "table[2][2] = {} def\n"
            "variable left : int & = int &left = plain [&] def\n"
            "variable right : int && = int &&right = 5 [&&] def\n"
            "variable call : int (*)(int, const char *) = int (*call)(int, "
            "const char *) def\n"
            "variable each : int = thread_local int each def\n"
            "variable old : int = int old [deprecated] def\n"
            "struct K : K = struct K def\n"
            "  variable in : const int = static const int in = 6 [const "
            "static]\n"
            "  variable here : int = inline static int here = 7 [static "
            "inline] def\n"
            "variable in : const int = const int in [const static] def\n"));

    return true;
}

/*
tests_clang_cpp_bindings
  Verifies structured bindings.
  Tests the following:
  - the variable, named by the list, and under it each name it binds, at
    namespace scope and in a function alike,
  - the type and the const of each name.
*/
bool
tests_clang_cpp_bindings()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "struct P { int a; const char b; };\n"
        "P make();\n"
        "auto [first, second] = make();\n"
        "void f() { const auto& [x, y] = make(); }\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "struct P : P = struct P def\n"
            "  field a : int = int a def\n"
            "  field b : const char = const char b [const] def\n"
            "function make : P () = P make()\n"
            "variable [first, second] : P = auto [first, second] = make() def\n"
            "  variable first : int = first def\n"
            "  variable second : const char = second [const] def\n"
            "function f : void () = void f() def\n"
            "  variable [x, y] : const P & = const auto &[x, y] = make() [&] "
            "def\n"
            "    variable x : const int = x [const] def\n"
            "    variable y : const char = y [const] def\n"));

    return true;
}

/*
tests_clang_cpp_enums
  Verifies enumerations and their values.
  Tests the following:
  - a value written, counted, negative and past the signed range,
  - a type underneath, given or not; one only declared,
  - in a template, where a value may wait, the text alone.
*/
bool
tests_clang_cpp_enums()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "enum Plain { red, green = 5, blue };\n"
        "enum class Scoped : unsigned char { low = 200, high };\n"
        "enum struct Wide : unsigned long long {\n"
        "    most = 18446744073709551615ull\n"
        "};\n"
        "enum Signed : short { less = -3 };\n"
        "enum class Later : int;\n"
        "template<int N> struct T { enum In { given = N, next }; };\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "enum Plain : Plain = enum Plain def\n"
            "  enum_constant red : Plain = red = 0 def\n"
            "  enum_constant green : Plain = green = 5 def\n"
            "  enum_constant blue : Plain = blue = 6 def\n"
            "enum Scoped : Scoped = enum class Scoped : unsigned char def\n"
            "  enum_constant low : Scoped = low = 200 def\n"
            "  enum_constant high : Scoped = high = 201 def\n"
            "enum Wide : Wide = enum struct Wide : unsigned long long def\n"
            "  enum_constant most : Wide = most = 18446744073709551615 def\n"
            "enum Signed : Signed = enum Signed : short def\n"
            "  enum_constant less : Signed = less = -3 def\n"
            "enum Later : Later = enum class Later : int\n"
            "struct T : T<N> = template <int N> struct T def\n"
            "  template_param N : int = int N def\n"
            "  enum In : T::In = enum In def\n"
            "    enum_constant given : T::In = given = N def\n"
            "    enum_constant next : T::In = next def\n"));

    return true;
}

/*
tests_clang_cpp_aliases
  Verifies aliases, using declarations and friends.
  Tests the following:
  - a typedef's and an alias's type, the type it names,
  - what a using directive and a using declaration name, inherited
    constructors among them,
  - a friend's own name, whether it is a type or a function, which is
    recorded under it.
*/
bool
tests_clang_cpp_aliases()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "typedef unsigned long Long;\n"
        "typedef int (*Call)(int);\n"
        "using Same = Long;\n"
        "template<typename T> struct S { typedef T Type; };\n"
        "template<typename T> using Of = S<T>;\n"
        "namespace n {\n"
        "void f();\n"
        "struct X { X(int); void m(); struct In {}; };\n"
        "}\n"
        "using namespace n;\n"
        "using n::f;\n"
        "struct Y : n::X { using n::X::X; using X::m; };\n"
        "struct F {\n"
        "    friend class G;\n"
        "    friend void h(int);\n"
        "    friend n::X::In;\n"
        "    friend S<int>;\n"
        "};\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "typedef Long : unsigned long = typedef unsigned long Long def\n"
            "typedef Call : int (*)(int) = typedef int (*Call)(int) def\n"
            "type_alias Same : Long = using Same = Long def\n"
            "struct S : S<T> = template <typename T> struct S def\n"
            "  template_param T : T = typename T def\n"
            "  typedef Type : T = typedef T Type def\n"
            "type_alias Of : S<T> = template <typename T> using Of = S<T> def\n"
            "  template_param T : T = typename T def\n"
            "namespace n = namespace n def\n"
            "  function f : void () = void f()\n"
            "  struct X : n::X = struct X def\n"
            "    constructor X : void (int) = X(int)\n"
            "      parameter : int = int def\n"
            "    method m : void () = void m()\n"
            "    struct In : n::X::In = struct In def\n"
            "using_directive n = using namespace n\n"
            "using_declaration f = using n::f\n"
            "struct Y : Y = struct Y : n::X def\n"
            "  base_specifier X : n::X = public n::X\n"
            "  using_declaration X = using n::X::X\n"
            "  using_declaration m = using X::m\n"
            "struct F : F = struct F def\n"
            "  friend G : G = friend class G\n"
            "  friend h : void (int) = friend void h(int)\n"
            "    function h : void (int) = void h(int)\n"
            "      parameter : int = int def\n"
            "  friend In : n::X::In = friend n::X::In\n"
            "  friend S : S<int> = friend S<int>\n"));

    return true;
}

/*
tests_clang_cpp_templates
  Verifies templates, and what is made of them.
  Tests the following:
  - parameters of each sort, a default, a pack and an unnamed one,
  - a partial and a full specialization, and an explicit instantiation,
    declared and defined,
  - members defined outside the template, under its head,
  - what a use makes of a template is not recorded.
*/
bool
tests_clang_cpp_templates()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "template<typename T, int N = 3> struct S {\n"
        "    T a[N];\n"
        "    S(T);\n"
        "    ~S();\n"
        "    void out();\n"
        "    static int s;\n"
        "    template<typename U> U in(U);\n"
        "};\n"
        "template<typename T> struct S<T*, 1> {};\n"
        "template<> struct S<int, 2> { int only; };\n"
        "template struct S<char, 1>;\n"
        "extern template struct S<long, 1>;\n"
        "template<typename T, int N> void S<T, N>::out() {}\n"
        "template<typename T, int N> S<T, N>::S(T) {}\n"
        "template<typename T, int N> int S<T, N>::s = 0;\n"
        "template<typename T> constexpr T add(T a, T b) { return a; }\n"
        "template<> int add<int>(int a, int b) { return a; }\n"
        "template<typename A, typename... R> void pack(A, R&&... rest);\n"
        "template<template<typename> class TT, class> struct Outer {};\n"
        "template<typename T> constexpr T pi = T(3);\n"
        "template<typename T> constexpr T* pi<T*> = nullptr;\n"
        "template<> constexpr int pi<int> = 4;\n"
        "struct Conv { template<typename U> operator U() const; };\n"
        "long used = pi<int> + pi<long> + add(1L, 2L) + S<long, 1>::s;\n"
        "int* also = pi<int*>;\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "struct S : S<T, N> = template <typename T, int N = 3> struct S "
            "[template] def\n"
            "  template_param T : T = typename T def\n"
            "  template_param N : int = int N = 3 def\n"
            "  field a : T[N] = T a[N] def\n"
            "  constructor S : void (T) = S(T)\n"
            "    parameter : T = T def\n"
            "  destructor ~S : void () = ~S()\n"
            "  method out : void () = void out()\n"
            "  variable s : int = static int s [static]\n"
            "  method in : U (U) = template <typename U> U in(U) [template]\n"
            "    template_param U : U = typename U def\n"
            "    parameter : U = U def\n"
            "struct S : S<T *, 1> = template <typename T> struct S<T *, 1> "
            "[template] def\n"
            "  template_param T : T = typename T def\n"
            "struct S : S<int, 2> = template<> struct S<int, 2> def\n"
            "  field only : int = int only def\n"
            "struct S : S<char, 1> = template struct S<char, 1> def\n"
            "struct S : S<long, 1> = extern template struct S<long, 1>\n"
            "method out : void () = template <typename T, int N> void S<T, "
            "N>::out() def\n"
            "  template_param T : T = typename T def\n"
            "  template_param N : int = int N def\n"
            "constructor S : void (T) = template <typename T, int N> S<T, "
            "N>::S(T) def\n"
            "  template_param T : T = typename T def\n"
            "  template_param N : int = int N def\n"
            "  parameter : T = T def\n"
            "variable s : int = int s = 0 [static] def\n"
            "  template_param T : T = typename T def\n"
            "  template_param N : int = int N def\n"
            "function add : T (T, T) = template <typename T> constexpr T "
            "add(T a, T b) [constexpr template] def\n"
            "  template_param T : T = typename T def\n"
            "  parameter a : T = T a def\n"
            "  parameter b : T = T b def\n"
            "function add : int (int, int) = template<> int add<int>(int a, "
            "int b) def\n"
            "  parameter a : int = int a def\n"
            "  parameter b : int = int b def\n"
            "function pack : void (A, R &&...) = template <typename A, "
            "typename ...R> void pack(A, R &&...rest) [template]\n"
            "  template_param A : A = typename A def\n"
            "  template_param R : R = typename ...R def\n"
            "  parameter : A = A def\n"
            "  parameter rest : R &&... = R &&...rest def\n"
            "struct Outer : Outer<TT, class> = template <template <typename> "
            "class TT, class> struct Outer [template] def\n"
            "  template_param TT = template <typename> class TT def\n"
            "    template_param = typename def\n"
            "  template_param = class def\n"
            "variable pi = template <typename T> constexpr T pi = T(3) "
            "[constexpr template] def\n"
            "variable pi : T *const = template<typename T> constexpr T "
            "*pi<T*> = nullptr [const constexpr template] def\n"
            "variable pi : const int = template<> constexpr int pi<int> = 4 "
            "[const constexpr] def\n"
            "struct Conv : Conv = struct Conv def\n"
            "  method operator U : U () const = template <typename U> "
            "operator U() const [const template]\n"
            "    template_param U : U = typename U def\n"
            "variable used : long = long used = pi<int> + pi<long> + add(1L, "
            "2L) + S<long, 1>::s def\n"
            "variable also : int * = int *also = pi<int *> def\n"));

    return true;
}

/*
tests_clang_cpp_cpp20
  Verifies C++20's declarations.
  Tests the following:
  - consteval, constinit and a condition on explicit,
  - a deduction guide, which defines nothing,
  - a using enum declaration, and a static assertion.
*/
bool
tests_clang_cpp_cpp20()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "template<typename T> struct D { D(T); };\n"
        "template<typename T> D(T) -> D<T>;\n"
        "explicit D(int) -> D<long>;\n"
        "consteval int now(int) { return 1; }\n"
        "constinit int early = 2;\n"
        "namespace n { enum class E { a, b }; }\n"
        "using enum n::E;\n"
        "static_assert(sizeof(int) == 4, \"int\");\n"
        "struct X {\n"
        "    explicit(sizeof(int) == 4) X(int);\n"
        "    explicit(false) X(char);\n"
        "};\n",
        cl_level("c++20")));

    const std::string outline = cl_outline(
        reading,
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "struct D = template <typename T> struct D [template] def\n"
            "  template_param T = typename T def\n"
            "  constructor D = D(T)\n"
            "    parameter = T def\n"
            "function <deduction guide for D> = template <typename T> D(T) "
            "-> D<T> [template]\n"
            "  template_param T = typename T def\n"
            "  parameter = T def\n"
            "function <deduction guide for D> = explicit D(int) -> D<long> "
            "[explicit]\n"
            "  parameter = int def\n"
            "function now = consteval int now(int) [consteval] def\n"
            "  parameter = int def\n"
            "variable early = constinit int early = 2 [constinit] def\n"
            "namespace n = namespace n def\n"
            "  enum E = enum class E : int def\n"
            "    enum_constant a = a = 0 def\n"
            "    enum_constant b = b = 1 def\n"
            "using_declaration E = using enum n::E\n"
            "static_assert = static_assert(sizeof(int) == 4, \"int\") def\n"
            "struct X = struct X def\n"
            "  constructor X = explicit(sizeof(int) == 4) X(int) [explicit]\n"
            "    parameter = int def\n"
            "  constructor X = explicit(false) X(char)\n"
            "    parameter = char def\n"));

    return true;
}

/*
tests_clang_cpp_locals
  Verifies what a function's body declares.
  Tests the following:
  - variables in each statement that may declare one,
  - a type and its members' own variables; a function; an enumeration,
  - a lambda's are an expression's, and are left out.
*/
bool
tests_clang_cpp_locals()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "int outer(int a, int (*f)(int given)) {\n"
        "    static int kept = 0;\n"
        "    struct In { int x; int get() { int deep = 1; return deep; } };\n"
        "    for (int i = 0; i < a; ++i) { int each = i; }\n"
        "    if (int n = a) { auto l = [](int p) { int q = p; }; }\n"
        "    try { int tried; } catch (int caught) { int late; }\n"
        "    extern int elsewhere;\n"
        "    int again(int);\n"
        "    enum { one };\n"
        "    return kept;\n"
        "}\n"));

    const std::string outline = cl_outline(
        reading,
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);

    D_TEST_REQUIRE_TEXT(
        d_test_text_cstr(outline.c_str()),
        d_test_text_cstr(
            "function outer = int outer(int a, int (*f)(int)) def\n"
            "  parameter a = int a def\n"
            "  parameter f = int (*f)(int) def\n"
            "  variable kept = static int kept = 0 [static] def\n"
            "  struct In = struct In def\n"
            "    field x = int x def\n"
            "    method get = int get() def\n"
            "      variable deep = int deep = 1 def\n"
            "  variable i = int i = 0 def\n"
            "  variable each = int each = i def\n"
            "  variable n = int n = a def\n"
            "  variable l = auto l = [](int p) {} def\n"
            "  variable tried = int tried def\n"
            "  variable caught = int caught def\n"
            "  variable late = int late def\n"
            "  variable elsewhere = extern int elsewhere [extern]\n"
            "  function again = int again(int)\n"
            "    parameter = int def\n"
            "  enum = enum def\n"
            "    enum_constant one = one = 0 def\n"));

    return true;
}

// CL_CONCEPT_PARAMETERS
//   constant: whether libclang gives a concept's template parameters, as every
// LLVM does that has a kind of cursor for a concept; LLVM 14 does neither.
#if (D_INTERNAL_PARSE_LIBCLANG == 1)
static D_CONSTEXPR_VAR bool CL_CONCEPT_PARAMETERS =
    (static_cast<int>(CXCursor_LastExtraDecl) >
     static_cast<int>(CXCursor_FriendDecl));
#else
static D_CONSTEXPR_VAR bool CL_CONCEPT_PARAMETERS = false;
#endif

/*
tests_clang_cpp_concepts
  Verifies a concept, and what it constrains.
  Tests the following:
  - a concept, which has no type and is defined wherever it is declared,
  - its parameters, but from LLVM 14,
  - a function whose parameter the concept constrains.
*/
bool
tests_clang_cpp_concepts()
{
    const std::string parameters = (CL_CONCEPT_PARAMETERS)
        ? ("  template_param T : T = typename T def\n"
           "  template_param N : int = int N def\n")
        : "";
    DClReading        reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "template<typename T, int N> concept Big = sizeof(T) > N;\n"
        "template<Big<4> T> void constrained(T);\n",
        cl_level("c++20")));

    const std::string outline = cl_outline(
        reading,
        cl_field::type |
        cl_field::signature |
        cl_field::qualifiers |
        cl_field::definition);
    const std::string wanted  =
        "concept Big = template <typename T, int N> concept Big = "
        "sizeof(T) > N [template] def\n" +
        parameters +
        "function constrained : void (T) = template <Big<4> T> void "
        "constrained(T) [template]\n"
        "  template_param T : T = Big<4> T def\n"
        "  parameter : T = T def\n";

    D_TEST_REQUIRE_TEXT(d_test_text_cstr(outline.c_str()),
                        d_test_text_cstr(wanted.c_str()));

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
