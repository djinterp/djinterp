/*******************************************************************************
* djinterp [parse.mdoc]                                      mdoc_tests_macros.c
*
* The mdoc suite's macros block: each macro's class, and whether it is
* callable and parsed, against mdoc(7)'s MACRO SYNTAX; macros, nodes and
* arguments found and named; the words each macro takes, and what is read on
* after them; and the macros a parsed line calls.
*
*
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_macros.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.15
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


// dj_internal_syntax
//   struct: one row of mdoc(7)'s MACRO SYNTAX: a macro's name, its class,
// and whether it is callable and parsed.
struct dj_internal_syntax
{
    const char* name;
    int         kind;
    bool        callable;
    bool        parsed;
};

// dj_internal_syntax_rows
//   constant: MACRO SYNTAX's rows, in the byte order of the names. A closing
// macro's class is CLOSE, whichever table lists it; .Nm and .Vt are in-line,
// as they are but where they begin a SYNOPSIS line, which the blocks test.
static const struct dj_internal_syntax dj_internal_syntax_rows[] =
{
    { "%A",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%B",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%C",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%D",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%I",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%J",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%N",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%O",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%P",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%Q",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%R",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%T",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%U",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "%V",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Ac",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Ad",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "An",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ao",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Ap",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Aq",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Ar",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "At",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Bc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Bd",  D_PARSE_MDOC_CLASS_FULL_EXPLICIT,    false, false },
    { "Bf",  D_PARSE_MDOC_CLASS_FULL_EXPLICIT,    false, false },
    { "Bk",  D_PARSE_MDOC_CLASS_FULL_EXPLICIT,    false, false },
    { "Bl",  D_PARSE_MDOC_CLASS_FULL_EXPLICIT,    false, false },
    { "Bo",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Bq",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Brc", D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Bro", D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Brq", D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Bsx", D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Bt",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Bx",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Cd",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Cm",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "D1",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, false, true  },
    { "Db",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Dc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Dd",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Dl",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, false, true  },
    { "Do",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Dq",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Dt",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Dv",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Dx",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ec",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Ed",  D_PARSE_MDOC_CLASS_CLOSE,            false, false },
    { "Ef",  D_PARSE_MDOC_CLASS_CLOSE,            false, false },
    { "Ek",  D_PARSE_MDOC_CLASS_CLOSE,            false, false },
    { "El",  D_PARSE_MDOC_CLASS_CLOSE,            false, false },
    { "Em",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "En",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Eo",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Er",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Es",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ev",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ex",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Fa",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Fc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Fd",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Fl",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Fn",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Fo",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, false, false },
    { "Fr",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ft",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Fx",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Hf",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Ic",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "In",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "It",  D_PARSE_MDOC_CLASS_FULL_IMPLICIT,    false, true  },
    { "Lb",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Li",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Lk",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Lp",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Ms",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Mt",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Nd",  D_PARSE_MDOC_CLASS_FULL_IMPLICIT,    false, false },
    { "Nm",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "No",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ns",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Nx",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Oc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Oo",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Op",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Os",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Ot",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ox",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Pa",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Pc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Pf",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Po",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Pp",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Pq",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Qc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Ql",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Qo",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Qq",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Re",  D_PARSE_MDOC_CLASS_CLOSE,            false, false },
    { "Rs",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, false, false },
    { "Rv",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Sc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Sh",  D_PARSE_MDOC_CLASS_FULL_IMPLICIT,    false, true  },
    { "Sm",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "So",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Sq",  D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT, true,  true  },
    { "Ss",  D_PARSE_MDOC_CLASS_FULL_IMPLICIT,    false, true  },
    { "St",  D_PARSE_MDOC_CLASS_IN_LINE,          false, true  },
    { "Sx",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Sy",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ta",  D_PARSE_MDOC_CLASS_SPECIAL,          true,  true  },
    { "Tg",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Tn",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Ud",  D_PARSE_MDOC_CLASS_IN_LINE,          false, false },
    { "Ux",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Va",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Vt",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  },
    { "Xc",  D_PARSE_MDOC_CLASS_CLOSE,            true,  true  },
    { "Xo",  D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT, true,  true  },
    { "Xr",  D_PARSE_MDOC_CLASS_IN_LINE,          true,  true  }
};

/*
d_tests_mdoc_macros_table
  The table the reader keeps, against MACRO SYNTAX.
  Tests the following:
  - each of mdoc(7)'s 121 macros: its class, callable and parsed
  - NONE and UNKNOWN have no class; ROFF, every request, is in-line
*/
bool
d_tests_mdoc_macros_table(void)
{
    const size_t count = sizeof(dj_internal_syntax_rows) /
                         sizeof(dj_internal_syntax_rows[0]);

    D_TEST_REQUIRE(count == (size_t)D_PARSE_MDOC_MACRO_COUNT - 3u);

    // each row
    for (size_t i = 0u; i < count; ++i)
    {
        const struct dj_internal_syntax* row    = &dj_internal_syntax_rows[i];
        const int                        macro  =
            d_parse_mdoc_macro_find(row->name,
                                    strlen(row->name));
        const uint32_t                   traits =
            d_parse_mdoc_macro_traits(macro);

        const bool kept =
            ( (macro != (int)D_PARSE_MDOC_MACRO_NONE)                     &&
              ((traits & D_PARSE_MDOC_TRAIT_CLASS) ==
               (uint32_t)row->kind)                                       &&
              (((traits & D_PARSE_MDOC_TRAIT_CALLABLE) != 0u) ==
               row->callable)                                             &&
              (((traits & D_PARSE_MDOC_TRAIT_PARSED) != 0u) ==
               row->parsed) );

        // a row the reader does not keep is named before its check fails
        if (!kept)
        {
            D_TEST_NOTE(".%s is not as MACRO SYNTAX gives it",
                        row->name);
        }

        D_TEST_REQUIRE(kept);
    }

    D_TEST_REQUIRE(d_parse_mdoc_macro_traits(D_PARSE_MDOC_MACRO_NONE) == 0u);
    D_TEST_REQUIRE(d_parse_mdoc_macro_traits(D_PARSE_MDOC_MACRO_UNKNOWN) ==
                   0u);
    D_TEST_REQUIRE(d_parse_mdoc_macro_traits(D_PARSE_MDOC_MACRO_ROFF) ==
                   (uint32_t)D_PARSE_MDOC_CLASS_IN_LINE);

    return true;
}

/*
d_tests_mdoc_macros_names
  Names found and given back.
  Tests the following:
  - each macro found by the name it gives, the names in byte order
  - a name mdoc(7) does not have, and part of one, found as NONE
  - NONE, ROFF and UNKNOWN named, and a number past the last
  - each node and each argument named, in order, and "none" past them
*/
bool
d_tests_mdoc_macros_names(void)
{
    static const char* const nodes[] =
    {
        "none", "document", "block", "head", "body", "tail", "cell",
        "element", "argument", "text", "comment", "end"
    };

    // each macro, by its name, and the names in byte order
    for (int m = (int)D_PARSE_MDOC_MACRO_PERCENT_A;
         m < (int)D_PARSE_MDOC_MACRO_COUNT;
         ++m)
    {
        const char* name = d_parse_mdoc_macro_name(m);

        D_TEST_REQUIRE(d_parse_mdoc_macro_find(name,
                                               strlen(name)) == m);

        // after the first, past the one before
        if (m > (int)D_PARSE_MDOC_MACRO_PERCENT_A)
        {
            D_TEST_REQUIRE(strcmp(d_parse_mdoc_macro_name(m - 1),
                                  name) < 0);
        }
    }

    // names mdoc(7) does not have, and a part of one
    D_TEST_REQUIRE(d_parse_mdoc_macro_find("Xy",
                                           2u) ==
                   (int)D_PARSE_MDOC_MACRO_NONE);
    D_TEST_REQUIRE(d_parse_mdoc_macro_find("Sh",
                                           1u) ==
                   (int)D_PARSE_MDOC_MACRO_NONE);
    D_TEST_REQUIRE(d_parse_mdoc_macro_find("br",
                                           2u) ==
                   (int)D_PARSE_MDOC_MACRO_NONE);
    D_TEST_REQUIRE(d_parse_mdoc_macro_find("%A",
                                           2u) ==
                   (int)D_PARSE_MDOC_MACRO_PERCENT_A);

    // the names that are not mdoc(7)'s
    D_TEST_REQUIRE(strcmp(d_parse_mdoc_macro_name(D_PARSE_MDOC_MACRO_NONE),
                          "none") == 0);
    D_TEST_REQUIRE(strcmp(d_parse_mdoc_macro_name(D_PARSE_MDOC_MACRO_ROFF),
                          "roff") == 0);
    D_TEST_REQUIRE(strcmp(d_parse_mdoc_macro_name(D_PARSE_MDOC_MACRO_UNKNOWN),
                          "unknown") == 0);
    D_TEST_REQUIRE(strcmp(d_parse_mdoc_macro_name(
                              (int)D_PARSE_MDOC_MACRO_COUNT),
                          "none") == 0);

    // each node, and one past them
    for (int n = 0; n < (int)(sizeof(nodes) / sizeof(nodes[0])); ++n)
    {
        D_TEST_REQUIRE(strcmp(d_parse_mdoc_node_name(n),
                              nodes[n]) == 0);
    }

    D_TEST_REQUIRE(strcmp(d_parse_mdoc_node_name(12),
                          "none") == 0);

    // each argument in the names' order, and "none" either side
    for (int a = (int)D_PARSE_MDOC_ARG_CENTERED;
         a <= (int)D_PARSE_MDOC_ARG_WORDS;
         ++a)
    {
        D_TEST_REQUIRE(strcmp(d_parse_mdoc_argument_name(a - 1),
                              d_parse_mdoc_argument_name(a)) < 0);
    }

    D_TEST_REQUIRE(strcmp(d_parse_mdoc_argument_name(D_PARSE_MDOC_ARG_NONE),
                          "none") == 0);
    D_TEST_REQUIRE(strcmp(d_parse_mdoc_argument_name(D_PARSE_MDOC_ARG_WIDTH),
                          "width") == 0);
    D_TEST_REQUIRE(strcmp(d_parse_mdoc_argument_name(
                              (int)D_PARSE_MDOC_ARG_WORDS + 1),
                          "none") == 0);

    return true;
}

/*
d_tests_mdoc_macros_words
  The words each macro takes.
  Tests the following:
  - a macro of a count takes that many, and the rest is read on: .Xr's two,
    .In's one, .Es's two, after which .En is called
  - .Pf's prefix, the macro it calls after it with no space between
  - .Ap and .Ns take none
  - a macro of no words given some, and .Sm given more than its one: what
    is past is kept as read, and said where it begins; after .Sm off, no
    space comes before a node
  - a macro of at least one word given none is kept, and said; .An's flag
    stands for its words
  - a macro that is not parsed reads a macro's name as a word
*/
bool
d_tests_mdoc_macros_words(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Xr mandoc 1 2 3\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Xr text'mandoc' "
                                         "text'1' -element text'2' text'3' "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".In stdio.h more\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:In "
                                         "text'stdio.h' -element text'more' "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Es ( ) En text\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Es text'(' "
                                         "text')' -element +block:En "
                                         "+body:En text'text' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Pf $ Ar name\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Pf text'$' "
                                         "-element +element:Ar{N} text'name' "
                                         "-element -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar a Ns b Ap s\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Ar text'a' "
                                         "-element +element:Ns -element "
                                         "text'b'{N} +element:Ap{N} -element "
                                         "text's'{N} -document",
                                         ""));

    // past a count, kept and said
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Pp words\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Pp "
                                         "text'words' -element -document",
                                         "1:5:ignored"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Sm off on\n.Sm on\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Sm text'off' "
                                         "text'on' -element +element:Sm{N} "
                                         "text'on'{N} -element -document",
                                         "1:9:ignored"));

    // at least one word, given none; .An's flag in their place
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ad\n.Em Ar x\n.An -split\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Ad -element "
                                         "+element:Em -element +element:Ar "
                                         "text'x' -element +element:An "
                                         "+argument:An-split -argument "
                                         "-element -document",
                                         "1:1:empty 2:1:empty"));

    // a macro that is not parsed calls nothing
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Dd Ar x\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Dd text'Ar' "
                                         "text'x' -element -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_macros_calls
  The macros a parsed line calls.
  Tests the following:
  - each callable macro's name calls it, the macro before it ending there
  - a macro that is not callable is a word, and \& before a name makes it
    one
  - a quoted name calls its macro as an unquoted one does: roff's quotes
    group words, and mdoc reads the words
  - a line whose macro is not parsed calls nothing
  - a name no language has: its line an element of its own, and said
*/
bool
d_tests_mdoc_macros_calls(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op Fl a Ar file\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "+element:Fl text'a' -element "
                                         "+element:Ar text'file' -element "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op Sh x\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'Sh' text'x' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op \\&Fl x\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'Fl' text'x' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op \"Fl\" x\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "+element:Fl text'x' -element "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Nd Fl x\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Nd +body:Nd "
                                         "text'Fl' text'x' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Xy a b\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Xy text'a' "
                                         "text'b' -element -document",
                                         "1:1:unknown"));

    return true;
}
