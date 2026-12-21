/*******************************************************************************
* djinterp [desc]                                              desc_talk_cpp.cpp
*
*   The stack through desc's C++ face, a line at a time. --british speaks
* DBritishEnglish (its number_write overridden in C++); --words writes values
* in words; --named prefers en::stack::cl_named, a construction handle.
*   usage:   desc_talk_cpp   [--british] [--words] [--named] [--echo]
*                            < SENTENCES
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/desc/probe/desc_talk_cpp.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstdio>    // std::printf, std::fprintf, stderr
#include <cstring>   // std::strcmp
#include <iostream>  // std::cin
#include <string>    // std::string, std::getline
// djinterp
#include "djinterp/cpp/desc/desc_session.hpp"               // desc's C++ face
#include "djinterp/cpp/desc/desc_en.hpp"                    // English, in C++
#include "djinterp/cpp/container/stack/min_stack_desc.hpp"  // the stack


using namespace djinterp::desc;

/*
main
  The options are read, then each line of standard input is run as
sentences to the stack through the face, its replies written back indented.
*/
int
main(
    int    argc,
    char** argv
)
{
    DEnglish                    english;
    DBritishEnglish             british;
    const DLanguage*            language = &english;
    DStyle                      style;
    DPreferences<lang::english> named(en::stack::cl_named);
    std::string                 line;
    int                         i;

    // each argument
    for (i = 1; i < argc; ++i)
    {
        // --british
        if (std::strcmp(argv[i],
                        "--british") == 0)
        {
            language = &british;
        }
        else if (std::strcmp(argv[i],
                             "--words") == 0)
        {
            (void)style.values(DNumbers::words);
        }
        else if (std::strcmp(argv[i],
                             "--named") == 0)
        {
            (void)style.prefer(named);
        }
        else if (std::strcmp(argv[i],
                             "--echo") == 0)
        {
            (void)style.echo(true);
        }
        else
        {
            std::fprintf(stderr,
                         "usage: desc_talk_cpp [--british] [--words] "
                         "[--named] [--echo]\n");

            return 2;
        }
    }

    DSession        session(*language);
    DMinStackDesc   stack(session);

    std::printf("(%s; %s)\n",
                session.summary().c_str(),
                language->summary().c_str());

    // each line on stdin
    while (std::getline(std::cin,
                        line))
    {
        DLines lines;

        // an empty line
        if (line.empty())
        {
            continue;
        }

        std::printf("> %s\n",
                    line.c_str());
        (void)session.run(line,
                          stack.receiver(),
                          style,
                          lines);
        std::printf("   %s\n",
                    lines.joined().c_str());
    }

    return 0;
}
