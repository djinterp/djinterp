/*******************************************************************************
* djinterp [desc]                                desc_session_tests_receiver.cpp
*
*   Tests of a receiver written in C++: a tally that adds numbers and says its
* total, offered readings through the C core as any receiver is. It checks that
* a dry run changes nothing, that refusals and words no lexicon had come back as
* the C receivers' do, that an exception stops at the C boundary, and, from
* C++11, receivers and puts as lambdas; a DPack, held while it lives, whose
* sense a receiver of its domain takes; and a lamp given logic forms, what its
* pack says its sentences mean (DS99 A).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/desc/desc_session_tests_receiver.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./desc_session_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/desc/desc_session.hpp"  // DSession
#include "../../../../inc/djinterp/cpp/desc/desc_en.hpp"       // english
#include "../../../../inc/djinterp/cpp/desc/desc_logic.hpp"    // DLogicView
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // int64_t


using namespace djinterp::desc;

namespace
{

const char* const TALLY_WORDS = "@domain tally\nnoun total\nverb add\n";

// DTally
//   class: a receiver that keeps a total. "add 3 and 4": "I added 3 and 4;
// the total is 7."; "what is the total?": "The total is 7.". Adding 13
// throws, to try the C boundary.
class DTally : public DReceiver
{
public:
    /**
     * @brief A tally at 0, named "tally".
     */
    DTally()
        : DReceiver("tally"),
          m_total(0),
          m_acted(0)
    {}

    /**
     * @brief The total.
     *
     * @return the total.
     */
    int64_t
    total() const
    {
        return m_total;
    }

    /**
     * @brief How many adds it has done.
     *
     * @return the count.
     */
    int
    acted() const
    {
        return m_acted;
    }

protected:
    /**
     * @brief Takes an add, and a question that asks for the total.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _meaning  the reading's meaning.
     * @param[in]     _dry      true when only asked whether it would.
     * @param[in,out] _reply    its reply.
     * @return DStatus::ok for either; a refusal for an add it cannot do; else
     *         DStatus::not_mine.
     */
    DStatus::value
    accept(
        DSessionView& _session,
        const DTerm&  _meaning,
        bool          _dry,
        DReply&       _reply
    ) D_OVERRIDE
    {
        DTerm clause = _meaning.item(1);

        // not a clause: not this receiver's
        if (!clause.is("clause"))
        {
            return DStatus::not_mine;
        }

        // a command to add
        if ( (_meaning.is("command")) &&
             (clause.item(1).named("add")) )
        {
            return add(_session,
                       clause,
                       _dry,
                       _reply);
        }

        // a question about the total
        if ( (_meaning.is("question"))     &&
             (clause.item(1).named("be"))  &&
             ( (names_total(clause.part("subj").item(1))) ||
               (names_total(clause.part("comp").item(1))) ) )
        {
            // told to: the total said
            if (!_dry)
            {
                (void)_reply.say(the_total(_session));
            }

            return DStatus::ok;
        }

        return DStatus::not_mine;
    }

private:
    /**
     * @brief Whether a term is the noun phrase "total".
     *
     * @param[in] _term  the term.
     * @return true when it is.
     */
    static bool
    names_total(
        const DTerm& _term
    )
    {
        return ( (_term.is("np")) &&
                 (_term.item(1).named("total")) );
    }

    /**
     * @brief (statement (clause be (subj (np total (det the))) (comp N))), made
     *        both ways a receiver makes terms: read, and listed.
     *
     * @param[in,out] _session  the session the terms are made in.
     * @return the statement.
     */
    DTerm
    the_total(
        DSessionView& _session
    ) const
    {
        DTerm comp[2];
        DTerm clause[4];
        DTerm statement[2];

        comp[0]      = _session.symbol("comp");
        comp[1]      = _session.integer(m_total);
        clause[0]    = _session.symbol("clause");
        clause[1]    = _session.symbol("be");
        clause[2]    = _session.term("(subj (np total (det the)))");
        clause[3]    = _session.list(comp,
                                     2u);
        statement[0] = _session.symbol("statement");
        statement[1] = _session.list(clause,
                                     4u);

        return _session.list(statement,
                             2u);
    }

    /**
     * @brief An add of whole numbers, "add 3 and 4": the total kept, and said;
     *        an add of 13 throws, where exceptions are built.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _clause   the add's clause.
     * @param[in]     _dry      true when only asked whether it would.
     * @param[in,out] _reply    its reply.
     * @return DStatus::ok; a refusal for nothing to add, a word no lexicon had,
     *         or a number not whole.
     */
    DStatus::value
    add(
        DSessionView& _session,
        const DTerm&  _clause,
        bool          _dry,
        DReply&       _reply
    )
    {
        DTerm              what  = _clause.part("obj").item(1);
        std::vector<DTerm> items;
        int64_t            sum   = 0;
        int64_t            value = 0;
        std::size_t        i     = 0u;

        // a list: its items
        if (what.is("and"))
        {
            for (i = 1; i < what.count(); ++i)
            {
                items.push_back(what.item(i));
            }
        }
        else if (what.valid())
        {
            items.push_back(what);
        }

        // nothing to add
        if (items.empty())
        {
            return _reply.refuse("Say what to add: add 3 and 4.");
        }

        // each item: a whole number
        for (i = 0; i < items.size(); ++i)
        {
            // a word no lexicon has
            if ( (items[i].is("np")) &&
                 (items[i].item(1).is_new()) )
            {
                return _reply.refuse("I don't know the word '" +
                                     items[i].item(1).source() + "'.",
                                     items[i]);
            }

            // a number that is not whole
            if (!items[i].integer(value))
            {
                return _reply.refuse("I can only add whole numbers.",
                                     items[i]);
            }

            sum += value;
        }

        // asked only: it would be done
        if (_dry)
        {
            return DStatus::ok;
        }

#if D_ENV_CPP98_HAS_EXCEPTION
        // 13 throws, to test a throw
        if (sum == 13)
        {
            throw std::string("thirteen");
        }
#endif  // D_ENV_CPP98_HAS_EXCEPTION

        m_total += sum;
        ++m_acted;

        // "I added 3 and 4; the total is 7."
        {
            std::vector<DTerm> did;
            std::vector<DTerm> both;
            DTerm              said = the_total(_session).item(1);

            did.push_back(_session.symbol("clause"));
            did.push_back(_session.symbol("add"));
            did.push_back(_session.term("(subj (pronoun I))"));
            {
                std::vector<DTerm> obj;

                obj.push_back(_session.symbol("obj"));
                obj.push_back(what);
                did.push_back(_session.list(obj));
            }
            did.push_back(_session.term("(tense past)"));

            both.push_back(_session.symbol("and"));
            both.push_back(_session.list(did));
            both.push_back(said);

            {
                std::vector<DTerm> statement;

                statement.push_back(_session.symbol("statement"));
                statement.push_back(_session.list(both));
                (void)_reply.say(_session.list(statement));
            }
        }

        return DStatus::ok;
    }

    int64_t m_total;
    int     m_acted;
};

// DTaker
//   class: a receiver of a domain that takes every reading and keeps the
// meaning it was given, written.
class DTaker : public DReceiver
{
public:
    /**
     * @brief A receiver of a domain, named "taker".
     *
     * @param[in] _domain  the domain.
     */
    explicit
    DTaker(
        const std::string& _domain
    )
        : DReceiver("taker", _domain),
          m_seen()
    {}

    /**
     * @brief The last meaning it was given, written.
     *
     * @return the meaning; "" before any.
     */
    const std::string&
    seen() const
    {
        return m_seen;
    }

protected:
    /**
     * @brief Takes every reading, and keeps its meaning written.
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
        (void)_dry;
        (void)_reply;
        m_seen = _meaning.write();

        return DStatus::ok;
    }

private:
    std::string m_seen;
};

const char* const SLED_PACK =
    "pack test.sled\n"
    "version 1\n"
    "language en\n"
    "ir 0\n"
    "receiver test.sled\n"
    "== lexicon\n"
    "verb push sense=shove\n"
    "noun sled\n"
    "== messages\n"
    "whoa = The sled is heavy.\n"
    "whoa.familiar = The sled's heavy.\n";

const char* const LAMP_PACK =
    "pack test.lamp\n"
    "version 1\n"
    "language en\n"
    "ir 0\n"
    "== lexicon\n"
    "noun lamp\n"
    "noun light sense=lamp\n"
    "verb shine frame=at>at\n"
    "verb dim frame=obj?\n"
    "== messages\n"
    "can-say = I say how bright the lamp is.\n"
    "more = I take no '%s'.\n"
    "== logic\n"
    "kind lamp own : a lamp\n"
    "kind level number : 3\n"
    "fact shines : <lamp> shines at <level>\n"
    "do dim : dim [<lamp>]\n"
    "refuse can-say question\n"
    "refuse more more\n";

// DLamp
//   class: a lamp that shines at a level, given logic forms: it dims when told,
// and answers whether it shines at a level.
class DLamp : public DReceiver
{
public:
    /**
     * @brief A lamp shining at 3.
     *
     * @param[in] _logic  what its pack says its sentences mean.
     */
    explicit
    DLamp(
        const DLogicView& _logic
    )
        : DReceiver("lamp", "test.lamp"),
          m_logic(_logic),
          m_level("3"),
          m_seen()
    {
        set_logic(_logic.core());
    }

    /**
     * @brief The last form it was given, written.
     *
     * @return the form; "" before any.
     */
    const std::string&
    seen() const
    {
        return m_seen;
    }

protected:
    /**
     * @brief Takes every form; one that dims puts it at 2.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _form     the logic form.
     * @param[in]     _dry      true when only asked whether it would.
     * @param[in,out] _reply    its reply.
     * @return DStatus::ok.
     */
    DStatus::value
    accept(
        DSessionView& _session,
        const DTerm&  _form,
        bool          _dry,
        DReply&       _reply
    ) D_OVERRIDE
    {
        const DTerm what = _form.item(1);

        // only asked
        if (_dry)
        {
            return DStatus::ok;
        }

        m_seen  = _form.write();
        m_level = what.is("dim") ? std::string("2") : m_level;

        // whether it shines at a level
        if (_form.is("question"))
        {
            (void)_reply.say(m_logic.answer(
                _session,
                what,
                DLogicView::stands(_session,
                                   what.item(2),
                                   _session.term(m_level).number())));
        }

        return DStatus::ok;
    }

private:
    DLogicView  m_logic;
    std::string m_level;
    std::string m_seen;
};

/**
 * @brief A sentence read and offered to a receiver.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _sentence  the sentence.
 * @param[in,out] _receiver  the receiver.
 * @return the offer's status.
 */
DStatus::value
offered(
    DSession&          _session,
    const std::string& _sentence,
    DReceiver&         _receiver
)
{
    DReport report = _session.read(_sentence);

    // a reading: offered
    if (report.ok())
    {
        (void)_session.offer(report,
                             _receiver);
    }

    return report.status();
}

/**
 * @brief What a session puts for a text said to a receiver, a line each.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the text.
 * @param[in,out] _receiver  the receiver.
 * @return the lines, a newline between.
 */
std::string
ran(
    DSession&          _session,
    const std::string& _text,
    DReceiver&         _receiver
)
{
    std::vector<std::string> lines;
    std::string              all;

    (void)_session.run(_text,
                       _receiver,
                       DStyle(),
                       lines);

    // each line, after the first on its own
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        all += (i != 0u) ? "\n" : "";
        all += lines[i];
    }

    return all;
}

/**
 * @brief Checks a C++ string against the text it should be.
 *
 * @param[in,out] _suite     the suite.
 * @param[in]     _name      the check's name.
 * @param[in]     _actual    the string.
 * @param[in]     _expected  the text.
 */
void
check_text(
    struct dj_test_suite* _suite,
    const char*           _name,
    const std::string&    _actual,
    const char*           _expected
)
{
    D_TEST_CHECK_TEXT(_suite,
                      _name,
                      d_test_text_cstr(_actual.c_str()),
                      d_test_text_cstr(_expected));

    return;
}

}  // namespace


//==============================================================================
// 1.  A RECEIVER IN C++
//==============================================================================

/*
d_tests_desc_receiver_tally
  A receiver written in C++.
  Tests the following:
  - a C++ receiver is offered readings and answers in words
  - a dry run changes nothing: it acts once per sentence accepted
  - an offer, step by step: report, reply, words
  - refusals and words no lexicon had come back as a C receiver's do
  - an exception stops at the C boundary, as a refusal
  - a C++ receiver is a C receiver too
*/
static void
d_tests_desc_receiver_tally(
    struct dj_test_suite* _suite
)
{
    DSession                 session(english());
    DLexicon                 words(english(),
                                   "tally");
    DTally                   tally;
    DLines                   lines;
    std::vector<std::string> said;

    (void)words.load(TALLY_WORDS);
    (void)session.use(words);

    (void)d_test_suite_test(_suite,
                            "a C++ receiver is offered readings and "
                            "answers in words");

    D_TEST_CHECK(_suite,
                 session.run("add 3 and 4",
                             tally,
                             DStyle(),
                             lines) == 0);
    check_text(_suite,
               "add 3 and 4",
               lines.joined(),
               "I added 3 and 4; the total is 7.");
    lines.clear();
    D_TEST_CHECK(_suite,
                 session.run("what is the total?",
                             tally,
                             DStyle(),
                             lines) == 0);
    check_text(_suite,
               "what is the total?",
               lines.joined(),
               "The total is 7.");

    (void)d_test_suite_test(_suite,
                            "a dry run changes nothing: it acts once "
                            "per sentence accepted");

    D_TEST_CHECK(_suite,
                 ( (tally.total() == 7) &&
                   (tally.acted() == 1) ));

    (void)d_test_suite_test(_suite,
                            "an offer, step by step: report, reply, "
                            "words");

    DReport report = session.read("add 10");
    DReply  reply  = session.offer(report,
                                   tally);
    D_TEST_CHECK(_suite,
                 ( (report.ok())          &&
                   (reply.count() == 1u)  &&
                   (reply.why().empty()) ));
    check_text(_suite,
               "add 10",
               session.say(reply.said(0)),
               "I added 10; the total is 17.");

    (void)d_test_suite_test(_suite,
                            "refusals and words no lexicon had come "
                            "back as a C receiver's do");

    lines.clear();
    D_TEST_CHECK(_suite,
                 session.run("add the frobnicator",
                             tally,
                             DStyle(),
                             lines) == 1);
    check_text(_suite,
               "add the frobnicator",
               lines.joined(),
               "I don't know the word 'frobnicator'.");
    lines.clear();
    D_TEST_CHECK(_suite,
                 session.run("add 2.5",
                             tally,
                             DStyle(),
                             said) == 1);
    D_TEST_CHECK(_suite,
                 ( (said.size() == 1u) &&
                   (said[0] == "I can only add whole numbers.") ));
    report = session.read("what is the stack?");
    reply  = session.offer(report,
                           tally);
    D_TEST_CHECK(_suite,
                 report.status() == DStatus::not_mine);
    check_text(_suite,
               "not mine",
               report.message(),
               "Nothing here is for the tally.");
    D_TEST_CHECK(_suite,
                 tally.total() == 17);

    (void)d_test_suite_test(_suite,
                            "an exception stops at the C boundary, "
                            "as a refusal");
#if D_ENV_CPP98_HAS_EXCEPTION
    lines.clear();
    D_TEST_CHECK(_suite,
                 session.run("add 6 and 7",
                             tally,
                             DStyle(),
                             lines) == 1);
    check_text(_suite,
               "add 6 and 7",
               lines.joined(),
               "The receiver stopped on an error.");
    D_TEST_CHECK(_suite,
                 tally.total() == 17);
#else
    d_test_suite_note(_suite,
                      "exceptions are off in this build");
    D_TEST_CHECK(_suite,
                 true);
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    (void)d_test_suite_test(_suite,
                            "a C++ receiver is a C receiver too");
    {
        const ::dj_desc_receiver& as_c = tally.core();

        D_TEST_CHECK(_suite,
                     ( (std::string(as_c.name) == "tally")  &&
                       (as_c.context == &tally)             &&
                       (as_c.accept != D_NULLPTR) ));
        lines.clear();
        D_TEST_CHECK(_suite,
                     session.run("add 1",
                                 as_c,
                                 DStyle(),
                                 lines) == 0);
        check_text(_suite,
                   "add 1, through C",
                   lines.joined(),
                   "I added 1; the total is 18.");
    }

    return;
}


//==============================================================================
// 2.  LAMBDAS (C++11)
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/**
 * @brief A receiver as a function: it answers an add with a total.
 *
 * @param[in]  _session  the session.
 * @param[in]  _meaning  the reading's meaning.
 * @param[in]  _dry      true when only asked whether it would.
 * @param[out] _reply    the total, when told to.
 * @return DStatus::ok for an add; else DStatus::not_mine.
 */
static DStatus::value
d_tests_desc_greet(
    DSessionView& _session,
    const DTerm&  _meaning,
    bool          _dry,
    DReply&       _reply
)
{
    // not a command to add: not this receiver's
    if ( (!_meaning.is("command")) ||
         (!_meaning.item(1).item(1).named("add")) )
    {
        return DStatus::not_mine;
    }

    // told to: a greeting said
    if (!_dry)
    {
        (void)_reply.say(_session.term("(statement (clause be (subj (np "
                                       "total (det the))) (comp 0)))"));
    }

    return DStatus::ok;
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_desc_receiver_lambdas
  A receiver and a put as lambdas.
  Tests the following:
  - a receiver and a put as lambdas
*/
static void
d_tests_desc_receiver_lambdas(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "a receiver and a put as lambdas");
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DSession    session(english());
    DLexicon    words(english(),
                      "tally");
    std::string out;
    int         calls = 0;
    auto        zero  =
        make_receiver("zero",
                      [&calls](DSessionView& _s, const DTerm& _m, bool _dry,
                               DReply& _r) -> DStatus::value
                      {
                          ++calls;

                          return d_tests_desc_greet(_s,
                                                    _m,
                                                    _dry,
                                                    _r);
                      });

    (void)words.load(TALLY_WORDS);
    (void)session.use(words);

    D_TEST_CHECK(_suite,
                 session.run_with("add 5",
                                  zero,
                                  DStyle(),
                                  [&out](const std::string& _line)
                                  {
                                      out += _line;
                                  }) == 0);
    check_text(_suite,
               "add 5, by lambdas",
               out,
               "The total is 0.");
    D_TEST_CHECK(_suite,
                 calls == 2);  // the dry run, and the act

    out.clear();
    D_TEST_CHECK(_suite,
                 session.run_with("add 5. add 6.",
                                  zero,
                                  DStyle(),
                                  [&out](const std::string& _line)
                                  {
                                      out += _line;

                                      return false;
                                  }) == 0);
    check_text(_suite,
               "a put that stops",
               out,
               "The total is 0.");
#else
    d_test_suite_note(_suite,
                      "lambdas need C++11");
    D_TEST_CHECK(_suite,
                 true);
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    return;
}


//==============================================================================
// 3.  PACKS AND DOMAINS
//==============================================================================

/*
d_tests_desc_receiver_pack
  A DPack and its domain's receiver.
  Tests the following:
  - a DPack is held while it lives, and a receiver of its domain takes its sense
*/
static void
d_tests_desc_receiver_pack(
    struct dj_test_suite* _suite
)
{
    DSession    session(english());
    DTaker      sled("test.sled");
    DTaker      core("");
    std::string why;

    (void)d_test_suite_test(_suite,
                            "a DPack is held while it lives, and a "
                            "receiver of its domain takes its sense");

    {
        DPack pack(session,
                   SLED_PACK);
        DPack again(session,
                    SLED_PACK);
        DPack bad(session,
                  "pack test.sled\nversion 1\nlanguage fr\nir 0\n");

        D_TEST_CHECK(_suite,
                     ( (pack.is_loaded())             &&
                       (again.is_loaded())            &&
                       (pack.core() == again.core())  &&
                       (pack.status() == DStatus::ok) ));
        check_text(_suite,
                   "its name",
                   pack.name(),
                   "test.sled");
        check_text(_suite,
                   "its receiver",
                   pack.receiver(),
                   "test.sled");
        check_text(_suite,
                   "a message",
                   pack.say("whoa"),
                   "The sled is heavy.");
        check_text(_suite,
                   "a message's line for an address (DS140 B)",
                   pack.say("whoa",
                            DStyle().address(DAddress::familiar)),
                   "The sled's heavy.");
        check_text(_suite,
                   "a message's plain line, for an address it has none for",
                   pack.say("whoa",
                            DStyle().address(DAddress::infinitive)),
                   "The sled is heavy.");
        D_TEST_CHECK(_suite,
                     ( (pack.version() == 1ul)  &&
                       (!pack.trusted())        &&
                       (pack.say("whoa!").empty()) ));
        D_TEST_CHECK(_suite,
                     ( (!bad.is_loaded())                  &&
                       (bad.status() == DStatus::refused)  &&
                       (bad.why().find("a pack for fr") !=
                        std::string::npos) ));
        check_text(_suite,
                   "a refusal's summary",
                   bad.summary(),
                   "DPack (not loaded)");

        // each receiver's sense
        D_TEST_CHECK(_suite,
                     ( (offered(session,
                                "push the sled",
                                sled) ==
                        DStatus::ok) &&
                       (offered(session,
                                "push the sled",
                                core) ==
                        DStatus::ok) ));
        check_text(_suite,
                   "the sled's sense",
                   sled.seen(),
                   "(command (clause shove (obj (np sled (det the)))))");
        check_text(_suite,
                   "the core's sense",
                   core.seen(),
                   "(command (clause push (obj (np sled (det the)))))");
        check_text(_suite,
                   "a meaning scoped",
                   session.scope(session.read("push 5").reading(0),
                                 "test.sled").write(),
                   "(command (clause shove (obj 5)))");
        D_TEST_CHECK(_suite,
                     session.check(&why) == DStatus::ok);
    }

    // both gone: the sled's sense and words with them
    D_TEST_CHECK(_suite,
                 offered(session,
                         "push the sled",
                         sled) ==
                 DStatus::ok);
    check_text(_suite,
               "the sled gone",
               sled.seen(),
               "(command (clause push (obj (np sled* (det the)))))");

    return;
}

/*
d_tests_desc_receiver_logic
  A receiver given logic forms, and what its pack says its sentences mean
(desc_logic.hpp; DS99 A).
  Tests the following:
  - a receiver given one form for each way to say a thing
  - forms and the sentences that say them
*/
static void
d_tests_desc_receiver_logic(
    struct dj_test_suite* _suite
)
{
    DSession       session(english());
    DPack          pack(session,
                        LAMP_PACK);
    DLogicView     logic(pack);
    DLogicView     none;
    DLamp          lamp(logic);
    std::string    why    = "unset";
    DStatus::value status = DStatus::bad_argument;

    (void)d_test_suite_test(_suite,
                            "a receiver given one form for each way to say a "
                            "thing");
    check_text(_suite,
               "the pack held",
               pack.why(),
               "");
    D_TEST_CHECK(_suite,
                 ( (logic.valid())                     &&
                   (lamp.logic() == logic.core())      &&
                   (logic.check(session,
                                &why) == DStatus::ok)  &&
                   (why.empty()) ));
    check_text(_suite,
               "whether it shines at a level",
               ran(session,
                   "does the lamp shine at 3?",
                   lamp),
               "Yes, the lamp shines at 3.");
    check_text(_suite,
               "the form it was given",
               lamp.seen(),
               "(question (shines (the lamp) 3))");
    check_text(_suite,
               "dimmed, said otherwise",
               ran(session,
                   "please dim the light. does it shine at 3?",
                   lamp),
               "No, the lamp does not shine at 3.");
    check_text(_suite,
               "refused, not told",
               ran(session,
                   "dim the lamp slowly",
                   lamp),
               "I take no 'slowly'.");
    D_TEST_CHECK(_suite,
                 ( (!session.meant())              &&
                   (session.set_meant(true) == 0)  &&
                   (session.meant()) ));
    check_text(_suite,
               "said back as what it was taken to mean",
               ran(session,
                   "does the light shine at 2?",
                   lamp),
               "(I read that as: Does the lamp shine at 2?)\n"
               "Yes, the lamp shines at 2.");
    lamp.set_logic(D_NULLPTR);
    (void)ran(session,
                   "dim it",
                   lamp);
    check_text(_suite,
               "with no logic, the meaning",
               lamp.seen(),
               "(command (clause dim (obj (pronoun it))))");

    (void)d_test_suite_test(_suite,
                            "forms and the sentences that say them");

    {
        const DTerm meaning = session.read("dim the light").reading(0);
        const DTerm form    = logic.form(session,
                                         meaning,
                                         &why,
                                         &status);

        check_text(_suite,
                   "a meaning's form",
                   form.write(),
                   "(command (dim (the lamp)))");
        D_TEST_CHECK(_suite,
                     ( (status == DStatus::ok) &&
                       (why.empty()) ));
        check_text(_suite,
                   "its one sentence",
                   logic.say(session,
                             form),
                   "Dim the lamp.");
        check_text(_suite,
                   "in a style",
                   logic.say(session,
                             session.term("(question (shines (the lamp) 3))"),
                             DStyle()),
                   "Does the lamp shine at 3?");
        check_text(_suite,
                   "the sentence's meaning",
                   logic.meaning(session,
                                 form).write(),
                   "(command (clause dim (obj (np lamp (det the)))))");
        D_TEST_CHECK(_suite,
                     ( (!logic.form(session,
                                    session.read("is the lamp a light?")
                                        .reading(0),
                                    &why,
                                    &status).valid())  &&
                       (status == DStatus::refused)    &&
                       (why == "I say how bright the lamp is.") ));
        D_TEST_CHECK(_suite,
                     ( (!none.valid())                &&
                       (!none.form(session,
                                   meaning).valid())  &&
                       (none.say(session,
                                 form).empty())       &&
                       (none.check(session) ==
                        DStatus::bad_argument) ));
    }

    return;
}


//==============================================================================
// 4.  THE SECTION
//==============================================================================

/*
d_tests_desc_receiver
  The C++ receivers' section of the suite.
  Tests the following:
  - d_tests_desc_receiver_tally
  - d_tests_desc_receiver_lambdas
  - d_tests_desc_receiver_pack
  - d_tests_desc_receiver_logic
*/
void
d_tests_desc_receiver(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "DReceiver");
    d_tests_desc_receiver_tally(_suite);
    d_tests_desc_receiver_lambdas(_suite);
    d_tests_desc_receiver_pack(_suite);
    d_tests_desc_receiver_logic(_suite);

    return;
}
