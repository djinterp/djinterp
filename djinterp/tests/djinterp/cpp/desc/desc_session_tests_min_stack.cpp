/*******************************************************************************
* djinterp [desc]                               desc_session_tests_min_stack.cpp
*
*   Tests of the stack through desc's C++ face: DMinStackDesc, and the
* conversation the C tests hold, in English, held twice - once through the C
* API, once through the face - with every line compared; and two stacks
* offered as a group, asking which is meant, held twice the same way, with
* the face's clarify settings and a C++ receiver's called() (DS96 A); and the
* face's folding, a reading's said, and a style's named and unfold (DS137 C,
* DS139 C); and the face's reading and its tables (DS142 C, DS147 A).
* The face adds no algorithm, so the two must agree to the character; this is
* the test that says they do.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/desc/desc_session_tests_min_stack.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.23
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

// two stacks offered as a group (DS92 A to DS96 A): named by answers, then
// asked about, answered for each, and confirmed
const char* const CONVERSATION_TWO[] =
{
    "call the stack todo", "the first", "call the stack chores", "the second",
    "push 3 and 4 onto todo", "push 5 onto chores", "how big is that?",
    "the second", "which one?", "how big is it?", "how big are they?",
    "clear them", "no", "pop that", "both", "todo", "describe todo",
    "pop it", "never mind", "is chores empty?", D_NULLPTR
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

/**
 * @brief Two stacks' conversation through the C API's group, one entry per
 *        sentence.
 *
 * @param[in] _language      the language.
 * @param[in] _conversation  the sentences, ended by `NULL`.
 * @param[in] _clarify       D_DESC_CLARIFY_OFF or D_DESC_CLARIFY_ASK.
 * @param[in] _list          the session's clarify_list.
 * @return what was said back to each sentence.
 */
std::vector<std::string>
converse_two_in_c(
    const ::dj_desc_language& _language,
    const char* const*        _conversation,
    unsigned                  _clarify,
    unsigned                  _list
)
{
    std::vector<std::string>         heard;
    struct dj_desc*                  session = ::d_desc_new(&_language);
    struct dj_min_stack_desc*        first   = ::d_min_stack_desc_new(session);
    struct dj_min_stack_desc*        second  = ::d_min_stack_desc_new(session);
    const struct dj_desc_receiver*   group[2];
    struct dj_desc_style             style;  // filled before it is read
    std::size_t                      i;

    group[0] = ::d_min_stack_desc_receiver(first);
    group[1] = ::d_min_stack_desc_receiver(second);
    ::d_desc_style_init(&style);
    (void)::d_desc_set_clarify(session,
                               _clarify);
    (void)::d_desc_set_clarify_list(session,
                                    _list);

    // each sentence, in C
    for (i = 0; _conversation[i] != D_NULLPTR; ++i)
    {
        std::string said;

        (void)::d_desc_converse_group(session,
                                      _conversation[i],
                                      std::strlen(_conversation[i]),
                                      group,
                                      2u,
                                      &style,
                                      &d_tests_desc_c_put,
                                      &said);
        heard.push_back(said);
    }

    ::d_min_stack_desc_free(second);
    ::d_min_stack_desc_free(first);
    ::d_desc_free(session);

    return heard;
}

/**
 * @brief Two stacks' conversation through the face's group, one entry per
 *        sentence.
 *
 * @param[in] _language      the language.
 * @param[in] _conversation  the sentences, ended by `NULL`.
 * @param[in] _clarify       D_DESC_CLARIFY_OFF or D_DESC_CLARIFY_ASK.
 * @param[in] _list          the session's clarify_list.
 * @return what was said back to each sentence.
 */
std::vector<std::string>
converse_two_in_cpp(
    const ::dj_desc_language& _language,
    const char* const*        _conversation,
    unsigned                  _clarify,
    unsigned                  _list
)
{
    std::vector<std::string>                 heard;
    DSession                                 session(_language);
    DMinStackDesc                            first(session);
    DMinStackDesc                            second(session);
    std::vector<const ::dj_desc_receiver*>   group;
    DStyle                                   style;
    std::size_t                              i;

    group.push_back(&first.receiver());
    group.push_back(&second.receiver());
    (void)session.set_clarify(_clarify);
    (void)session.set_clarify_list(_list);

    // each sentence, in C++
    for (i = 0; _conversation[i] != D_NULLPTR; ++i)
    {
        DLines lines;

        (void)session.run(_conversation[i],
                          group,
                          style,
                          lines);
        heard.push_back(lines.joined());
    }

    return heard;
}

// DLamp
//   class: a C++ receiver that takes every reading, saying nothing; with an
// adjective, a question calls it "the ADJECTIVE lamp" (called()), else by its
// kind and place. A name would need a lexicon's entry for desc to write it.
class DLamp : public DReceiver
{
public:
    /**
     * @brief A lamp, called "the _call lamp" where _call is not "".
     *
     * @param[in] _call  an adjective the core knows; "" for none.
     */
    explicit
    DLamp(
        const std::string& _call
    )
        : DReceiver("lamp"),
          m_call(_call),
          m_taken(0)
    {}

    /**
     * @brief How many readings it has acted on.
     *
     * @return the count.
     */
    int
    taken() const D_NOEXCEPT
    {
        return m_taken;
    }

    /**
     * @brief (np lamp (det the) (adj CALL)), made in the session's scratch;
     *        empty for none.
     *
     * @param[in,out] _session  the session.
     * @return the term.
     */
    DTerm
    called(
        DSessionView& _session
    ) D_OVERRIDE
    {
        return m_call.empty() ? DTerm()
                              : _session.term("(np lamp (det the) (adj " +
                                              m_call + "))");
    }

protected:
    /**
     * @brief Takes every reading; counts those it acts on.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _meaning  the reading's meaning.
     * @param[in]     _dry      true when only asked whether it would.
     * @param[in,out] _reply    its reply.
     * @return DStatus::ok.
     */
    DStatus::value
    accept(
        DSessionView& _session,
        const DTerm&  _meaning,
        bool          _dry,
        DReply&       _reply
    ) D_OVERRIDE
    {
        (void)_session;
        (void)_meaning;
        (void)_reply;

        // acted on, not only asked
        if (!_dry)
        {
            ++m_taken;
        }

        return DStatus::ok;
    }

private:
    std::string m_call;
    int         m_taken;
};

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
// 3.  A GROUP, THROUGH THE FACE (DS96 A)
//==============================================================================

/*
d_tests_desc_stack_group
  Two stacks as a group, through the face and through C.
  Tests the following:
  - asking which is meant, the face says what C says, line for line
  - answering a question for each below three, the same
  - refusing what more than one would take, the same
  - the face's group asks, and names the stack the answer chose
*/
static void
d_tests_desc_stack_group(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char* name;
        unsigned    clarify;
        unsigned    list;
    } WAYS[] =
    {
        { "asking which is meant, the face says what C says, line for "
          "line", D_DESC_CLARIFY_ASK, 0u },
        { "answering a question for each below three, the same",
          D_DESC_CLARIFY_ASK, 3u },
        { "refusing what more than one would take, the same",
          D_DESC_CLARIFY_OFF, 0u }
    };
    std::size_t w;

    // each way of asking
    for (w = 0; w < sizeof(WAYS) / sizeof(WAYS[0]); ++w)
    {
        std::vector<std::string> in_c   = converse_two_in_c(english(),
                                                            CONVERSATION_TWO,
                                                            WAYS[w].clarify,
                                                            WAYS[w].list);
        std::vector<std::string> in_cpp =
            converse_two_in_cpp(english(),
                                CONVERSATION_TWO,
                                WAYS[w].clarify,
                                WAYS[w].list);
        std::size_t              i;

        (void)d_test_suite_test(_suite,
                                WAYS[w].name);

        D_TEST_CHECK(_suite,
                     in_c.size() == in_cpp.size());

        // each line, alike
        for (i = 0;
             ( (i < in_c.size()) &&
               (i < in_cpp.size()) );
             ++i)
        {
            D_TEST_CHECK_TEXT(_suite,
                              CONVERSATION_TWO[i],
                              d_test_text_cstr(in_cpp[i].c_str()),
                              d_test_text_cstr(in_c[i].c_str()));
        }
    }

    (void)d_test_suite_test(_suite,
                            "the face's group asks, and names the stack "
                            "the answer chose");
    {
        std::vector<std::string> heard =
            converse_two_in_cpp(english(),
                                CONVERSATION_TWO,
                                D_DESC_CLARIFY_ASK,
                                0u);

        D_TEST_CHECK(_suite,
                     heard.size() == 20u);

        // the question, the answer's act, and "which one?"
        if (heard.size() == 20u)
        {
            D_TEST_CHECK_TEXT(_suite,
                              "asked",
                              d_test_text_cstr(heard[0].c_str()),
                              d_test_text_cstr("Do you mean the first stack "
                                               "or the second stack?"));
            D_TEST_CHECK_TEXT(_suite,
                              "the second, by name",
                              d_test_text_cstr(heard[6].c_str()),
                              d_test_text_cstr("Do you mean todo or "
                                               "chores?"));
            D_TEST_CHECK_TEXT(_suite,
                              "which one",
                              d_test_text_cstr(heard[8].c_str()),
                              d_test_text_cstr("I mean chores."));
        }
    }

    return;
}

/*
d_tests_desc_stack_clarify
  The face's clarify settings, and a C++ receiver's called().
  Tests the following:
  - clarify and clarify_list start as desc's knobs say, and refuse what
    they do not hold
  - a C++ receiver's called() names it in the question; without one, its
    kind and place
*/
static void
d_tests_desc_stack_clarify(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "clarify and clarify_list start as desc's "
                            "knobs say, and refuse what they do not hold");
    {
        DSession     session(english());
        DSessionView none(D_NULLPTR);

        D_TEST_CHECK(_suite,
                     ( (session.clarify() == D_CFG_DESC_CLARIFY)            &&
                       (session.clarify_list() == D_CFG_DESC_CLARIFY_LIST) ));
        D_TEST_CHECK(_suite,
                     ( (session.set_clarify(D_DESC_CLARIFY_ASK) == 0)  &&
                       (session.clarify() == D_DESC_CLARIFY_ASK)       &&
                       (session.set_clarify(7u) ==
                        DStatus::bad_argument)                         &&
                       (session.clarify() == D_DESC_CLARIFY_ASK) ));
        D_TEST_CHECK(_suite,
                     ( (session.set_clarify_list(3u) == 0)  &&
                       (session.clarify_list() == 3u)       &&
                       (session.set_clarify_list(256u) ==
                        DStatus::bad_argument)              &&
                       (session.clarify_list() == 3u) ));
        D_TEST_CHECK(_suite,
                     ( (none.clarify() == D_DESC_CLARIFY_OFF)  &&
                       (none.clarify_list() == 0u)             &&
                       (none.set_clarify(D_DESC_CLARIFY_ASK) ==
                        DStatus::bad_argument) ));
        D_TEST_CHECK_TEXT(_suite,
                          "asked, by name",
                          d_test_text_cstr(DStatus::name(DStatus::asked)),
                          d_test_text_cstr("asked"));
    }

    (void)d_test_suite_test(_suite,
                            "a C++ receiver's called() names it in the "
                            "question; without one, its kind and place");
    {
        DSession                session(english());
        DLamp                   amber("big");
        DLamp                   blue("small");
        DLamp                   plain("");
        DLamp                   other("");
        std::vector<DReceiver*> named;
        std::vector<DReceiver*> unnamed;
        DReport                 report = session.read("pop");
        DReply                  reply;

        named.push_back(&amber);
        named.push_back(&blue);
        unnamed.push_back(&plain);
        unnamed.push_back(&other);
        (void)session.set_clarify(D_DESC_CLARIFY_ASK);

        reply = session.offer(report,
                              named);
        D_TEST_CHECK(_suite,
                     ( (report.status() == DStatus::asked)  &&
                       (reply.count() == 1u)                &&
                       (amber.taken() == 0)                 &&
                       (blue.taken() == 0) ));
        D_TEST_CHECK_TEXT(_suite,
                          "named",
                          d_test_text_cstr(
                              session.say_led(reply,
                                              0u,
                                              DStyle()).c_str()),
                          d_test_text_cstr("Do you mean the big lamp or the "
                                           "small lamp?"));

        report = session.read("never mind");
        reply  = session.offer(report,
                               named);
        D_TEST_CHECK(_suite,
                     ( (report.status() == DStatus::ok)  &&
                       (amber.taken() == 0)              &&
                       (blue.taken() == 0) ));

        report = session.read("pop");
        reply  = session.offer(report,
                               unnamed);
        D_TEST_CHECK_TEXT(_suite,
                          "by kind and place",
                          d_test_text_cstr(
                              session.say_led(reply,
                                              0u,
                                              DStyle()).c_str()),
                          d_test_text_cstr("Do you mean the first lamp or "
                                           "the second lamp?"));
    }

    return;
}


//==============================================================================
// 4.  ONE MEANING FOR EACH FACT (DS137 C, DS139 C)
//==============================================================================

/*
d_tests_desc_stack_fold
  The face's folding: fold and set_fold, a DReport's said, fact, and a
DStyle's named and unfold.
  Tests the following:
  - a session folds as D_CFG_DESC_FOLD says, and set_fold sets it; a view of
    no session does not fold
  - "is there a 5 on the stack?" read: its reading the fact's, its said the
    variant's, and fact of said its reading
  - a style with unfold says "There are two numbers on the stack."; without,
    "The stack holds two numbers."
  - a style's named is DNamed's
*/
static void
d_tests_desc_stack_fold(
    struct dj_test_suite* _suite
)
{
    static const char* const unfold[] = { "container.stack:holds.there",
                                          D_NULLPTR };

    (void)d_test_suite_test(_suite,
                            "the face's folding, a reading's said, fact, and "
                            "a style's named and unfold (DS137 C, DS139 C)");
    {
        DSession      session(english());
        DMinStackDesc stack(session);
        DSessionView  none(D_NULLPTR);
        DLines        folded;
        DLines        unfolded;
        DStyle        style;

        D_TEST_CHECK(_suite,
                     ( (session.fold() == (D_CFG_DESC_FOLD != 0))  &&
                       (session.set_fold(false) == 0)              &&
                       (!session.fold())                           &&
                       (session.set_fold(true) == 0)               &&
                       (session.fold())                            &&
                       (!none.fold())                              &&
                       (none.set_fold(true) ==
                        DStatus::bad_argument) ));

        DReport report = session.read("is there a 5 on the stack?");
        D_TEST_CHECK_TEXT(_suite,
                          "folded",
                          d_test_text_cstr(report.reading().write().c_str()),
                          d_test_text_cstr("(question (clause hold (subj (np "
                                           "stack (det the))) (obj 5)))"));
        D_TEST_CHECK_TEXT(_suite,
                          "said",
                          d_test_text_cstr(report.said().write().c_str()),
                          d_test_text_cstr("(question (clause exist (subj "
                                           "(np number (det a) (apposition "
                                           "5))) (on (np stack (det the)))))"));
        D_TEST_CHECK(_suite,
                     (session.fact(report.said()) == report.reading()));

        (void)session.run("push 3 and 4. how big is the stack?",
                          stack.receiver(),
                          DStyle(),
                          folded);
        (void)session.run("how big is the stack?",
                          stack.receiver(),
                          style.unfold(unfold),
                          unfolded);
        D_TEST_CHECK_TEXT(_suite,
                          "folded",
                          d_test_text_cstr(folded.joined().c_str()),
                          d_test_text_cstr("I pushed 3 and 4; 4 is on top.\n"
                                           "The stack holds two numbers."));
        D_TEST_CHECK_TEXT(_suite,
                          "unfolded",
                          d_test_text_cstr(unfolded.joined().c_str()),
                          d_test_text_cstr("There are two numbers on the "
                                           "stack."));
        D_TEST_CHECK(_suite,
                     ( (DStyle().named(DNamed::place).core().named ==
                        D_DESC_NAMED_PLACE)                          &&
                       (DStyle().core().named ==
                        D_CFG_DESC_STYLE_NAMED) ));
    }

    return;
}

/*
d_tests_desc_stack_tables
  The face's reading and its tables (DS142 C, DS145 C, DS147 A, DS149 A,
DS154 C).
  Tests the following:
  - noun_is and set_noun_is, set_check_all and set_lr_exact, and a view of
    no session refusing them; check_all, lr_exact, lr_budget and
    grammar_strict reading back what was set (DS159 A); fold_add, a host's
    fold applied and a line that is no fold line refused (DS145 C)
  - a line that makes a conflict no line declares: taken, a DReport's
    undeclared counting them and undeclared saying them; refused where the
    session is strict
  - past the tables' budget, a DReport's fallback; within it, not
*/
static void
d_tests_desc_stack_tables(
    struct dj_test_suite* _suite
)
{
    static const char line[] =
        "ITEM i.either read : either {ITEM} or {ITEM} => (or $1 $2)\n";
    static const char blick[] =
        "NP np.blick read : {DET} blick {noun.new.sg} {many POSTS} => (np $2 "
        "$1 (blick) $3...)\n";

    (void)d_test_suite_test(_suite,
                            "the face's reading and its tables (DS142 C, "
                            "DS147 A, DS149 A, DS154 C)");
    {
        DSession     taking(english());
        DSession     refusing(english());
        DSessionView none(D_NULLPTR);
        std::string  why;

        D_TEST_CHECK(_suite,
                     ( (taking.noun_is() == (D_CFG_DESC_NOUN_IS != 0))  &&
                       (taking.set_noun_is(false) == 0)                 &&
                       (!taking.noun_is())                              &&
                       (taking.set_noun_is(true) == 0)                  &&
                       (taking.set_check_all(true) == 0)                &&
                       (taking.check_all())                             &&
                       (taking.set_check_all(false) == 0)               &&
                       (!taking.check_all())                            &&
                       (taking.set_check_all(true) == 0)                &&
                       (taking.set_lr_exact(true) == 0)                 &&
                       (taking.lr_exact())                              &&
                       (taking.set_lr_exact(false) == 0)                &&
                       (!taking.lr_exact())                             &&
                       (taking.lr_budget() ==
                        static_cast<uint32_t>(D_CFG_DESC_LR_BUDGET))    &&
                       (taking.grammar_strict() ==
                        (D_CFG_DESC_GRAMMAR_STRICT != 0))               &&
                       (!none.check_all())                              &&
                       (!none.lr_exact())                               &&
                       (none.lr_budget() == 0u)                         &&
                       (!none.grammar_strict())                         &&
                       (none.set_lr_exact(true) ==
                        DStatus::bad_argument)                          &&
                       (none.set_grammar_strict(true) ==
                        DStatus::bad_argument)                          &&
                       (none.undeclared() == -1) ));

        D_TEST_CHECK(_suite,
                     ( (taking.grammar(line,
                                       &why) == 0)             &&
                       (taking.fold_add("fold k.each : (np move (det "
                                        "each)) => (np move (det "
                                        "every))\n") == 0)     &&
                       (taking.fact(taking.term("(np move (det each))")) ==
                        taking.term("(np move (det every))"))  &&
                       (taking.fold_add(line,
                                        &why) == 1)            &&
                       (why.find("fold lines alone") !=
                        std::string::npos) ));

        DReport taken = taking.read("the stack is empty");
        D_TEST_CHECK(_suite,
                     ( (taken.undeclared() != 0u)                 &&
                       (!taken.fallback())                        &&
                       (taking.undeclared(&why) ==
                        static_cast<int>(taken.undeclared()))     &&
                       (why.find("either") != std::string::npos)  &&
                       (refusing.set_grammar_strict(true) == 0)   &&
                       (refusing.grammar(blick,
                                         &why) == -2)             &&
                       (why.find("np.blick") != std::string::npos) ));

        D_TEST_CHECK(_suite,
                     ( (refusing.grammar_strict())           &&
                       (refusing.set_lr_budget(1000u) == 0)  &&
                       (refusing.lr_budget() == 1000u) ));

        DReport past = refusing.read("the stack is empty");
        D_TEST_CHECK(_suite,
                     ( (past.status() == DStatus::ok)  &&
                       (past.fallback())               &&
                       (refusing.set_lr_budget(0u) == 0) ));

        DReport within = refusing.read("the stack is empty");
        D_TEST_CHECK(_suite,
                     ( (within.status() == DStatus::ok)  &&
                       (!within.fallback())              &&
                       (within.undeclared() == 0u) ));
    }

    return;
}


//==============================================================================
// 5.  THE SECTION
//==============================================================================

/*
d_tests_desc_stack
  The minimum stack's C++ section of the suite.
  Tests the following:
  - d_tests_desc_stack_face
  - d_tests_desc_stack_parity
  - d_tests_desc_stack_group
  - d_tests_desc_stack_clarify
  - d_tests_desc_stack_fold
  - d_tests_desc_stack_tables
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
    d_tests_desc_stack_group(_suite);
    d_tests_desc_stack_clarify(_suite);
    d_tests_desc_stack_fold(_suite);
    d_tests_desc_stack_tables(_suite);

    return;
}
