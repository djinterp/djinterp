/*******************************************************************************
* djinterp [desc]                               desc_session_tests_min_stack.cpp
*
*   Tests of the stack through desc's C++ face: DMinStackDesc, and the
* conversation the C tests hold, in English, held twice - once through the C
* API, once through the face - with every line compared.
* The face adds no algorithm, so the two must agree to the character; this is
* the test that says they do.
*
*
* path:      /tests/djinterp/cpp/desc/desc_session_tests_min_stack.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.18
*******************************************************************************/
#include "./desc_session_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::strlen
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/desc/desc_session.hpp"  // DSession
#include "../../../../inc/djinterp/cpp/desc/desc_en.hpp"       // english
#include "../../../../inc/djinterp/cpp/container/stack/min_stack_desc.hpp"  // the stack


using namespace djinterp::desc;

namespace
{
// a conversation, every kind of exchange the stack has
const char* const CONVERSATION[] =
{
    "describe the stack", "push 5", "push 3, 8 and 13", "what is on top?",
    "how many numbers are on the stack?", "is the stack empty?",
    "is 8 on the stack?", "is 9 on top?", "describe the stack", "pop",
    "pop two numbers", "what is on the stack?", "psh 5", "pop 2 nubmers",
    "is the stack emty?", "push the frobnicator", "please push 1.5",
    "pop 9 numbers", "pop 2", "push twenty-one onto the stack",
    "Push 1,234 onto the stack.", "push 3; pop", "push 3. pop.",
    "clear the stack", "pop", "is the stack empty?", D_NULLPTR
};

extern "C"
{
    // d_tests_desc_c_put
    //   function: the C API's put, adding each line to a std::string.
    static int
    d_tests_desc_c_put(
        void*       _context,
        const char* _text,
        std::size_t _size
    )
    {
        std::string* heard = static_cast<std::string*>(_context);

        // a line break between lines
        if (!heard->empty())
        {
            *heard += '\n';
        }

        heard->append(_text,
                      _size);

        return 0;
    }
}

/**
 * @brief A conversation through the C API, one entry per sentence.
 *
 * @param[in] _language      the language.
 * @param[in] _conversation  the sentences, ended by `NULL`.
 * @param[in] _echo          whether each sentence is echoed before its reply.
 * @return what was said back to each sentence.
 */
std::vector<std::string>
converse_in_c(
    const ::dj_desc_language& _language,
    const char* const*        _conversation,
    bool                      _echo
)
{
    std::vector<std::string>    heard;
    struct dj_desc*             session = ::d_desc_new(&_language);
    struct dj_min_stack_desc*   stack   = ::d_min_stack_desc_new(session);
    struct dj_desc_style        style;  // filled before it is read
    std::size_t                 i;

    ::d_desc_style_init(&style);
    style.echo = _echo ? 1u : 0u;

    // each sentence, in C
    for (i = 0; _conversation[i] != D_NULLPTR; ++i)
    {
        std::string said;

        (void)::d_desc_converse(session,
                                _conversation[i],
                                std::strlen(_conversation[i]),
                                ::d_min_stack_desc_receiver(stack),
                                &style,
                                &d_tests_desc_c_put,
                                &said);
        heard.push_back(said);
    }

    ::d_min_stack_desc_free(stack);
    ::d_desc_free(session);

    return heard;
}

/**
 * @brief A conversation through the face, one entry per sentence.
 *
 * @param[in] _language      the language.
 * @param[in] _conversation  the sentences, ended by `NULL`.
 * @param[in] _echo          whether each sentence is echoed before its reply.
 * @return what was said back to each sentence.
 */
std::vector<std::string>
converse_in_cpp(
    const ::dj_desc_language& _language,
    const char* const*        _conversation,
    bool                      _echo
)
{
    std::vector<std::string> heard;
    DSession                 session(_language);
    DMinStackDesc            stack(session);
    DStyle                   style;
    std::size_t              i;

    (void)style.echo(_echo);

    // each sentence, in C++
    for (i = 0; _conversation[i] != D_NULLPTR; ++i)
    {
        DLines lines;

        (void)session.run(_conversation[i],
                          stack.receiver(),
                          style,
                          lines);
        heard.push_back(lines.joined());
    }

    return heard;
}

}  // namespace


//==============================================================================
// 1.  THE STACK THROUGH THE FACE
//==============================================================================

/*
d_tests_desc_stack_face
  The minimum stack through the face.
  Tests the following:
  - a stack is made, spoken to and described
  - a stack of no session accepts nothing
*/
static void
d_tests_desc_stack_face(
    struct dj_test_suite* _suite
)
{
    DSession        session(english());
    DMinStackDesc   stack(session);
    DLines          lines;

    (void)d_test_suite_test(_suite,
                            "a stack is made, spoken to and "
                            "described");

    D_TEST_CHECK(_suite,
                 ( (stack.is_open()) &&
                   (stack.count() == 0u) ));
    D_TEST_CHECK(_suite,
                 session.run("push 3, 8 and 13",
                             stack.receiver(),
                             DStyle(),
                             lines) == 0);
    D_TEST_CHECK(_suite,
                 ( (stack.count() == 3u) &&
                   (stack.stack() !=
                    D_NULLPTR) ));
    D_TEST_CHECK_TEXT(_suite,
                      "described",
                      d_test_text_cstr(session.say(stack.describe()).c_str()),
                      d_test_text_cstr("The stack holds three numbers: 13, "
                                       "8, and 3; 13 is on top."));

    (void)d_test_suite_test(_suite,
                            "a stack of no session accepts nothing");
    {
        DSessionView    none(D_NULLPTR);
        DMinStackDesc   closed(none);
        DReport         report = session.read("pop");

        D_TEST_CHECK(_suite,
                     ( (!closed.is_open())     &&
                       (closed.count() == 0u)  &&
                       (closed.receiver().accept == D_NULLPTR) ));
        (void)session.offer(report,
                            closed.receiver());
        D_TEST_CHECK(_suite,
                     report.status() == DStatus::bad_argument);
        D_TEST_CHECK(_suite,
                     stack.count() == 3u);
    }

    return;
}


//==============================================================================
// 2.  PARITY
//==============================================================================

/**
 * @brief One language's conversation, plain and echoed, through C and the face:
 *        each line the same in both.
 *
 * @param[in,out] _suite         the suite the checks are counted in.
 * @param[in]     _language      the language.
 * @param[in]     _conversation  the lines said, NULL-ended.
 * @param[in]     _plain         the test's name, plain.
 * @param[in]     _echoed        its name, echoed.
 */
static void
d_tests_desc_stack_parity_in(
    struct dj_test_suite*     _suite,
    const ::dj_desc_language& _language,
    const char* const*        _conversation,
    const char*               _plain,
    const char*               _echoed
)
{
    // without echo, and with
    for (int echo = 0; echo < 2; ++echo)
    {
        std::vector<std::string> in_c   = converse_in_c(_language,
                                                        _conversation,
                                                        echo != 0);
        std::vector<std::string> in_cpp = converse_in_cpp(_language,
                                                          _conversation,
                                                          echo != 0);
        std::size_t              i;

        (void)d_test_suite_test(_suite,
                                echo ? _echoed : _plain);

        D_TEST_CHECK(_suite,
                     in_c.size() == in_cpp.size());

        // each line, alike
        for (i = 0;
             ( (i < in_c.size()) &&
               (i < in_cpp.size()) );
             ++i)
        {
            D_TEST_CHECK(_suite,
                         !in_c[i].empty());
            D_TEST_CHECK_TEXT(_suite,
                              _conversation[i],
                              d_test_text_cstr(in_cpp[i].c_str()),
                              d_test_text_cstr(in_c[i].c_str()));
        }
    }

    return;
}

/*
d_tests_desc_stack_parity
  The face and C, line for line.
  Tests the following:
  - d_tests_desc_stack_parity_in
*/
static void
d_tests_desc_stack_parity(
    struct dj_test_suite* _suite
)
{
    d_tests_desc_stack_parity_in(_suite,
                                 english(),
                                 CONVERSATION,
                                 "the face says what C says, line for "
                                 "line",
                                 "the face says what C says, echoed");

    return;
}


//==============================================================================
// 3.  THE SECTION
//==============================================================================

/*
d_tests_desc_stack
  The minimum stack's C++ section of the suite.
  Tests the following:
  - d_tests_desc_stack_face
  - d_tests_desc_stack_parity
*/
void
d_tests_desc_stack(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "DMinStackDesc");
    d_tests_desc_stack_face(_suite);
    d_tests_desc_stack_parity(_suite);

    return;
}
