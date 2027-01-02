/*******************************************************************************
* djinterp [text]                                text_template_tests_linkage.cpp
*
*   The text template suite, block "linkage", its C++ half: a C++ unit that
* calls the C library through text_template.h and nothing else. It links only if
* the header gives its functions C linkage, so that the names this unit asks for
* are the ones text_template.c defines; the C half,
* text_template_tests_linkage.c, checks the text it makes.
*
*
* requires:  C++98
* path:      /tests/djinterp/c/text/text_template_tests_linkage.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./text_template_tests.h"  // corresponding header
// std
#include <cstddef>  // std::size_t, NULL
// djinterp
#include "../../../../inc/djinterp/c/text/text_template.h"  // dj_text_template


/*
d_tests_text_template_cpp_render
  A template made, one string bound, "Hello, {name}!" rendered and the template
freed, each through the header as C++ reads it.
*/
int
d_tests_text_template_cpp_render(
    char*       _buffer,
    std::size_t _size
)
{
    struct dj_text_template* tmpl = d_text_template_new_with_markers("{",
                                                                     "}");

    if (tmpl == NULL)
    {
        return static_cast<int>(D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED);
    }

    enum dj_text_template_error result = d_text_template_bind_string(tmpl,
                                                                     "name",
                                                                     "C++");

    if (result == D_TEXT_TEMPLATE_SUCCESS)
    {
        result = d_text_template_render(tmpl,
                                        "Hello, {name}!",
                                        _buffer,
                                        _size);
    }

    d_text_template_free(tmpl);

    return static_cast<int>(result);
}
