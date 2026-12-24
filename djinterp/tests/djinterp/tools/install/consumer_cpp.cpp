/*******************************************************************************
* djinterp [tools]                                              consumer_cpp.cpp
*
*   A C++ program against an installed djinterp: the C++ library's own objects,
* a C core under a C++ face, and types that are headers alone.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/tools/install/consumer_cpp.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <iostream>  // std::cerr
#include <string>    // std::string
// djinterp
#include <djinterp/cpp/container/buffer/text_buffer.hpp>
#include <djinterp/cpp/util/git.hpp>
// re_std
#include <re_std/cpp/optional/optional.hpp>


int
main()
{
    int failed = 0;

    // cpp
    djinterp::git::commit_log log;
    djinterp::git::commit     commit;

    log.push_back(commit);

    if (log.size() != 1u)
    {
        ++failed;
        std::cerr << "consumer_cpp: the log's size\n";
    }

    // a class that is all header
    djinterp::container::DTextBuffer buffer;

    buffer.append("djin");
    buffer.append("terp");

    if (std::string(buffer.data(), buffer.size()) != "djinterp")
    {
        ++failed;
        std::cerr << "consumer_cpp: the buffer's text\n";
    }

    const re_std::optional<int> seven(7);

    if (*seven != 7)
    {
        ++failed;
        std::cerr << "consumer_cpp: the optional's value\n";
    }

    return (failed == 0) ? 0 : 1;
}
