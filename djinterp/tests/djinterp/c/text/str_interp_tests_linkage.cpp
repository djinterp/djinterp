/*******************************************************************************
* djinterp [text]                                   str_interp_tests_linkage.cpp
*
*   The str_interp suite, block "linkage", its C++ half: a C++ unit that calls
* the C library through str_interp.h and nothing else. It links only if the
* header gives its functions C linkage, so that the names this unit asks for are
* the ones str_interp.c defines; the C half, str_interp_tests_linkage.c, checks
* the text it makes.
*
*
* requires:  C++98
* path:      /tests/djinterp/c/text/str_interp_tests_linkage.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./str_interp_tests.h"                          // corresponding header
// std
#include <cstddef>  // std::size_t, NULL
// djinterp
#include "../../../../inc/djinterp/c/text/str_interp.h"  // dj_str_interp_context


/*
d_tests_str_interp_cpp_interp
  A context made, one specifier added, "Hello, %who!" interpolated and the
context freed, each through the header as C++ reads it.
*/
int
d_tests_str_interp_cpp_interp(
    char*       _buffer,
    std::size_t _size
)
{
    struct dj_str_interp_context* context = d_str_interp_context_new();

    if (context == NULL)
    {
        return static_cast<int>(D_STR_INTERP_ERROR_ALLOCATION_FAILED);
    }

    enum dj_str_interp_error result = d_str_interp_add_specifier(context,
                                                                 "%who",
                                                                 "C++");

    if (result == D_STR_INTERP_SUCCESS)
    {
        result = d_str_interp(context,
                              _buffer,
                              _size,
                              "Hello, %who!");
    }

    d_str_interp_context_free(context);

    return static_cast<int>(result);
}
