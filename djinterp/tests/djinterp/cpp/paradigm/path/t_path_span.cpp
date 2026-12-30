/*******************************************************************************
* djinterp [paradigm]                                            t_path_span.cpp
*
* path_span, the C++ face of the generic path, at every level from C++98: the
* same grammars the C test reads by.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/paradigm/path/t_path_span.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.21
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/cpp/paradigm/path/path_span.hpp"  // the header under test
#include <cstdio>  // std::printf
#include <string>  // std::string


static int g_checks = 0, g_failed = 0;
// D_PATH_CHECK
//   macro: one check, counted, and printed with its name and line when it
// fails.
#define D_PATH_CHECK(c, what)                                                  \
    do                                                                         \
    {                                                                          \
        g_checks++;                                                            \
        if (!(c))                                                              \
        {                                                                      \
            g_failed++;                                                        \
            std::printf("FAIL %s (line %d)\n", what, __LINE__);                \
        }                                                                      \
    } while (0)

static const dj_path_grammar posix_g = { "/",
                                         '/',
                                         NULL,
                                         NULL,
                                         D_PATH_GRAMMAR_DOT_LABELS };
static const dj_path_grammar tree_g  = { ".", '.', NULL, NULL, 0u };

/*
main
  Each answer of a path span, checked in turn; 0 when each holds.
*/
int
main()
{
    const djinterp::DPathSpan p("/usr//local/./lib/../bin",
                                posix_g);
    std::string labels;

    for (djinterp::DPathSpan::const_iterator it = p.begin();
         it != p.end();
         ++it)
    {
        labels += std::string(it->text,
                              it->length) + "|";
    }
    D_PATH_CHECK(labels == "usr|local|.|lib|..|bin|",
                 "iterates every label, none empty");
    D_PATH_CHECK(( (p.level() == 6) &&
                   (p.anchored()) ),
                 "level and anchor");
    D_PATH_CHECK(p.str() == "/usr/local/bin",
                 "str: rendered");
    D_PATH_CHECK(p.parent().str() == "/usr/local",
                 "parent");
    D_PATH_CHECK(p.join(djinterp::DPathSpan("../sbin",
                                            posix_g)) == "/usr/local/sbin",
                 "join");
    D_PATH_CHECK(p.starts_with(djinterp::DPathSpan("/usr",
                                                   posix_g)),
                 "starts_with");
    D_PATH_CHECK(p.meet(djinterp::DPathSpan("usr",
                                            posix_g)) == D_PATH_SPAN_NO_MEET,
                 "no meet across anchors");
    {
        const djinterp::DPathSpan t("0.3.1",
                                    tree_g);
        std::size_t n = 0;
#if __cplusplus >= 201103L
        for (const dj_path_label& l : t)
        {
            n += l.length;
        }
#else
        for (djinterp::DPathSpan::const_iterator it = t.begin();
             it != t.end();
             it++)
        {
            n += it->length;
        }
#endif
        D_PATH_CHECK(( (n == 3)          &&
                       (t.level() == 3)  &&
                       (t.parent().str() == "0.3") ),
                     "a tree's path");
    }
    D_PATH_CHECK(( (djinterp::DPathSpan().level() == 0) &&
                   (djinterp::DPathSpan().str().empty()) ),
                 "the empty span");
    std::printf("t_path_span.cpp: %d checks, %d failed\n",
                g_checks,
                g_failed);

    return g_failed != 0;
}
