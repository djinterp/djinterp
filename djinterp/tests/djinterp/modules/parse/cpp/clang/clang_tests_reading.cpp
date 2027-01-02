/*******************************************************************************
* djinterp [parse]                                       clang_tests_reading.cpp
*
*   The reading block: what a parse does to its buffer, where symbols stand,
* what the compiler is told and what it says, and which symbols are left out.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_reading.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "./clang_tests.hpp"  // the front ends, cl_read, cl_outline, cl_find

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector


NS_DJINTERP
NS_TESTING

// cl_covered
//   function: what the _nth node that _path finds covers of the buffer; "?"
// where there are not so many.
static
std::string
cl_covered(
    const DClReading&               _reading,
    const std::string&              _text,
    const std::vector<std::string>& _path,
    std::size_t                     _nth = 0u
)
{
    const std::vector<DNodeId> found = cl_find(_reading,
                                               _path);

    // none
    if (_nth >= found.size())
    {
        return std::string("?");
    }

    const parse::DSourceLocation& place =
        _reading.data(found[_nth]).m_location;

    return _text.substr(place.m_offset,
                        place.m_length);
}

// cl_place
//   function: where the _nth node that _path finds stands, as file:line:column;
// "?" where there are not so many.
static
std::string
cl_place(
    const DClReading&               _reading,
    const std::vector<std::string>& _path,
    std::size_t                     _nth = 0u
)
{
    const std::vector<DNodeId> found = cl_find(_reading,
                                               _path);

    // none
    if (_nth >= found.size())
    {
        return std::string("?");
    }

    const parse::DSourceLocation& place =
        _reading.data(found[_nth]).m_location;

    return _reading.text(place.m_file_id) + ":" +
           std::to_string(place.m_line) + ":" +
           std::to_string(static_cast<unsigned>(place.m_column));
}

/*
tests_clang_reading_state
  Verifies what a parse leaves of its buffer, and what it counts.
  Tests the following:
  - an empty buffer, and one read to its end already, are refused as the end of
    input, and one past what the compiler holds as an overflow, without being
    looked at,
  - a parse that succeeds leaves the buffer at its end, and one that fails where
    it was,
  - the symbols, the files and the bytes are counted, over several parses into
    one context, each with a root of its own.
*/
bool
tests_clang_reading_state()
{
    const std::string text = "int x;\n";
    DClReading        reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(!cl_read<parse::DCppParser>(reading,
                                               ""));
    D_TEST_REQUIRE(reading.m_error.status() == parse::DParseStatusEndOfInput);
    D_TEST_REQUIRE(!cl_read<parse::DCppParser>(reading,
                                               text,
                                               parse::DClangOptions(),
                                               text.size()));
    D_TEST_REQUIRE(reading.m_error.status() == parse::DParseStatusEndOfInput);
    D_TEST_REQUIRE(reading.m_error.offset() == text.size());

    parse::DParseState<char> nothing;
    parse::DParseState<char> large(text.data(),
                                   static_cast<std::size_t>(0x80000000u));
    const parse::DCppParser  parser(reading.m_context);

    D_TEST_REQUIRE(parser.parse(nothing).error().status() ==
                   parse::DParseStatusEndOfInput);
    D_TEST_REQUIRE(parser.parse(large).error().status() ==
                   parse::DParseStatusOverflow);
    D_TEST_REQUIRE(large.m_offset == 0u);
    D_TEST_REQUIRE(!cl_read<parse::DCppParser>(reading,
                                               "#include \"gone.hpp\"\n"));
    D_TEST_REQUIRE(reading.m_end == 0u);
    D_TEST_REQUIRE(reading.m_context.symbols().empty());
    D_TEST_REQUIRE( (reading.m_context.stats().m_files_consumed == 0u) &&
                    (reading.m_context.stats().m_bytes_consumed == 0u) );

    // twice, into one context
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(reading,
                                              text));
    D_TEST_REQUIRE(reading.m_end == text.size());

    const DNodeId first = reading.m_root;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(reading,
                                              text));
    D_TEST_REQUIRE(reading.m_root != first);
    D_TEST_REQUIRE(reading.data(first).m_kind ==
                   symbol_kind::translation_unit);
    D_TEST_REQUIRE(reading.m_context.stats().m_symbols_emitted == 4u);
    D_TEST_REQUIRE(reading.m_context.symbols().size() == 4u);
    D_TEST_REQUIRE( (reading.m_context.stats().m_files_consumed == 2u) &&
                    (reading.m_context.stats().m_bytes_consumed ==
                     (2u * text.size())) );

    return true;
}

/*
tests_clang_reading_middle
  Verifies that a buffer read from its middle keeps its places.
  Tests the following:
  - what stands before it is not read, whatever it is,
  - a symbol's line, column and offset count from the buffer's start, past
    lines that end either way,
  - a diagnostic's place does too, and only what is read is counted.
*/
bool
tests_clang_reading_middle()
{
    const std::string text  =
        "}{ \"not C++\r\n"
        "#include \"gone.hpp\"\n"
        "\xEF\xBB\xBF??  int kept = 1;\n"
        "int late = missing;\n";
    const std::size_t begin = text.find("int kept");
    DClReading        reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(reading,
                                              text,
                                              parse::DClangOptions(),
                                              begin));
    D_TEST_REQUIRE(cl_outline(reading) == "variable kept\nvariable late\n");
    D_TEST_REQUIRE(cl_covered(reading, text, { "kept" }) == "int kept = 1");
    D_TEST_REQUIRE(cl_place(reading, { "kept" }) == "input.cpp:3:8");
    D_TEST_REQUIRE(cl_place(reading, { "late" }) == "input.cpp:4:1");
    D_TEST_REQUIRE(reading.m_end == text.size());
    D_TEST_REQUIRE(reading.m_context.stats().m_bytes_consumed ==
                   (text.size() - begin));
    D_TEST_REQUIRE(reading.m_context.diagnostics().size() == 1u);
    D_TEST_REQUIRE(reading.m_context.diagnostics()[0].offset() ==
                   text.find("missing"));

    return true;
}

/*
tests_clang_reading_places
  Verifies where a declaration stands, whole.
  Tests the following:
  - a function with its body, over several lines, and its parameter,
  - a template with its head, a member in a class, a macro with its text and an
    #include,
  - the translation unit covers the buffer, and has its name.
*/
bool
tests_clang_reading_places()
{
    const std::string    text =
        "#include \"a.hpp\"\n"
        "#define TWO  2 // of them\n"
        "template<typename T>\n"
        "int f(T given)\n"
        "{\n"
        "    return TWO;\n"
        "}\n"
        "struct S { static int own; };\n";
    DClReading           reading;
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_files.push_back({ "a.hpp", "\n" });
    options.m_filename = "places.cpp";

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(reading,
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_covered(reading, text, { "a.hpp" }) ==
                   "#include \"a.hpp\"");
    D_TEST_REQUIRE(cl_covered(reading, text, { "TWO" }) == "TWO  2");
    D_TEST_REQUIRE(cl_covered(reading, text, { "f" }) ==
                   "template<typename T>\nint f(T given)\n{\n"
                   "    return TWO;\n}");
    D_TEST_REQUIRE(cl_place(reading, { "f" }) == "places.cpp:3:1");
    D_TEST_REQUIRE(cl_covered(reading, text, { "f", "given" }) == "T given");
    D_TEST_REQUIRE(cl_place(reading, { "f", "given" }) == "places.cpp:4:7");
    D_TEST_REQUIRE(cl_covered(reading, text, { "S", "own" }) ==
                   "static int own");

    const parse::DSymbolData& root = reading.data(reading.m_root);

    D_TEST_REQUIRE(root.m_kind == symbol_kind::translation_unit);
    D_TEST_REQUIRE(reading.text(root.m_name_id) == "places.cpp");
    D_TEST_REQUIRE( (root.m_location.m_line == 1u)    &&
                    (root.m_location.m_column == 1u)  &&
                    (root.m_location.m_offset == 0u)  &&
                    (root.m_location.m_length == text.size()) );

    return true;
}

/*
tests_clang_reading_names
  Verifies where a declaration's name stands.
  Tests the following:
  - a function's, a destructor's, and an operator's and a conversion's with
    space of their own,
  - what stands before its name: a base, a friend on the next line, a using
    directive and an #include,
  - what has none has its place, and no length.
*/
bool
tests_clang_reading_names()
{
    const std::string    text =
        "#include \"a.hpp\"\n"
        "namespace n { struct B {}; struct Bn {}; }\n"
        "using namespace n;\n"
        "struct S : n::Bn, n::B {\n"
        "    friend class\n"
        "        Friend;\n"
        "    ~S();\n"
        "    int operator ()  (int);\n"
        "    operator  unsigned   long() const;\n"
        "};\n"
        "struct { int in; } it;\n";
    DClReading           reading;
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_files.push_back({ "a.hpp", "\n" });
    options.m_span = parse::DClangSpan::name;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(reading,
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_covered(reading, text, { "a.hpp" }) == "a.hpp");
    D_TEST_REQUIRE(cl_place(reading, { "a.hpp" }) == "input.cpp:1:11");
    D_TEST_REQUIRE(cl_covered(reading, text, { "S" }) == "S");
    D_TEST_REQUIRE(cl_covered(reading, text, { "n" }, 1u) == "n");
    D_TEST_REQUIRE(cl_place(reading, { "n" }, 1u) == "input.cpp:3:17");
    D_TEST_REQUIRE(cl_covered(reading, text, { "S", "B" }) == "B");
    D_TEST_REQUIRE(cl_place(reading, { "S", "B" }) == "input.cpp:4:22");
    D_TEST_REQUIRE(cl_covered(reading, text, { "S", "Friend" }) == "Friend");
    D_TEST_REQUIRE(cl_place(reading, { "S", "Friend" }) == "input.cpp:6:9");
    D_TEST_REQUIRE(cl_covered(reading, text, { "S", "~S" }) == "~S");
    D_TEST_REQUIRE(cl_covered(reading, text, { "S", "operator()" }) ==
                   "operator ()");
    D_TEST_REQUIRE(cl_covered(reading,
                              text,
                              { "S", "operator unsigned long" }) ==
                   "operator  unsigned   long");
    D_TEST_REQUIRE(cl_covered(reading, text, { "" }) == "");
    D_TEST_REQUIRE(cl_place(reading, { "" }) == "input.cpp:11:1");

    return true;
}

/*
tests_clang_reading_macro_places
  Verifies where what a macro makes stands.
  Tests the following:
  - a declaration, where the macro is used, whichever file defines it,
  - a name given to the macro, where it is given; one that the macro makes, in
    no place of its own,
  - a column past what the symbol model holds is its last, and the offset is
    exact.
*/
bool
tests_clang_reading_macro_places()
{
    const std::string    text =
        "#include \"a.hpp\"\n"
        "  MAKE(given)\n" +
        std::string(70000u, ' ') + "int far;\n";
    DClReading           whole;
    DClReading           names;
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_files.push_back({ "a.hpp",
                                "#define MAKE(n) int n; int n##_too;\n" });
    options.m_included_headers = false;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(whole,
                                              text,
                                              options));

    options.m_span = parse::DClangSpan::name;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(names,
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_outline(whole) ==
                   "include a.hpp\n"
                   "variable given\n"
                   "variable given_too\n"
                   "variable far\n");
    D_TEST_REQUIRE(cl_place(whole, { "given" }) == "input.cpp:2:3");
    D_TEST_REQUIRE(cl_place(whole, { "given_too" }) == "input.cpp:2:3");
    D_TEST_REQUIRE(cl_covered(names, text, { "given" }) == "given");
    D_TEST_REQUIRE(cl_place(names, { "given" }) == "input.cpp:2:8");
    D_TEST_REQUIRE(cl_covered(names, text, { "given_too" }) == "");
    D_TEST_REQUIRE(cl_covered(whole, text, { "far" }) == "int far");
    D_TEST_REQUIRE(cl_place(whole, { "far" }) == "input.cpp:3:65535");

    return true;
}

/*
tests_clang_reading_level
  Verifies the language's level and the compiler's arguments.
  Tests the following:
  - each front end's own level, and one the options name,
  - an argument contradicts both, and has the last word; another language's name
    among them,
  - before C++17, a condition on noexcept counts unless it is false.
*/
bool
tests_clang_reading_level()
{
    const std::string    level   =
        "#if defined(__cplusplus)\n"
        "enum { level = __cplusplus / 100 };\n"
        "#else\n"
        "enum { level = __STDC_VERSION__ / 100 };\n"
        "#endif\n";
    DClReading           readings[6];
    parse::DClangOptions options = cl_level("c++20");

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCParser>(readings[0],
                                            level));
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[1],
                                              level));
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[2],
                                              level,
                                              options));

    options.m_arguments = { "-std=c++14" };

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[3],
                                              level,
                                              options));

    options.m_arguments = { "-x", "c", "-std=c11" };

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[4],
                                              level,
                                              options));

    const char* const values[] = { "2017", "2017", "2020", "2014", "2011" };

    // each of the five, by the value the enumerator came to
    for (std::size_t at = 0u; at < 5u; ++at)
    {
        const std::string outline = cl_outline(readings[at],
                                               cl_field::signature);

        D_TEST_REQUIRE(outline.find(std::string("level = ") + values[at]) !=
                       std::string::npos);
    }

    options.m_arguments = { "-std=c++14", "-DNO=1" };

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        readings[5],
        "void yes() noexcept(sizeof(int) < NO);\n"
        "void no() noexcept(false);\n",
        options));
    D_TEST_REQUIRE(cl_outline(readings[5], cl_field::qualifiers) ==
                   "function yes [noexcept]\nfunction no\n");

    return true;
}

/*
tests_clang_reading_targets
  Verifies that a function template is read the same for every target.
  Tests the following:
  - the template and a class template's member are definitions, and what their
    bodies do is recorded, for Windows, where the compiler would put off reading
    them, and for others,
  - an argument asks for the bodies to be put off.
*/
bool
tests_clang_reading_targets()
{
    const std::string text =
        "template<typename T> T f(T given) { return given; }\n"
        "template<typename T> struct S { T g(); };\n"
        "template<typename T> T S<T>::g() { return 0; }\n";

    D_CL_NEEDS_LIBCLANG();

    for (const char* const target : { "x86_64-pc-windows-msvc",
                                      "i686-pc-windows-msvc",
                                      "aarch64-pc-windows-msvc",
                                      "x86_64-w64-windows-gnu",
                                      "x86_64-unknown-linux-gnu",
                                      "arm64-apple-macosx14" })
    {
        DClReading           declared;
        DClReading           defined;
        DClReading           late;
        parse::DClangOptions options;

        options.m_arguments = { std::string("--target=") + target };

        D_TEST_REQUIRE(cl_read<parse::DCppParser>(declared,
                                                  text,
                                                  options));
        D_TEST_REQUIRE(cl_read<parse::DCppDefParser>(defined,
                                                     text,
                                                     options));

        const std::vector<DNodeId> f = cl_find(declared, { "f" });
        const std::vector<DNodeId> g = cl_find(declared, { "g" });

        D_TEST_REQUIRE(f.size() == 1u);
        D_TEST_REQUIRE(g.size() == 1u);
        D_TEST_REQUIRE(declared.data(f[0]).is_definition());
        D_TEST_REQUIRE(declared.data(g[0]).is_definition());
        D_TEST_REQUIRE_TEXT(
            d_test_text_cstr(cl_outline(defined, cl_field::none).c_str()),
            d_test_text_cstr("definition f\n"
                             "  parameter given\n"
                             "  return\n"
                             "  decl_ref given\n"
                             "definition g\n"
                             "  return\n"));

        options.m_arguments.push_back("-fdelayed-template-parsing");

        D_TEST_REQUIRE(cl_read<parse::DCppParser>(late,
                                                  text,
                                                  options));
        D_TEST_REQUIRE(!late.data(cl_find(late, { "f" })[0]).is_definition());
    }

    return true;
}

/*
tests_clang_reading_files
  Verifies files held in memory.
  Tests the following:
  - one beside the buffer, whichever way its name is spelled, and whether or not
    the buffer's name has a directory; one in a directory that an argument
    names; one at a root,
  - one that includes another,
  - the buffer comes before a file of its own name.
*/
bool
tests_clang_reading_files()
{
    // DClWay
    //   struct: a way to a file in memory: the buffer's name, the file's, how
    // it is included, and an argument, or NULL.
    struct DClWay
    {
        const char* m_buffer;
        const char* m_file;
        const char* m_include;
        const char* m_argument;
    };

    static const DClWay ways[] =
    {
        { "input.cpp",     "a.hpp",       "\"a.hpp\"",       NULL },
        { "input.cpp",     "./a.hpp",     "\"a.hpp\"",       NULL },
        { "input.cpp",     "in/a.hpp",    "\"in/a.hpp\"",    NULL },
        { "dir/input.cpp", "dir/a.hpp",   "\"a.hpp\"",       NULL },
        { "input.cpp",     "in/a.hpp",    "<a.hpp>",         "-Iin" },
        { "input.cpp",     "./in/a.hpp",  "<a.hpp>",         "-Iin" },
        { "input.cpp",     "a.hpp",       "<a.hpp>",         "-I." },
        { "input.cpp",     "/mem/a.hpp",  "\"/mem/a.hpp\"",  NULL },
        { "input.cpp",     "/mem/a.hpp",  "<a.hpp>",         "-I/mem" }
    };

    D_CL_NEEDS_LIBCLANG();

    // each finds the variable the file declares
    for (const DClWay& way : ways)
    {
        DClReading           reading;
        parse::DClangOptions options;

        options.m_filename = way.m_buffer;
        options.m_files.push_back({ way.m_file, "int found;\n" });

        if (way.m_argument != NULL)
        {
            options.m_arguments.push_back(way.m_argument);
        }

        D_TEST_REQUIRE(cl_read<parse::DCppParser>(
            reading,
            std::string("#include ") + way.m_include + "\n",
            options));
        D_TEST_REQUIRE(cl_find(reading, { "found" }).size() == 1u);
    }

    DClReading           reading;
    parse::DClangOptions options;

    options.m_files.push_back({ "a.hpp", "#include \"in/b.hpp\"\n" });
    options.m_files.push_back({ "in/b.hpp", "int deep;\n" });
    options.m_files.push_back({ "input.cpp", "int wrong;\n" });

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(
        reading,
        "#include \"a.hpp\"\nint right;\n",
        options));
    D_TEST_REQUIRE(cl_outline(reading) ==
                   "include a.hpp\n"
                   "include in/b.hpp\n"
                   "variable deep\n"
                   "variable right\n");

    return true;
}

/*
tests_clang_reading_headers
  Verifies the symbols of the headers a buffer includes.
  Tests the following:
  - they are recorded, each where it stands in its own file, and an #include
    has the path it came to for its type,
  - they are left out when they are not asked for, and the buffer's still know
    their types.
*/
bool
tests_clang_reading_headers()
{
    const std::string    text =
        "#include \"a.hpp\"\n"
        "Held held;\n";
    DClReading           both;
    DClReading           alone;
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_files.push_back({ "a.hpp",
                                "#define IN 1\n"
                                "struct Held { int of; };\n" });

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(both,
                                              text,
                                              options));

    options.m_included_headers = false;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(alone,
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_find(both, { "IN" }).size() == 1u);
    D_TEST_REQUIRE(cl_find(both, { "Held", "of" }).size() == 1u);
    D_TEST_REQUIRE(cl_place(both, { "Held" }) == "./a.hpp:2:1");
    D_TEST_REQUIRE(both.text(both.data(cl_find(both, { "a.hpp" })[0])
                                 .m_type_id) == "./a.hpp");
    D_TEST_REQUIRE(cl_outline(alone, cl_field::type) ==
                   "include a.hpp : ./a.hpp\n"
                   "variable held : Held\n");

    return true;
}

/*
tests_clang_reading_system
  Verifies the symbols of system headers.
  Tests the following:
  - they are left out, the #include of one in the buffer not,
  - they are recorded when they are asked for,
  - what a system header's macro makes in the buffer is the buffer's.
*/
bool
tests_clang_reading_system()
{
    const std::string    text =
        "#include <sys.hpp>\n"
        "MAKE(mine)\n";
    DClReading           without;
    DClReading           with;
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_files.push_back({ "/mem/sys/sys.hpp",
                                "#define MAKE(n) int n;\n"
                                "int theirs;\n" });
    options.m_arguments = { "-isystem", "/mem/sys" };

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(without,
                                              text,
                                              options));

    options.m_system_headers = true;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(with,
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_outline(without) ==
                   "include sys.hpp\n"
                   "variable mine\n");
    D_TEST_REQUIRE(cl_outline(with) ==
                   "include sys.hpp\n"
                   "macro MAKE\n"
                   "variable theirs\n"
                   "variable mine\n");

    return true;
}

/*
tests_clang_reading_report
  Verifies which of the compiler's diagnostics are recorded.
  Tests the following:
  - errors, with their status, their place in the buffer and the compiler's
    message, which begins with it,
  - a warning, and the note under an error, only when they are asked for;
    nothing, when nothing is,
  - one in a header points to where the parse began,
  - more than the twenty that the compiler stops after of itself.
*/
bool
tests_clang_reading_report()
{
    const std::string    text =
        "void f(int);\n"
        "#warning said\n"
        "void g() { f(); }\n";
    DClReading           readings[4];
    DClReading           header;
    DClReading           many;
    parse::DClangOptions options;
    std::string          wrong;

    D_CL_NEEDS_LIBCLANG();

    const parse::DClangSeverity levels[] =
    {
        parse::DClangSeverity::error,
        parse::DClangSeverity::warning,
        parse::DClangSeverity::note,
        parse::DClangSeverity::never
    };
    const std::size_t           counts[] = { 1u, 2u, 3u, 0u };

    // each level, and how many it has recorded
    for (std::size_t at = 0u; at < 4u; ++at)
    {
        options.m_report = levels[at];

        D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[at],
                                                  text,
                                                  options));
        D_TEST_REQUIRE(readings[at].m_context.diagnostics().size() ==
                       counts[at]);
        D_TEST_REQUIRE(readings[at].m_context.stats().m_diagnostics_raised ==
                       counts[at]);
    }

    const parse::DParseError& error   =
        readings[0].m_context.diagnostics()[0];
    const parse::DParseError& warning =
        readings[2].m_context.diagnostics()[0];
    const parse::DParseError& note    =
        readings[2].m_context.diagnostics()[2];

    D_TEST_REQUIRE(error.status() == parse::clang_status::error);
    D_TEST_REQUIRE(error.offset() == text.find("f();"));
    D_TEST_REQUIRE(error.message().find("input.cpp:3:12: error: ") == 0u);
    D_TEST_REQUIRE(warning.status() == parse::clang_status::warning);
    D_TEST_REQUIRE(warning.offset() == text.find("warning"));
    D_TEST_REQUIRE(note.status() == parse::clang_status::note);
    D_TEST_REQUIRE(note.offset() == text.find("f(int)"));

    options = parse::DClangOptions();
    options.m_files.push_back({ "a.hpp", "\n\nint a = b;\n" });

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(header,
                                              "   #include \"a.hpp\"\n",
                                              options,
                                              3u));
    D_TEST_REQUIRE(header.m_context.diagnostics().size() == 1u);
    D_TEST_REQUIRE(header.m_context.diagnostics()[0].offset() == 3u);
    D_TEST_REQUIRE(header.m_context.diagnostics()[0].message().find(
                       "./a.hpp:3:9: error: ") != std::string::npos);

    // one to a line
    for (int at = 0; at < 50; ++at)
    {
        wrong += "int x" + std::to_string(at) + " = none;\n";
    }

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(many,
                                              wrong));
    D_TEST_REQUIRE(many.m_context.diagnostics().size() == 50u);

    return true;
}

/*
tests_clang_reading_refuse
  Verifies which diagnostics refuse a parse.
  Tests the following:
  - a header that is not found does, as made, and nothing is recorded but what
    the compiler said,
  - an error does not, until it is told to, nor a warning,
  - when none may, the compiler goes on past a header that is not found, whose
    diagnostic is an error then.
*/
bool
tests_clang_reading_refuse()
{
    const std::string    gone  = "#include \"gone.hpp\"\nint after;\n";
    const std::string    wrong = "int a = none;\nint after;\n";
    const std::string    warns = "void f() { int unused = 1; }\n";
    DClReading           readings[6];
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(!cl_read<parse::DCppParser>(readings[0],
                                               gone));
    D_TEST_REQUIRE(readings[0].m_error.status() ==
                   parse::clang_status::fatal);
    D_TEST_REQUIRE(readings[0].m_error.offset() == gone.find('"'));
    D_TEST_REQUIRE(readings[0].m_error.message().find("gone.hpp") !=
                   std::string::npos);
    D_TEST_REQUIRE(readings[0].m_end == 0u);
    D_TEST_REQUIRE(readings[0].m_context.symbols().empty());
    D_TEST_REQUIRE(readings[0].m_context.diagnostics().size() == 1u);
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[1],
                                              wrong));

    options.m_refuse = parse::DClangSeverity::error;

    D_TEST_REQUIRE(!cl_read<parse::DCppParser>(readings[2],
                                               wrong,
                                               options));
    D_TEST_REQUIRE(readings[2].m_error.status() ==
                   parse::clang_status::error);
    D_TEST_REQUIRE(readings[2].m_error.offset() == wrong.find("none"));

    options.m_refuse    = parse::DClangSeverity::warning;
    options.m_arguments = { "-Wunused-variable" };

    D_TEST_REQUIRE(!cl_read<parse::DCppParser>(readings[3],
                                               warns,
                                               options));
    D_TEST_REQUIRE(readings[3].m_error.status() ==
                   parse::clang_status::warning);

    options.m_refuse = parse::DClangSeverity::error;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[4],
                                              warns,
                                              options));

    options.m_refuse = parse::DClangSeverity::never;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[5],
                                              gone,
                                              options));
    D_TEST_REQUIRE(cl_outline(readings[5], cl_field::type) ==
                   "include gone.hpp\nvariable after : int\n");
    D_TEST_REQUIRE(readings[5].m_context.diagnostics().size() == 1u);
    D_TEST_REQUIRE(readings[5].m_context.diagnostics()[0].status() ==
                   parse::clang_status::error);

    return true;
}

/*
tests_clang_reading_unread
  Verifies what the compiler makes nothing of.
  Tests the following:
  - a level it does not know refuses the parse, with a status of its own, and
    leaves the buffer where it was.
*/
bool
tests_clang_reading_unread()
{
    DClReading reading;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(!cl_read<parse::DCppParser>(reading,
                                               " int x;\n",
                                               cl_level("c++1999"),
                                               1u));
    D_TEST_REQUIRE(reading.m_error.status() == parse::clang_status::unread);
    D_TEST_REQUIRE(reading.m_error.offset() == 1u);
    D_TEST_REQUIRE(!reading.m_error.message().empty());
    D_TEST_REQUIRE(reading.m_end == 1u);

    return true;
}

/*
tests_clang_reading_left_out
  Verifies the symbols that the options leave out.
  Tests the following:
  - macros and #include directives, each without the other, and both,
  - what a function's body declares; the function is a definition all the same,
    and covers its body.
*/
bool
tests_clang_reading_left_out()
{
    const std::string    text =
        "#include \"a.hpp\"\n"
        "#define M 1\n"
        "void f() { int in; }\n";
    DClReading           readings[4];
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_files.push_back({ "a.hpp", "\n" });
    options.m_macros = false;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[0],
                                              text,
                                              options));

    options.m_includes = false;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[1],
                                              text,
                                              options));

    options.m_macros = true;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[2],
                                              text,
                                              options));

    options.m_bodies = false;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[3],
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_outline(readings[0]) ==
                   "include a.hpp\nfunction f\n  variable in\n");
    D_TEST_REQUIRE(cl_outline(readings[1]) ==
                   "function f\n  variable in\n");
    D_TEST_REQUIRE(cl_outline(readings[2]) ==
                   "macro M\nfunction f\n  variable in\n");
    D_TEST_REQUIRE(cl_outline(readings[3], cl_field::definition) ==
                   "macro M def\nfunction f def\n");
    D_TEST_REQUIRE(cl_covered(readings[3], text, { "f" }) ==
                   "void f() { int in; }");

    return true;
}

/*
tests_clang_reading_skip_bodies
  Verifies what skipping bodies costs, as DClangOptions says.
  Tests the following:
  - a function's symbol ends before its body, and is no definition,
  - a fault in the body goes unsaid,
  - one whose body the compiler needs, to know its type, is read.
*/
bool
tests_clang_reading_skip_bodies()
{
    const std::string    text =
        "void f() { int in = none; }\n"
        "auto g() { return 1; }\n";
    DClReading           reading;
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_skip_bodies = true;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(reading,
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_outline(reading, cl_field::type |
                                       cl_field::definition) ==
                   "function f : void ()\nfunction g : int () def\n");
    D_TEST_REQUIRE(cl_covered(reading, text, { "f" }) == "void f()");
    D_TEST_REQUIRE(!reading.m_context.has_errors());

    return true;
}

/*
tests_clang_reading_comments
  Verifies the comments that symbols keep.
  Tests the following:
  - a documentation comment before a declaration, of either form, and one after
    a member; an ordinary one is no documentation,
  - any comment before a declaration, when any is asked for.
*/
bool
tests_clang_reading_comments()
{
    const std::string    text =
        "/** of a */\n"
        "int a;\n"
        "/// of b,\n"
        "/// both lines\n"
        "int b;\n"
        "// of c\n"
        "int c;\n"
        "struct S { int m; ///< of m\n"
        "};\n";
    DClReading           readings[2];
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[0],
                                              text));

    options.m_all_comments = true;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[1],
                                              text,
                                              options));

    // DClComment
    //   struct: a symbol, and its comment as each reading keeps it.
    struct DClComment
    {
        std::vector<std::string> m_path;
        std::string              m_kept[2];
    };

    const DClComment comments[] =
    {
        { { "a" },      { "/** of a */", "/** of a */" } },
        { { "b" },      { "/// of b,\n/// both lines",
                          "/// of b,\n/// both lines" } },
        { { "c" },      { "", "// of c" } },
        { { "S", "m" }, { "///< of m", "///< of m" } }
    };

    // each symbol, in both
    for (const DClComment& comment : comments)
    {
        for (std::size_t at = 0u; at < 2u; ++at)
        {
            const std::vector<DNodeId> found = cl_find(readings[at],
                                                       comment.m_path);

            D_TEST_REQUIRE(found.size() == 1u);
            D_TEST_REQUIRE(readings[at].text(readings[at].data(found[0])
                                                 .m_comment_id) ==
                           comment.m_kept[at]);
        }
    }

    return true;
}

/*
tests_clang_reading_signatures
  Verifies the text that symbols keep of their declarations.
  Tests the following:
  - without initializers, a variable's and a member's are left out, and a
    parameter's default is not,
  - without signatures there is none.
*/
bool
tests_clang_reading_signatures()
{
    const std::string    text =
        "int table[3] = { 1, 2, 3 };\n"
        "struct S { int m = 4; };\n"
        "void f(int a = 5);\n";
    DClReading           readings[2];
    parse::DClangOptions options;

    D_CL_NEEDS_LIBCLANG();

    options.m_initializers = false;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[0],
                                              text,
                                              options));

    options.m_signatures = false;

    D_TEST_REQUIRE(cl_read<parse::DCppParser>(readings[1],
                                              text,
                                              options));
    D_TEST_REQUIRE(cl_outline(readings[0], cl_field::signature) ==
                   "variable table = int table[3]\n"
                   "struct S = struct S\n"
                   "  field m = int m\n"
                   "function f = void f(int a = 5)\n"
                   "  parameter a = int a = 5\n");
    D_TEST_REQUIRE(cl_outline(readings[1], cl_field::signature) ==
                   cl_outline(readings[1]));

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
