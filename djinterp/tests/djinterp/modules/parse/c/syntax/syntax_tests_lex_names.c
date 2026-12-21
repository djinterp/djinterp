/*******************************************************************************
* djinterp [parse.syntax]                               syntax_tests_lex_names.c
*
* Parse's syntax suite, block "lex", in a unit of its own: the token kinds'
* header read where a platform's header has defined the lists' names as
* macros, as windows.h defines ERROR.  Every form the header gives a list
* meets one such name, so a form that hands a name on to a second macro,
* which expands it, fails to build here.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/syntax/syntax_tests_lex_names.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
*                                                            revised: 2026.12.21
*******************************************************************************/

// windows.h's own, as it defines them (wingdi.h, winnt.h, minwindef.h)
#define ERROR     0
#define DELETE    (0x00010000L)
#define IN
#define OUT
#define OPTIONAL
#define CONST     const
#define VOID      void

// one of the lists' names for each of the header's eight forms: the class,
// punctuator and keyword forms of each language, over the shared list, and
// the keyword form over each language's own list; ERROR, above, is a class
#define DOT          0
#define KW_CONST     0
#define KW_RESTRICT  0
#define RAW_STRING   0
#define SCOPE        0
#define KW_DELETE    0

// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/lex/lex_token.h"  // dj_token_kind_tagged


#undef ERROR
#undef DELETE
#undef IN
#undef OUT
#undef OPTIONAL
#undef CONST
#undef VOID
#undef DOT
#undef KW_CONST
#undef KW_RESTRICT
#undef RAW_STRING
#undef SCOPE
#undef KW_DELETE

#include "./syntax_tests.h"  // corresponding header

/*
d_tests_syntax_lex_names
  The tagged kinds where a platform defines the lists' names.
  Tests the following:
  - the header builds with those names defined, as this unit's first lines
    define them before it
  - each tagged kind is the neutral kind of the same name, in each form:
    ERROR, DOT and KW_CONST in both languages, KW_RESTRICT in C, and
    RAW_STRING, SCOPE and KW_DELETE in C++
*/
bool
d_tests_syntax_lex_names(void)
{
    // pairs
    //   constant: each tagged kind, by its name after D_TOKEN_, beside the
    //   neutral kind of that name, both held as int before they meet, since
    //   MSVC 19.44 warns (C5287) on an operator between two enumerations'
    //   constants even where each operand is cast to int.
    static const struct
    {
        const char* name;
        int         tagged;
        int         neutral;
    } pairs[] =
    {
        { "C_ERROR",        D_TOKEN_C_ERROR,        D_TOKEN_ERROR       },
        { "CPP_ERROR",      D_TOKEN_CPP_ERROR,      D_TOKEN_ERROR       },
        { "C_DOT",          D_TOKEN_C_DOT,          D_TOKEN_DOT         },
        { "CPP_DOT",        D_TOKEN_CPP_DOT,        D_TOKEN_DOT         },
        { "C_KW_CONST",     D_TOKEN_C_KW_CONST,     D_TOKEN_KW_CONST    },
        { "CPP_KW_CONST",   D_TOKEN_CPP_KW_CONST,   D_TOKEN_KW_CONST    },
        { "C_KW_RESTRICT",  D_TOKEN_C_KW_RESTRICT,  D_TOKEN_KW_RESTRICT },
        { "CPP_RAW_STRING", D_TOKEN_CPP_RAW_STRING, D_TOKEN_RAW_STRING  },
        { "CPP_SCOPE",      D_TOKEN_CPP_SCOPE,      D_TOKEN_SCOPE       },
        { "CPP_KW_DELETE",  D_TOKEN_CPP_KW_DELETE,  D_TOKEN_KW_DELETE   }
    };

    // each tagged kind is the neutral kind of its name
    for (size_t i = 0u; i < (sizeof(pairs) / sizeof(pairs[0])); ++i)
    {
        // a pair that differs is named before its check fails
        if (pairs[i].tagged != pairs[i].neutral)
        {
            D_TEST_NOTE("D_TOKEN_%s is not the neutral kind of its name",
                        pairs[i].name);
        }

        D_TEST_REQUIRE(pairs[i].tagged == pairs[i].neutral);
    }

    return true;
}
