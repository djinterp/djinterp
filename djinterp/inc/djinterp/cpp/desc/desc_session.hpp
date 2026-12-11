/*******************************************************************************
* djinterp [cpp][desc]                                          desc_session.hpp
*
*   desc in C++: sessions, what they read, the receivers they offer it to,
* and what those say back.
*
*   DSession owns a desc session for a language - a C one, or a C++
* DLanguage whose hooks are its own; DSessionView is the same operations
* without the ownership, which is what a receiver is handed. A session, a
* receiver, a lexicon and a language are DObjects (desc_object.hpp), with a
* class object_cast reads; what they read and write - terms, entries, features
* - are values. A
* session reads a sentence into a DReport of its readings, offers them to a
* receiver, and writes what the receiver says back (a DReply) in words, in a
* DStyle; run does all of that for every sentence of a text and puts each line
* of the reply. A DPack is a pack the session holds while it lives
* (desc_pack.h), and a receiver's domain says which of a word's senses it
* takes. Every operation forwards to desc_session.h.
*
*   A receiver is either C's - a dj_desc_receiver, such as the one
* DMinStackDesc gives - or a C++ class derived from DReceiver, whose accept is
* called through an extern "C" function that desc's C core calls as it calls
* any receiver. So a receiver written in C++ is a C receiver too (core()),
* usable from C, and an exception it throws stops at that boundary: the reading
* is refused, and desc's C frames never see it.
*
*   Nothing here throws of its own. What can fail reports by value: a DReport's
* status, an offer's, run's count of sentences not accepted. Making a
* std::string can throw std::bad_alloc where exceptions are on, as anywhere.
*
* HOW TO USE
* ----------
*   DSession session(english()); DMinStackDesc stack(session);
* session.run("push 3, 8 and 13", stack.receiver(), DStyle(), lines) puts "I
* pushed 3, 8, and 13; 13 is on top." into lines. A C++ receiver derives
* DReceiver and implements accept(session, meaning, dry, reply), looking into
* the meaning with DTerm and answering with reply.say(term) or
* reply.refuse(why).
*
* OPTIONS
* -------
*   The DStyle each write is given; a session's ties (ties, set_ties):
* whether it parts readings that mean different things at the best cost,
* by which rules, and whether it offers the ones the rules set aside; and
* the reader it reads with (reader, set_reader): step 5's parser, or the
* chart reader it replaced, kept only as the parser's oracle.
*
* CONFIGURATION
* -------------
*   cfg_desc_session.h. C++98 or later; from C++11 a DSession moves, and
* run_with and DReceiverFn take lambdas.
*
*
* path:      /inc/djinterp/cpp/desc/desc_session.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A READING GIVES
    --------------------
    1.  DReport
    2.  DReply
2.  WHERE IT GOES
    -------------
    1.  DPut
    2.  DLines
    3.  DReceiver
3.  SESSIONS
    --------
    1.  DSessionView
         1.  Words and grammar
         2.  Reading
         3.  Offering
         4.  Writing
         5.  Running a text
         6.  Ties
         7.  Terms
    2.  DSession
    3.  DPack
4.  LAMBDAS (C++11)
    ---------------
    1.  DReceiverFn
    2.  DSessionView::run_with
5.  THE C BOUNDARY
    --------------
    1.  d_internal_desc_cpp_accept (internal)
    2.  d_internal_desc_cpp_put (internal)
*/

#ifndef DJINTERP_DESC_SESSION_HPP
#define DJINTERP_DESC_SESSION_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "./desc_common.hpp"      // NS_DESC, DStatus, whole_text
#include "./desc_object.hpp"      // DObject, DMeta, object_cast
#include "./desc_language.hpp"    // DLanguage
#include "./desc_term.hpp"        // DTerm
#include "./desc_lexicon.hpp"     // DLexicon, DSource
#include "./desc_style.hpp"       // DStyle
#include "../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <type_traits>  // std::remove_reference
    #include <utility>      // std::declval, std::move
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  WHAT A READING GIVES
//==============================================================================

class DSessionView;

// 1.1    DReport
//------------------------------------------------------------------------------
// DReport
//   class: what reading a sentence came to - its status, its readings best
// first, what reading saw of how it was written, and when nothing read it,
// where reading stopped and what was wanted there - with its own copy of
// the sentence, which an offer needs. Its terms last until the session's
// next reading.
class DReport
{
public:
    DReport()
        : m_report(),
          m_text(),
          m_session(D_NULLPTR)
    {
        m_report.status = D_DESC_BAD_ARGUMENT;
    }

    // status, ok
    //   functions: what reading came to; whether it read.
    DStatus::value
    status() const D_NOEXCEPT
    {
        return static_cast<DStatus::value>(m_report.status);
    }

    bool ok() const D_NOEXCEPT
    {
        return (m_report.status == D_DESC_OK);
    }

    // count, found, reading, penalty, left_out, construction
    //   functions: the readings kept (best first, by cost) and found; one of
    // them, empty past the end; its penalty (lower reads better); the filler
    // words it left out, each costing 1 when readings are ranked (DS6 A);
    // and the name of the construction that read it.
    std::size_t
    count() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.count);
    }

    std::size_t
    found() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.found);
    }

    DTerm
    reading(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count())
                   ? DTerm(m_session,
                           m_report.readings[_index].meaning)
                   : DTerm();
    }

    unsigned
    penalty(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].penalty : 0u;
    }

    unsigned
    left_out(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].left_out : 0u;
    }

    std::string
    construction(
        std::size_t _index = 0u
    ) const
    {
        return (_index < count())
                   ? std::string(::d_desc_symbol_text(
                       m_session,
                       m_report.readings[_index].name))
                   : std::string();
    }

    // rank, tied, parted
    //   functions: a reading's rank among the readings of its cost, as the
    // session's ties placed it (0 first; readings the rules do not part
    // share one); the readings that meant different things at the best
    // cost (0 for none); and the rule that left one of them first
    // (D_DESC_TIE_*; 0 if none did).
    unsigned
    rank(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].rank : 0u;
    }

    std::size_t
    tied() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.tied);
    }

    unsigned parted() const D_NOEXCEPT
    {
        return m_report.parted;
    }

    // part_count, parts
    //   functions: a reading's parts - each construction and list that read
    // it, where it stood and the part it is in, the whole first - and how
    // many; none past the end, or past D_CFG_DESC_PARTS.
    std::size_t
    part_count(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count())
                   ? static_cast<std::size_t>(
                         m_report.readings[_index].part_count)
                   : 0u;
    }

    const ::dj_desc_part*
    parts(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].parts
                                  : D_NULLPTR;
    }

    // message, suggestion, ignored, read_as, stop
    //   functions: why it did not read, or why it was refused; a nearby
    // sentence that would ("" for none); the words left out to read it; the
    // reading taken said back as it would be written, where it saw past a
    // slip ("(I read that as: I am ready.)"; "" for none; L22 A); and where
    // reading stopped, a byte of the sentence.
    std::string message() const
    {
        return m_report.message;
    }

    std::string suggestion() const
    {
        return m_report.suggestion;
    }

    std::string ignored() const
    {
        return m_report.ignored;
    }

    std::string read_as() const
    {
        return m_report.read_as;
    }

    std::size_t
    stop() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.stop);
    }

    // seen, text
    //   functions: what the first reading saw of how the sentence was
    // written; and the sentence.
    const ::dj_desc_evidence&
    seen() const D_NOEXCEPT
    {
        return m_report.seen;
    }

    const std::string& text() const D_NOEXCEPT
    {
        return m_text;
    }

    ::dj_desc_report& core() D_NOEXCEPT
    {
        return m_report;
    }

    const ::dj_desc_report& core() const D_NOEXCEPT
    {
        return m_report;
    }

private:
    friend class DSessionView;

    ::dj_desc_report   m_report;
    std::string        m_text;
    const ::dj_desc*   m_session;
};

// 1.2    DReply
//------------------------------------------------------------------------------
// DReply
//   class: what a receiver says back - the terms to write, in order - or,
// when it refuses, why, and the part of the reading it refused. A receiver
// fills one (say, refuse); an offer returns one.
class DReply
{
public:
    DReply() D_NOEXCEPT
        : m_reply(),
          m_session(D_NULLPTR)
    {}

    DReply(
        const ::dj_desc*       _session,
        const ::dj_desc_reply& _reply
    ) D_NOEXCEPT
        : m_reply(_reply),
          m_session(_session)
    {}

    // say
    //   function: adds a term to say, after those before it. False when the
    // reply holds D_DESC_REPLY_TERMS already, or the term is empty.
    bool
    say(
        const DTerm& _term
    ) D_NOEXCEPT
    {
        if ( (!_term.valid()) ||
             (m_reply.count >= D_DESC_REPLY_TERMS) )
        {
            return false;
        }

        m_reply.say[m_reply.count] = _term.core();
        ++m_reply.count;

        return true;
    }

    // refuse
    //   function: refuses, saying why, and naming the part refused where
    // there is one. Returns DStatus::refused, for a receiver to return.
    DStatus::value
    refuse(
        const std::string& _why,
        const DTerm&       _about = DTerm()
    ) D_NOEXCEPT
    {
        std::size_t size = _why.size();

        if (size >= sizeof(m_reply.why))
        {
            size = sizeof(m_reply.why) - 1u;
        }

        _why.copy(m_reply.why,
                  size);
        m_reply.why[size] = '\0';
        m_reply.about     = _about.core();

        return DStatus::refused;
    }

    // count, said, why, about
    //   functions: the terms to say, and one of them; why it refused ("" when
    // it did not); and the part refused.
    std::size_t
    count() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_reply.count);
    }

    DTerm
    said(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? DTerm(m_session,
                                          m_reply.say[_index])
                                  : DTerm();
    }

    std::string why() const
    {
        return m_reply.why;
    }

    DTerm about() const D_NOEXCEPT
    {
        return DTerm(m_session,
                     m_reply.about);
    }

    ::dj_desc_reply& core() D_NOEXCEPT
    {
        return m_reply;
    }

    const ::dj_desc_reply& core() const D_NOEXCEPT
    {
        return m_reply;
    }

private:
    ::dj_desc_reply    m_reply;
    const ::dj_desc*   m_session;
};


//==============================================================================
// 2.  WHERE IT GOES
//==============================================================================

// 2.1    DPut
//------------------------------------------------------------------------------
// DPut
//   class: where run puts each line it writes. put returns false to stop
// the run.
class DPut
{
public:
    virtual ~DPut()
    {}

    virtual bool put(
        const std::string& _line
    ) = 0;
};

// 2.2    DLines
//------------------------------------------------------------------------------
// DLines
//   class: a DPut that keeps every line.
class DLines : public DPut
{
public:
    DLines()
        : m_lines()
    {}

    bool
    put(
        const std::string& _line
    ) D_OVERRIDE
    {
        m_lines.push_back(_line);

        return true;
    }

    // lines, joined, clear
    //   functions: the lines kept; them joined by a separator; and none.
    const std::vector<std::string>&
    lines() const D_NOEXCEPT
    {
        return m_lines;
    }

    std::string
    joined(
        const char* _separator = "\n"
    ) const
    {
        std::string out;
        std::size_t i;

        for (i = 0; i < m_lines.size(); ++i)
        {
            if (i != 0u)
            {
                out += _separator;
            }

            out += m_lines[i];
        }

        return out;
    }

    void clear()
    {
        m_lines.clear();

        return;
    }

private:
    std::vector<std::string> m_lines;
};

NS_INTERNAL

    extern "C"
    {
        inline
        int
        d_internal_desc_cpp_accept(
            void*                   _context,
            ::dj_desc*              _session,
            const ::dj_desc_term*   _meaning,
            int                     _dry,
            ::dj_desc_reply*        _reply
        );

        inline
        int
        d_internal_desc_cpp_put(
            void*       _context,
            const char* _text,
            std::size_t _size
        );
    }

NS_END  // internal

// 2.3    DReceiver
//------------------------------------------------------------------------------
// DReceiver
//   class: a receiver written in C++. A derived class implements accept;
// the session calls it through a C receiver this object holds (core()),
// first to ask whether it would accept a reading (_dry true), then to have
// it act. Its name is copied, so a temporary will do, and so is its domain,
// whose senses it takes (L21 A; "" for the core's alone). Not copyable,
// since its C receiver points at it; from C++11 it moves, and the C
// receiver follows it.
class DReceiver : public DObject
{
    D_DESC_OBJECT(DReceiver, DObject)

public:
    explicit DReceiver(
        const std::string& _name,
        const std::string& _domain = std::string()
    )
        : DObject(),
          m_name(_name),
          m_domain(_domain),
          m_receiver()
    {
        m_receiver.object.meta = &::dj_desc_receiver_meta;
        m_receiver.name        = m_name.c_str();
        m_receiver.context     = this;
        m_receiver.accept      = &internal::d_internal_desc_cpp_accept;
        m_receiver.domain      = m_domain.empty() ? D_NULLPTR
                                                  : m_domain.c_str();
    }

    virtual ~DReceiver()
    {}

#if (D_MOVE_ENABLED == 1)
    DReceiver(
        DReceiver&& _other
    )
        : DObject(),
          m_name(std::move(_other.m_name)),
          m_domain(std::move(_other.m_domain)),
          m_receiver(_other.m_receiver)
    {
        m_receiver.name    = m_name.c_str();
        m_receiver.context = this;
        m_receiver.domain  = m_domain.empty() ? D_NULLPTR : m_domain.c_str();
    }
#endif  // D_MOVE_ENABLED

    // answer
    //   function: what the C boundary calls: accept, for a reading.
    int
    answer(
        DSessionView& _session,
        const DTerm&  _meaning,
        bool          _dry,
        DReply&       _reply
    )
    {
        return static_cast<int>(accept(_session,
                                       _meaning,
                                       _dry,
                                       _reply));
    }

    const std::string& name() const D_NOEXCEPT
    {
        return m_name;
    }

    const std::string& domain() const D_NOEXCEPT
    {
        return m_domain;
    }

    const ::dj_desc_receiver& core() const D_NOEXCEPT
    {
        return m_receiver;
    }

    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " + m_name;
    }

protected:
    // accept
    //   function: DStatus::ok when the receiver means this reading (and,
    // unless _dry, has acted on it); DStatus::not_mine when it is not
    // something it reads; or _reply.refuse(why). It acts only when not
    // _dry, and only on the reading it accepts.
    virtual DStatus::value accept(DSessionView& _session,
                                  const DTerm&  _meaning,
                                  bool          _dry,
                                  DReply&       _reply) = 0;

private:
    D_DELETED_FN(DReceiver(const DReceiver&))
    D_DELETED_FN(DReceiver& operator=(const DReceiver&))

    std::string          m_name;
    std::string          m_domain;
    ::dj_desc_receiver   m_receiver;
};


//==============================================================================
// 3.  SESSIONS
//==============================================================================

// 3.1    DSessionView
//------------------------------------------------------------------------------
// DSessionView
//   class: a desc session's operations, over a session it does not own.
// A view of no session (one DSession could not make) is not open, and
// every operation on it fails or makes nothing.
class DSessionView
{
public:
    explicit DSessionView(
        ::dj_desc* _session
    ) D_NOEXCEPT
        : m_session(_session)
    {}

    bool is_open() const D_NOEXCEPT
    {
        return (m_session != D_NULLPTR);
    }

    // language
    //   function: the session's language, or none.
    const ::dj_desc_language*
    language() const D_NOEXCEPT
    {
        return ::d_desc_language(m_session);
    }

    // 3.1.1
    // Words and grammar
    // use
    //   function: reads through a lexicon, above those used before it; it
    // must outlive the session. 0, or DStatus::bad_argument (another
    // language's, or too many).
    int
    use(
        const DLexicon& _lexicon
    ) D_NOEXCEPT
    {
        return ::d_desc_use(m_session,
                            _lexicon.core());
    }

    int
    use(
        const ::dj_desc_lexicon* _lexicon
    ) D_NOEXCEPT
    {
        return ::d_desc_use(m_session,
                            _lexicon);
    }

    // unuse
    //   function: stops reading through a lexicon it used. 0, or
    // DStatus::bad_argument for one it does not use.
    int
    unuse(
        const DLexicon& _lexicon
    ) D_NOEXCEPT
    {
        return ::d_desc_unuse(m_session,
                              _lexicon.core());
    }

    // define
    //   function: adds .lex words to the session's own lexicon, its top
    // layer. 0, or the first bad line's number, with why.
    int
    define(
        const std::string& _words,
        std::string*       _why = D_NULLPTR
    )
    {
        char why[256];
        int  line;

        why[0] = '\0';
        line   = ::d_desc_lexicon_load(::d_desc_words(m_session),
                                       _words.data(),
                                       _words.size(),
                                       why,
                                       sizeof(why));

        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return line;
    }

    // grammar
    //   function: adds a grammar text's constructions. 0, or the first bad
    // line's number, with why.
    int
    grammar(
        const std::string& _constructions,
        std::string*       _why = D_NULLPTR
    )
    {
        char why[256];
        int  line;

        why[0] = '\0';
        line   = ::d_desc_grammar(m_session,
                                  _constructions.data(),
                                  _constructions.size(),
                                  why,
                                  sizeof(why));

        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return line;
    }

    // digest
    //   function: the digest of the set of grammars the session holds - the
    // core's, the program's, its packs' - which a pack's "checked" names
    // (d_desc_digest).
    uint64_t
    digest() D_NOEXCEPT
    {
        return ::d_desc_digest(m_session);
    }

    // check
    //   function: checks the set the session holds, and reads each pack's
    // corpus (d_desc_check): DStatus::ok, or DStatus::refused with why.
    DStatus::value
    check(
        std::string* _why = D_NULLPTR
    )
    {
        char why[D_DESC_REPORT_TEXT];
        int  status;

        why[0] = '\0';
        status = ::d_desc_check(m_session,
                                why,
                                sizeof(why));

        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return static_cast<DStatus::value>(status);
    }

    // 3.1.2
    // Reading
    // read
    //   function: reads one sentence. The report holds its status; its
    // terms last until the session's next reading.
    DReport
    read(
        const std::string& _sentence
    )
    {
        DReport report;

        read(_sentence,
             report);

        return report;
    }

    // read
    //   function: reads one sentence into a report, returning its status.
    DStatus::value
    read(
        const std::string& _sentence,
        DReport&           _report
    )
    {
        _report.m_text    = _sentence;
        _report.m_session = m_session;

        return static_cast<DStatus::value>(::d_desc_read(m_session,
                                                         _report.m_text.data(),
                                                         _report.m_text.size(),
                                                         &_report.m_report));
    }

    // heard
    //   function: how the session's sentences have been written so far, the
    // evidence a reply echoes.
    const ::dj_desc_evidence&
    heard() const D_NOEXCEPT
    {
        static const ::dj_desc_evidence   none = ::dj_desc_evidence();
        const ::dj_desc_evidence*         seen = ::d_desc_heard(m_session);

        return (seen != D_NULLPTR) ? *seen : none;
    }

    // 3.1.3
    // Offering
    // offer
    //   function: offers a report's readings to a receiver, and tells it the
    // one it accepts. The report's status says what came of it (ok,
    // ambiguous, refused with a message and perhaps a suggestion, or
    // not_mine); the reply is what the receiver said.
    DReply
    offer(
        DReport&                  _report,
        const ::dj_desc_receiver& _receiver
    )
    {
        ::dj_desc_reply reply = ::dj_desc_reply();

        (void)::d_desc_offer(m_session,
                             _report.m_text.data(),
                             _report.m_text.size(),
                             &_receiver,
                             &_report.m_report,
                             &reply);

        return DReply(m_session,
                      reply);
    }

    DReply
    offer(
        DReport&   _report,
        DReceiver& _receiver
    )
    {
        return offer(_report,
                     _receiver.core());
    }

    // 3.1.4
    // Writing
    // say
    //   function: a term in words, in a style (the default when none); ""
    // when no construction says it.
    std::string
    say(
        const DTerm& _term
    )
    {
        return say(_term,
                   DStyle());
    }

    std::string
    say(
        const DTerm&  _term,
        const DStyle& _style
    )
    {
        writer say_it = { m_session, _term.core(), &_style.core() };

        return internal::whole_text(say_it);
    }

    // 3.1.5
    // Running a text
    // run
    //   function: reads every sentence of a text, offers each to the
    // receiver, and puts each line of each reply, refusal and suggestion,
    // written in the style. Returns the number of sentences not accepted.
    int
    run(
        const std::string&        _text,
        const ::dj_desc_receiver& _receiver,
        const DStyle&             _style,
        DPut&                     _put
    )
    {
        return ::d_desc_converse(m_session,
                                 _text.data(),
                                 _text.size(),
                                 &_receiver,
                                 &_style.core(),
                                 &internal::d_internal_desc_cpp_put,
                                 &_put);
    }

    int
    run(
        const std::string& _text,
        DReceiver&         _receiver,
        const DStyle&      _style,
        DPut&              _put
    )
    {
        return run(_text,
                   _receiver.core(),
                   _style,
                   _put);
    }

    // run
    //   function: as run, adding each line to _lines.
    int
    run(
        const std::string&        _text,
        const ::dj_desc_receiver& _receiver,
        const DStyle&             _style,
        std::vector<std::string>& _lines
    )
    {
        DLines lines;
        int    failed = run(_text,
                            _receiver,
                            _style,
                            lines);

        _lines.insert(_lines.end(),
                      lines.lines().begin(),
                      lines.lines().end());

        return failed;
    }

    int
    run(
        const std::string&        _text,
        DReceiver&                _receiver,
        const DStyle&             _style,
        std::vector<std::string>& _lines
    )
    {
        return run(_text,
                   _receiver.core(),
                   _style,
                   _lines);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename Receiver,
             typename Put>
    int run_with(const std::string& _text,
                 Receiver&          _receiver,
                 const DStyle&      _style,
                 Put&&              _put);
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    // 3.1.6
    // Ties
    // ties, set_ties
    //   functions: what the session does with readings that mean different
    // things at the best cost (desc_session.h, 3.7); and sets it, from
    // the next reading on, whole or as desc's djin holds it - whether to
    // part a tie, whether to offer a reading set aside, the rules as text,
    // the machine kept. 0, or DStatus::bad_argument, the session unchanged.
    const ::dj_desc_ties&
    ties() const D_NOEXCEPT
    {
        static const ::dj_desc_ties   none = ::dj_desc_ties();
        const ::dj_desc_ties*         held = ::d_desc_ties(m_session);

        return (held != D_NULLPTR) ? *held : none;
    }

    int
    set_ties(
        const ::dj_desc_ties& _ties
    ) D_NOEXCEPT
    {
        return ::d_desc_set_ties(m_session,
                                 &_ties);
    }

    int
    set_ties(
        unsigned           _accept,
        unsigned           _offer,
        const std::string& _rules
    ) D_NOEXCEPT
    {
        return ::d_desc_set_ties_text(m_session,
                                      _accept,
                                      _offer,
                                      _rules.data(),
                                      _rules.size());
    }

    // reader, set_reader
    //   functions: the reader that read the session's last sentence
    // (D_DESC_READER_GLR, step 5's parser, or D_DESC_READER_CHART, the chart
    // reader it replaced, kept as its oracle; desc_session.h, 3.3); and sets
    // the one it reads with from the next reading on. 0, or
    // DStatus::bad_argument, the session unchanged: the chart reader reads no
    // grammar whose category can begin with itself.
    unsigned
    reader() const D_NOEXCEPT
    {
        return ::d_desc_reader(m_session);
    }

    int
    set_reader(
        unsigned _reader
    ) D_NOEXCEPT
    {
        return ::d_desc_set_reader(m_session,
                                   _reader);
    }

    // 3.1.7
    // Terms
    // symbol, integer, number, text, list, term, keep
    //   functions: a term made in the session's scratch, which lasts until
    // the next reading (empty when the scratch is spent); term reads one
    // from its s-expression; keep copies one to last as long as the
    // session.
    DTerm
    symbol(
        const char* _name
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_symbol(m_session,
                                          _name));
    }

    DTerm
    integer(
        int64_t _value
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_integer(m_session,
                                           _value));
    }

    DTerm
    number(
        const ::dj_desc_number& _value
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_number(m_session,
                                          &_value));
    }

    DTerm
    text(
        const std::string& _words
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_text(m_session,
                                        _words.data(),
                                        _words.size()));
    }

    DTerm
    list(
        const DTerm* _items,
        std::size_t  _count
    )
    {
        std::vector<const ::dj_desc_term*>   items(_count);
        std::size_t                          i;

        for (i = 0; i < _count; ++i)
        {
            items[i] = _items[i].core();
        }

        return DTerm(m_session,
                     ::d_desc_term_list(m_session,
                                        (_count != 0u) ? &items[0] : D_NULLPTR,
                                        _count));
    }

    DTerm
    list(
        const std::vector<DTerm>& _items
    )
    {
        return list(_items.empty() ? D_NULLPTR : &_items[0],
                    _items.size());
    }

    DTerm
    term(
        const std::string& _expression
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_read(m_session,
                                        _expression.data(),
                                        _expression.size()));
    }

    DTerm
    keep(
        const DTerm& _term
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_keep(m_session,
                                        _term.core()));
    }

    // scope
    //   function: a meaning as a receiver of a domain takes it (L21 A,
    // d_desc_scope_meaning): each word with senses in other domains in its
    // domain's; "" for the core's.
    DTerm
    scope(
        const DTerm&       _meaning,
        const std::string& _domain
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_scope_meaning(m_session,
                                            _meaning.core(),
                                            _domain.empty()
                                                ? D_NULLPTR
                                                : _domain.c_str()));
    }

    // symbol_name
    //   function: a symbol's name ("" for none).
    std::string
    symbol_name(
        uint32_t _symbol
    ) const
    {
        return std::string(::d_desc_symbol_text(m_session,
                                                _symbol));
    }

    ::dj_desc* core() const D_NOEXCEPT
    {
        return m_session;
    }

protected:
    ::dj_desc* m_session;

private:
    // writer
    //   struct: d_desc_say, as whole_text calls a writer.
    struct writer
    {
        ::dj_desc*               session;
        const ::dj_desc_term*    term;
        const ::dj_desc_style*   style;

        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return ::d_desc_say(session,
                                term,
                                style,
                                _out,
                                _capacity);
        }
    };
};

// 3.2    DSession
//------------------------------------------------------------------------------
// DSession
//   class: a desc session, which it owns and frees, for a language, with
// the language's core lexicon and grammar loaded. One that could not be
// made (a fault of the language, or no memory) is not open. Lexicons it uses
// must outlive it. Not copyable; movable from C++11.
class DSession : public DObject,
                 public DSessionView
{
    D_DESC_OBJECT(DSession, DObject)

public:
    explicit DSession(
        const ::dj_desc_language& _language
    ) D_NOEXCEPT
        : DObject(),
          DSessionView(::d_desc_new(&_language))
    {}

    // a session of a C++ language, whose hooks are its object's; the
    // language must outlive the session
    explicit DSession(
        const DLanguage& _language
    ) D_NOEXCEPT
        : DObject(),
          DSessionView(::d_desc_new(&_language.core()))
    {}

    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " +
               ( is_open() ? std::string(language()->tag)
                           : std::string("(not open)") );
    }

    ~DSession()
    {
        ::d_desc_free(m_session);
    }

#if (D_MOVE_ENABLED == 1)
    DSession(
        DSession&& _other
    ) D_NOEXCEPT
        : DObject(),
          DSessionView(_other.m_session)
    {
        _other.m_session = D_NULLPTR;
    }

    DSession&
    operator=(
        DSession&& _other
    ) D_NOEXCEPT
    {
        if (this != &_other)
        {
            ::d_desc_free(m_session);
            m_session        = _other.m_session;
            _other.m_session = D_NULLPTR;
        }

        return *this;
    }

    explicit operator bool() const D_NOEXCEPT
    {
        return is_open();
    }

#endif  // D_MOVE_ENABLED

private:
    D_DELETED_FN(DSession(const DSession&))
    D_DELETED_FN(DSession& operator=(const DSession&))
};


// 3.3    DPack
//------------------------------------------------------------------------------
// DPack
//   class: a pack a session holds while this lives (desc_pack.h): loaded
// from its text when made, and unloaded when destroyed. One the session
// would not hold is not loaded, and says why: its status, and why. It must
// not outlive its session. The same text made into two DPacks is one pack,
// held twice. Not copyable; movable from C++11.
class DPack : public DObject
{
    D_DESC_OBJECT(DPack, DObject)

public:
    DPack(
        DSessionView&                       _session,
        const std::string&                  _text,
        unsigned                            _flags  = 0u,
        const ::dj_desc_pack_limits*        _limits = D_NULLPTR
    )
        : DObject(),
          m_session(_session.core()),
          m_pack(D_NULLPTR),
          m_status(DStatus::bad_argument),
          m_why()
    {
        char why[D_DESC_REPORT_TEXT];

        why[0]   = '\0';
        m_status = static_cast<DStatus::value>(::d_desc_pack_load(m_session,
                                                                  _text.data(),
                                                                  _text.size(),
                                                                  _flags,
                                                                  _limits,
                                                                  &m_pack,
                                                                  why,
                                                                  sizeof(why)));
        m_why    = why;
    }

    ~DPack()
    {
        if (m_pack != D_NULLPTR)
        {
            (void)::d_desc_pack_unload(m_session,
                                       m_pack);
        }
    }

    bool is_loaded() const D_NOEXCEPT
    {
        return (m_pack != D_NULLPTR);
    }

    DStatus::value status() const D_NOEXCEPT
    {
        return m_status;
    }

    const std::string& why() const D_NOEXCEPT
    {
        return m_why;
    }

    // name, version, receiver, trusted
    //   functions: what its header says ("" and 0 when not loaded); and
    // whether the session trusted its stamp.
    std::string
    name() const
    {
        return is_loaded() ? std::string(::d_desc_pack_name(m_pack))
                           : std::string();
    }

    unsigned long
    version() const D_NOEXCEPT
    {
        return ::d_desc_pack_version(m_pack);
    }

    std::string
    receiver() const
    {
        const char* name = ::d_desc_pack_receiver(m_pack);

        return (name != D_NULLPTR) ? std::string(name) : std::string();
    }

    bool
    trusted() const D_NOEXCEPT
    {
        return (::d_desc_pack_trusted(m_pack) != 0);
    }

    // say
    //   function: a message by its key, or "" for a key it has not.
    std::string
    say(
        const std::string& _key
    ) const
    {
        const char* message = ::d_desc_pack_say(m_pack,
                                                _key.c_str());

        return (message != D_NULLPTR) ? std::string(message) : std::string();
    }

    ::dj_desc_pack* core() const D_NOEXCEPT
    {
        return m_pack;
    }

    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " +
               ( is_loaded() ? name() : std::string("(not loaded)") );
    }

#if (D_MOVE_ENABLED == 1)
    DPack(
        DPack&& _other
    ) D_NOEXCEPT
        : DObject(),
          m_session(_other.m_session),
          m_pack(_other.m_pack),
          m_status(_other.m_status),
          m_why(std::move(_other.m_why))
    {
        _other.m_pack = D_NULLPTR;
    }

    DPack&
    operator=(
        DPack&& _other
    ) D_NOEXCEPT
    {
        if (this != &_other)
        {
            if (m_pack != D_NULLPTR)
            {
                (void)::d_desc_pack_unload(m_session,
                                           m_pack);
            }

            m_session     = _other.m_session;
            m_pack        = _other.m_pack;
            m_status      = _other.m_status;
            m_why         = std::move(_other.m_why);
            _other.m_pack = D_NULLPTR;
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

private:
    D_DELETED_FN(DPack(const DPack&))
    D_DELETED_FN(DPack& operator=(const DPack&))

    ::dj_desc*        m_session;
    ::dj_desc_pack*   m_pack;
    DStatus::value    m_status;
    std::string       m_why;
};


//==============================================================================
// 4.  LAMBDAS (C++11)
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    // call_put
    //   struct: calls a put, which returns bool (false stops) or nothing.
    template<typename Put,
             typename Result = decltype(std::declval<Put&>()(
                                   std::declval<const std::string&>()))>
    struct call_put
    {
        static bool
        call(
            Put&               _put,
            const std::string& _line
        )
        {
            return static_cast<bool>(_put(_line));
        }
    };

    template<typename Put>
    struct call_put<Put, void>
    {
        static bool
        call(
            Put&               _put,
            const std::string& _line
        )
        {
            _put(_line);

            return true;
        }
    };

    // put_fn
    //   class: a DPut over a callable.
    template<typename Put>
    class put_fn : public DPut
    {
    public:
        explicit put_fn(
            Put& _put
        )
            : m_put(_put)
        {}

        bool
        put(
            const std::string& _line
        ) D_OVERRIDE
        {
            return call_put<Put>::call(m_put,
                                       _line);
        }

    private:
        Put& m_put;
    };

NS_END  // internal

// 4.1    DReceiverFn
//------------------------------------------------------------------------------
// DReceiverFn
//   class: a receiver whose accept is a callable, taking (DSessionView&,
// const DTerm&, bool dry, DReply&) and returning DStatus::value.
template<typename Accept>
class DReceiverFn : public DReceiver
{
    D_DESC_OBJECT(DReceiverFn, DReceiver)

public:
    DReceiverFn(
        const std::string& _name,
        Accept             _accept
    )
        : DReceiver(_name),
          m_accept(std::move(_accept))
    {}

protected:
    DStatus::value
    accept(
        DSessionView& _session,
        const DTerm&  _meaning,
        bool          _dry,
        DReply&       _reply
    ) D_OVERRIDE
    {
        return m_accept(_session,
                        _meaning,
                        _dry,
                        _reply);
    }

private:
    Accept m_accept;
};

// make_receiver
//   function: a DReceiverFn, its callable's type deduced.
template<typename Accept>
DReceiverFn<Accept>
make_receiver(
    const std::string& _name,
    Accept             _accept
)
{
    return DReceiverFn<Accept>(_name, std::move(_accept));
}

// 4.2    DSessionView::run_with
//------------------------------------------------------------------------------
// DSessionView::run_with
//   function: run, putting each line to a callable taking the line (and
// returning false to stop, or nothing).
template<typename Receiver,
         typename Put>
int
DSessionView::run_with(
    const std::string& _text,
    Receiver&          _receiver,
    const DStyle&      _style,
    Put&&              _put
)
{
    internal::put_fn<typename std::remove_reference<Put>::type> put(_put);

    return run(_text,
               _receiver,
               _style,
               put);
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 5.  THE C BOUNDARY
//==============================================================================

// 5.1    d_internal_desc_cpp_accept (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    extern "C"
    {
        // d_internal_desc_cpp_accept
        //   function: a DReceiver as a C receiver: its reply copied in and
        // out, and an exception it throws turned into a refusal, so that
        // none reaches desc's C frames.
        inline int
        d_internal_desc_cpp_accept(
            void*                 _context,
            ::dj_desc*            _session,
            const ::dj_desc_term* _meaning,
            int                   _dry,
            ::dj_desc_reply*      _reply
        )
        {
            DReceiver*   receiver = static_cast<DReceiver*>(_context);
            DSessionView session(_session);
            DReply       reply(_session,
                               *_reply);
            int          status;

#if D_ENV_CPP98_HAS_EXCEPTION
            try
            {
                status = receiver->answer(session,
                                          DTerm(_session,
                                                _meaning),
                                          (_dry != 0),
                                          reply);
            }
            catch (...)
            {
                const ::dj_desc_language* language =
                    ::d_desc_language(_session);
                const char* const* messages = (language != D_NULLPTR)
                                                  ? language->messages
                                                  : D_NULLPTR;
                const char* failed = "The receiver stopped on an error.";

                // the language's own words for it, when it has them
                if ( (messages != D_NULLPTR) &&
                     (messages[D_DESC_MESSAGE_FAILED] != D_NULLPTR) )
                {
                    failed = messages[D_DESC_MESSAGE_FAILED];
                }

                reply  = DReply(_session,
                                ::dj_desc_reply());
                status = static_cast<int>(reply.refuse(failed));
            }
#else
            status = receiver->answer(session,
                                      DTerm(_session,
                                            _meaning),
                                      (_dry != 0),
                                      reply);
#endif  // D_ENV_CPP98_HAS_EXCEPTION

            *_reply = reply.core();

            return status;
        }
    }

NS_END  // internal

// 5.2    d_internal_desc_cpp_put (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    extern "C"
    {
        // d_internal_desc_cpp_put
        //   function: a DPut as run's C put; an exception it throws stops the
        // run.
        inline int
        d_internal_desc_cpp_put(
            void*       _context,
            const char* _text,
            std::size_t _size
        )
        {
            DPut* put = static_cast<DPut*>(_context);

#if D_ENV_CPP98_HAS_EXCEPTION
            try
            {
                return put->put(std::string(_text,
                                            _size)) ? 0 : 1;
            }
            catch (...)
            {
                return 1;
            }
#else
            return put->put(std::string(_text,
                                        _size)) ? 0 : 1;
#endif  // D_ENV_CPP98_HAS_EXCEPTION
        }
    }

NS_END  // internal


NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_SESSION_HPP
