/*******************************************************************************
* djinterp [parse]                                      clang_tests_identity.cpp
*
*   The identity block: the stable id a symbol has, and the one its m_target
* leads to.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_identity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "./clang_tests.hpp"  // the front ends, cl_read, cl_find

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// std
#include <cstddef>  // std::size_t
#include <set>      // std::set
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/cross_ref.hpp"  // DCrossRef


NS_DJINTERP
NS_TESTING

// cl_id
//   function: the identity of the _nth node that _path finds; 0 where there are
// not so many.
static
re_std::uint64_t
cl_id(
    const DClReading&               _reading,
    const std::vector<std::string>& _path,
    std::size_t                     _nth = 0u
)
{
    const std::vector<DNodeId> found = cl_find(_reading,
                                               _path);

    return (_nth < found.size())
        ? _reading.m_context.symbols()[found[_nth]].stable_id
        : 0u;
}

// cl_target
//   function: what the _nth node that _path finds refers to; 0 where there are
// not so many.
static
re_std::uint64_t
cl_target(
    const DClReading&               _reading,
    const std::vector<std::string>& _path,
    std::size_t                     _nth = 0u
)
{
    const std::vector<DNodeId> found = cl_find(_reading,
                                               _path);

    return (_nth < found.size()) ? _reading.data(found[_nth]).m_target
                                 : 0u;
}

/*
tests_clang_identity_stable
  Verifies that an entity's symbols share an identity.
  Tests the following:
  - a function, a class, a member function and a variable, declared and
    defined; an overload apart,
  - one file read twice gives the same identities, node by node,
  - two files that declare a function give it one identity, and a function that
    is each file's own two.
*/
bool
tests_clang_identity_stable()
{
    const std::string    text =
        "int f(int); int f(int a) { return a; } int f(char);\n"
        "struct S; struct S { int m; void g(); }; void S::g() {}\n"
        "extern int v; int v = 1;\n"
        "static int own();\n";
    DClReading           first;
    DClReading           again;
    DClReading           other;
    parse::DClangOptions elsewhere;

    D_CL_NEEDS_LIBCLANG();

    elsewhere.m_filename = "other.cpp";

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(first,
                                              text));
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(again,
                                              text));
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(other,
                                              "int f(int); static int own();",
                                              elsewhere));

    // declared, defined, and the overload
    D_TEST_REQUIRE(cl_id(first, { "f" }, 0u) != 0u);
    D_TEST_REQUIRE(cl_id(first, { "f" }, 0u) == cl_id(first, { "f" }, 1u));
    D_TEST_REQUIRE(cl_id(first, { "f" }, 0u) != cl_id(first, { "f" }, 2u));
    D_TEST_REQUIRE(cl_id(first, { "f" }, 2u) != 0u);
    D_TEST_REQUIRE( (cl_id(first, { "S" }, 0u) != 0u) &&
                    (cl_id(first, { "S" }, 0u) == cl_id(first, { "S" }, 1u)) );
    D_TEST_REQUIRE( (cl_id(first, { "g" }) != 0u) &&
                    (cl_id(first, { "g" }) == cl_id(first, { "S", "g" })) );
    D_TEST_REQUIRE( (cl_id(first, { "v" }, 0u) != 0u) &&
                    (cl_id(first, { "v" }, 0u) == cl_id(first, { "v" }, 1u)) );

    const parse::DSymbolTree& one = first.m_context.symbols();
    const parse::DSymbolTree& two = again.m_context.symbols();

    D_TEST_REQUIRE(one.size() == two.size());

    // the same file, node by node
    for (DNodeId node = 0u; node < one.size(); ++node)
    {
        D_TEST_REQUIRE(one[node].stable_id == two[node].stable_id);
    }

    D_TEST_REQUIRE(cl_id(other, { "f" }) == cl_id(first, { "f" }));
    D_TEST_REQUIRE( (cl_id(other, { "own" }) != 0u) &&
                    (cl_id(other, { "own" }) != cl_id(first, { "own" })) );

    return true;
}

/*
tests_clang_identity_distinct
  Verifies that two entities have two identities.
  Tests the following:
  - what has no name across files: static assertions, friends, unnamed
    parameters, types and enumerations, includes of one file, and a macro
    defined again,
  - what a body does, where it does one thing twice.
*/
bool
tests_clang_identity_distinct()
{
    const std::string    text =
        "#include \"a.hpp\"\n"
        "#include \"a.hpp\"\n"
        "#define M 1\n"
        "#undef M\n"
        "#define M 2\n"
        "static_assert(true, \"\"); static_assert(true, \"\");\n"
        "struct { int a; } x; struct { int a; } y;\n"
        "enum { E }; enum { F };\n"
        "struct S { friend struct T; friend struct U; };\n"
        "void f(int, int); void f(int, char, int);\n"
        "template<typename, typename> struct V;\n"
        "namespace n {} using namespace n; using namespace n;\n"
        "int g(int a) { return g(a) + g(a); }\n";
    DClReading           declared;
    DClReading           defined;
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_files.push_back({ "a.hpp", "#define A 1\n#undef A\n" });

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(declared,
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(defined,
                                                 text,
                                                 options));

    // both trees
    for (const DClReading* const reading : { &declared, &defined })
    {
        const parse::DSymbolTree&  tree = reading->m_context.symbols();
        std::set<re_std::uint64_t> seen;

        D_TEST_REQUIRE(tree.size() > 5u);

        // a header read twice is one file, whose macro is one entity
        for (DNodeId node = 0u; node < tree.size(); ++node)
        {
            D_TEST_REQUIRE( (reading->name(node) == "A") ||
                            (seen.insert(tree[node].stable_id).second) );
        }
    }

    return true;
}

/*
tests_clang_identity_targets
  Verifies what a symbol that names another leads to.
  Tests the following:
  - a base, a using directive, a namespace's alias, a using declaration and a
    friend lead to what they name,
  - a using declaration of overloads leads to none of them,
  - a call, a member's name and a variable's lead to their declarations,
  - what names nothing leads nowhere.
*/
bool
tests_clang_identity_targets()
{
    const std::string text =
        "namespace n { void one(); void two(); void two(int); }\n"
        "namespace m = n; using namespace n;\n"
        "using n::one; using n::two;\n"
        "struct B { int kept; void done(); };\n"
        "struct D : B { friend struct B; friend void n::one(); };\n"
        "int v;\n"
        "void f(B b) { b.kept = v; b.done(); one(); return; }\n";
    DClReading        declared;
    DClReading        defined;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(declared,
                                              text));
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(defined,
                                                 text));

    const re_std::uint64_t n   = cl_id(declared, { "n" });
    const re_std::uint64_t one = cl_id(declared, { "n", "one" });
    const re_std::uint64_t b   = cl_id(declared, { "B" });

    D_TEST_REQUIRE( (n != 0u)    &&
                    (one != 0u)  &&
                    (b != 0u) );

    // the alias, then the directive, which is found by the same name
    D_TEST_REQUIRE(cl_target(declared, { "m" }) == n);
    D_TEST_REQUIRE(cl_target(declared, { "n" }, 1u) == n);
    D_TEST_REQUIRE(cl_target(declared, { "one" }) == one);
    D_TEST_REQUIRE(cl_find(declared, { "two" }).size() == 1u);
    D_TEST_REQUIRE(cl_target(declared, { "two" }) == 0u);

    // the base, then the friend
    D_TEST_REQUIRE(cl_target(declared, { "D", "B" }, 0u) == b);
    D_TEST_REQUIRE(cl_target(declared, { "D", "B" }, 1u) == b);
    D_TEST_REQUIRE(cl_target(declared, { "D", "one" }) == one);

    // the member's name; the call, and the member it calls; the function's
    D_TEST_REQUIRE(cl_target(defined, { "f", "kept" }) ==
                   cl_id(declared, { "B", "kept" }));
    D_TEST_REQUIRE(cl_target(defined, { "f", "done" }, 0u) ==
                   cl_id(declared, { "B", "done" }));
    D_TEST_REQUIRE(cl_target(defined, { "f", "done" }, 1u) ==
                   cl_id(declared, { "B", "done" }));
    D_TEST_REQUIRE(cl_target(defined, { "f", "one" }) == one);
    D_TEST_REQUIRE(cl_target(defined, { "f", "v" }) ==
                   cl_id(declared, { "v" }));

    // a definition, its parameter and its return
    D_TEST_REQUIRE(cl_target(defined, { "f" }) == 0u);
    D_TEST_REQUIRE(cl_target(defined, { "f", "b" }) == 0u);
    D_TEST_REQUIRE(cl_target(defined, { "f", "" }) == 0u);
    D_TEST_REQUIRE(cl_target(declared, { "v" }) == 0u);

    return true;
}

/*
tests_clang_identity_instances
  Verifies that what a template makes leads to what is written.
  Tests the following:
  - a call of a function template's instance, and a base that is a class
    template's, lead to the template; so do a member's name, a static member's
    and a variable template's,
  - what is specialized leads to its specialization.
*/
bool
tests_clang_identity_instances()
{
    const std::string text =
        "template<typename T> struct S { void m(); static int s; };\n"
        "template<> struct S<char> { void only(); };\n"
        "template<typename T> void f(T);\n"
        "template<> void f<char>(char);\n"
        "template<typename T> constexpr T v = T(1);\n"
        "struct A : S<int> {}; struct B : S<char> {};\n"
        "void g(S<int> i, S<char> c) {\n"
        "    f(1); f('c'); i.m(); c.only(); i.s; v<int>;\n"
        "}\n";
    DClReading        declared;
    DClReading        defined;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(declared,
                                              text));
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(defined,
                                                 text));

    // the template, then its specialization
    const re_std::uint64_t s[] = { cl_id(declared, { "S" }, 0u),
                                   cl_id(declared, { "S" }, 1u) };
    const re_std::uint64_t f[] = { cl_id(declared, { "f" }, 0u),
                                   cl_id(declared, { "f" }, 1u) };

    D_TEST_REQUIRE( (s[0] != 0u)  &&
                    (s[1] != 0u)  &&
                    (s[0] != s[1]) );
    D_TEST_REQUIRE( (f[0] != 0u)  &&
                    (f[1] != 0u)  &&
                    (f[0] != f[1]) );
    D_TEST_REQUIRE(cl_target(declared, { "A", "S" }) == s[0]);
    D_TEST_REQUIRE(cl_target(declared, { "B", "S" }) == s[1]);

    // each call, and after it the function's name
    D_TEST_REQUIRE(cl_target(defined, { "g", "f" }, 0u) == f[0]);
    D_TEST_REQUIRE(cl_target(defined, { "g", "f" }, 1u) == f[0]);
    D_TEST_REQUIRE(cl_target(defined, { "g", "f" }, 2u) == f[1]);
    D_TEST_REQUIRE(cl_target(defined, { "g", "m" }) ==
                   cl_id(declared, { "S", "m" }));
    D_TEST_REQUIRE(cl_target(defined, { "g", "only" }) ==
                   cl_id(declared, { "S", "only" }));
    D_TEST_REQUIRE(cl_target(defined, { "g", "s" }) ==
                   cl_id(declared, { "S", "s" }));
    D_TEST_REQUIRE( (cl_id(declared, { "v" }) != 0u) &&
                    (cl_target(defined, { "g", "v" }) ==
                     cl_id(declared, { "v" })) );

    return true;
}

/*
tests_clang_identity_variables
  Verifies that an instance of a variable template leads to what is written.
  Tests the following:
  - of the template, of a partial specialization and of a full one, each to its
    own, and the instances are recorded nowhere,
  - the same where a macro writes the template and its specializations, which
    are told from instances by their places,
  - a member of a class template's instance leads to the class template's
    member,
  - what is instantiated by itself, to the template.
*/
bool
tests_clang_identity_variables()
{
    const std::string text =
        "template<typename T> constexpr T a = T(1);\n"
        "template<typename T> constexpr T* a<T*> = nullptr;\n"
        "template<> constexpr int a<int> = 2;\n"
        "template constexpr char a<char>;\n"
        "#define HEAD template<typename T>\n"
        "#define ONE(n, T) template<> constexpr T n<T> = T(2);\n"
        "HEAD constexpr T b = T(1);\n"
        "HEAD constexpr T* b<T*> = nullptr;\n"
        "ONE(b, int)\n"
        "template<typename U> struct Box { HEAD static constexpr T c = 1; };\n"
        "void g() {\n"
        "    a<long>; a<int*>; a<int>; a<char>;\n"
        "    b<long>; b<int*>; b<int>; Box<int>::c<long>;\n"
        "}\n";
    DClReading        declared;
    DClReading        defined;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(declared,
                                              text));
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(defined,
                                                 text));

    // the template, the partial specialization and the full one, and no more
    for (const char* const name : { "a", "b" })
    {
        D_TEST_REQUIRE(cl_find(declared, { name }).size() == 3u);

        // each instance, in the order of what it is of
        for (std::size_t at = 0u; at < 3u; ++at)
        {
            const re_std::uint64_t id = cl_id(declared, { name }, at);

            D_TEST_REQUIRE(id != 0u);
            D_TEST_REQUIRE(cl_target(defined, { "g", name }, at) == id);
        }
    }

    D_TEST_REQUIRE(cl_target(defined, { "g", "a" }, 3u) ==
                   cl_id(declared, { "a" }, 0u));
    D_TEST_REQUIRE(cl_find(declared, { "Box", "c" }).size() == 1u);
    D_TEST_REQUIRE(cl_target(defined, { "g", "c" }) ==
                   cl_id(declared, { "Box", "c" }));

    return true;
}

/*
tests_clang_identity_trees
  Verifies that a cross reference joins two trees by their identities.
  Tests the following:
  - a member function's declaration in one tree and its definition in the other
    are one entity's two nodes,
  - from a call in the one, what it calls is found in the other.
*/
bool
tests_clang_identity_trees()
{
    const DDomainId   definitions = 100u;
    const std::string text        =
        "void helper();\n"
        "struct S { void run(); };\n"
        "void S::run() { helper(); }\n";
    DClReading        declared;
    DClReading        defined;
    DCrossRef         index;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(declared,
                                              text));
    D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(defined,
                                                 text));

    index.bind_arena(domain::symbol,
                     declared.m_context.symbols());
    index.bind_arena(definitions,
                     defined.m_context.symbols());

    const std::vector<DNodeId> runs    = cl_find(declared, { "S", "run" });
    const std::vector<DNodeId> bodies  = cl_find(defined, { "run" });
    const std::vector<DNodeId> calls   = cl_find(defined, { "run", "helper" });
    const std::vector<DNodeId> helpers = cl_find(declared, { "helper" });

    D_TEST_REQUIRE( (runs.size() == 1u)    &&
                    (bodies.size() == 1u)  &&
                    (calls.size() == 2u)   &&
                    (helpers.size() == 1u) );

    const re_std::uint64_t run =
        declared.m_context.symbols()[runs[0]].stable_id;

    D_TEST_REQUIRE(index.find_in_domain(run,
                                        domain::symbol) == runs[0]);
    D_TEST_REQUIRE(index.find_in_domain(run,
                                        definitions) == bodies[0]);
    D_TEST_REQUIRE(index.find_in_domain(defined.data(calls[0]).m_target,
                                        domain::symbol) == helpers[0]);

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
