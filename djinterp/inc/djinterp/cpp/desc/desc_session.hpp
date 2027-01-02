/*******************************************************************************
* djinterp [desc]                                               desc_session.hpp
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
* reply.refuse(why). One given what its pack says its sentences mean
* (set_logic, desc_logic.hpp) is given logic forms, one for all the ways there
* are to say a thing.
*   Several receivers share a session (DS92 A, DS96 A): session.run(text,
* receivers, style, lines) offers each sentence to the group, a std::vector
* of C receivers or of DReceivers, and set_clarify(D_DESC_CLARIFY_ASK) has
* the session ask which is meant where more than one would take it. A
* DReceiver says what a question calls it by overriding called().
*
* OPTIONS
* -------
*   The DStyle each write is given; a session's ties (ties, set_ties):
* whether it parts readings that mean different things at the best cost,
* by which rules, and whether it offers the ones the rules set aside; and
* the reader it reads with (reader, set_reader): step 5's parser, or the
* chart reader it replaced, kept only as the parser's oracle; whether it
* asks which is meant (clarify, set_clarify) and below how many it answers a
* question for each (clarify_list, set_clarify_list); and whether its
* readings fold a variant into its fact (fold, set_fold; DS137 C), a
* DReport's said giving what was said; whether a word's 's reads as "is"
* (set_noun_is), whether a sentence is said back as what it was taken to mean
* (set_meant), whether a check says each finding (set_check_all), and the
* reader's tables: their exact pass (set_lr_exact), their budget, past which
* the chart reader reads (set_lr_budget, a DReport's fallback), and whether
* a grammar that makes a conflict no line declares is refused
* (set_grammar_strict) or taken and said (undeclared).
*
* CONFIGURATION
* -------------
*   cfg_desc_session.h. C++98 or later; from C++11 a DSession moves, and
* run_with and DReceiverFn take lambdas.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_session.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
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
         7.  Asking which is meant
         8.  One meaning for each fact
         9.  Reading and its tables
         10. Terms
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
    3.  d_internal_desc_cpp_called (internal)
*/

#ifndef DJINTERP_DESC_SESSION_HPP
#define DJINTERP_DESC_SESSION_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "./desc_common.hpp"          // NS_DESC, DStatus, whole_text
#include "./desc_object.hpp"          // DObject, DMeta, object_cast
#include "./desc_language.hpp"        // DLanguage
#include "./desc_term.hpp"            // DTerm
#include "./desc_lexicon.hpp"         // DLexicon, DSource
#include "./desc_style.hpp"           // DStyle
#include "../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // int64_t, uint32_t,
                                                    // uint64_t

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <type_traits>  // std::remove_reference
    #include <utility>      // std::declval, std::move
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_DESC

// forward declarations
class DSessionView;


//==============================================================================
// 1.  WHAT A READING GIVES
//==============================================================================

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
    /**
     * @brief A report of no reading: its status DStatus::bad_argument.
     */
    DReport()
        : m_report(),
          m_text(),
          m_session(D_NULLPTR)
    {
        m_report.status = D_DESC_BAD_ARGUMENT;
    }

    /**
     * @brief What reading came to.
     *
     * @return the status.
     */
    DStatus::value
    status() const D_NOEXCEPT
    {
        return static_cast<DStatus::value>(m_report.status);
    }

    /**
     * @brief Whether it read.
     *
     * @return true when the status is DStatus::ok.
     */
    bool ok() const D_NOEXCEPT
    {
        return (m_report.status == D_DESC_OK);
    }

    /**
     * @brief How many readings it kept: the best first, by cost.
     *
     * @return the count.
     */
    std::size_t
    count() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.count);
    }

    /**
     * @brief How many readings it found.
     *
     * @return the count, the kept among them.
     */
    std::size_t
    found() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.found);
    }

    /**
     * @brief One of the readings kept.
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return its meaning, which lasts until the session's next reading; empty
     *         past the end.
     */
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

    /**
     * @brief What a reading said, before its meaning was folded into its
     *        fact's (DS137 C): the meaning itself where nothing folded.
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return the meaning as said, which lasts until the session's next
     *         reading; empty past the end.
     */
    DTerm
    said(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count())
                   ? DTerm(m_session,
                           (m_report.readings[_index].said != NULL)
                               ? m_report.readings[_index].said
                               : m_report.readings[_index].meaning)
                   : DTerm();
    }

    /**
     * @brief A reading's penalty: lower reads better.
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return the penalty; 0 past the end.
     */
    unsigned
    penalty(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].penalty : 0u;
    }

    /**
     * @brief The filler words a reading left out, each costing 1 when readings
     *        are ranked (DS6 A).
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return how many; 0 past the end.
     */
    unsigned
    left_out(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].left_out : 0u;
    }

    /**
     * @brief The name of the construction that read a reading.
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return the name; "" past the end.
     */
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

    /**
     * @brief A reading's rank among the readings of its cost, as the session's
     *        ties placed it; readings the rules do not part share one.
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return the rank, 0 first; 0 past the end.
     */
    unsigned
    rank(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].rank : 0u;
    }

    /**
     * @brief How many readings meant different things at the best cost.
     *
     * @return the count; 0 for none.
     */
    std::size_t
    tied() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.tied);
    }

    /**
     * @brief The rule that left one of the tied readings first.
     *
     * @return D_DESC_TIE_*; 0 if none did.
     */
    unsigned parted() const D_NOEXCEPT
    {
        return m_report.parted;
    }

    /**
     * @brief How many parts a reading has (parts).
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return the count; 0 past the end, or past D_CFG_DESC_PARTS.
     */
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

    /**
     * @brief A reading's parts: each construction and list that read it, where
     *        it stood and the part it is in, the whole first.
     *
     * @param[in] _index  the reading's index, from 0; 0 by default.
     * @return the parts; NULL past the end.
     */
    const ::dj_desc_part*
    parts(
        std::size_t _index = 0u
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? m_report.readings[_index].parts
                                  : D_NULLPTR;
    }

    /**
     * @brief Why it did not read, or why it was refused.
     *
     * @return the message; "" when it read.
     */
    std::string message() const
    {
        return m_report.message;
    }

    /**
     * @brief A nearby sentence that would read.
     *
     * @return the sentence; "" for none.
     */
    std::string suggestion() const
    {
        return m_report.suggestion;
    }

    /**
     * @brief The words left out to read it.
     *
     * @return the words; "" for none.
     */
    std::string ignored() const
    {
        return m_report.ignored;
    }

    /**
     * @brief The reading taken, said back as it would be written, where it saw
     *        past a slip ("(I read that as: I am ready.)"; L22 A).
     *
     * @return the words; "" for none.
     */
    std::string read_as() const
    {
        return m_report.read_as;
    }

    /**
     * @brief How many conflicts no line declares the tables it was read with
     *        have (DS142 C; DSessionView::undeclared says them).
     *
     * @return the count; 0 for none.
     */
    unsigned
    undeclared() const D_NOEXCEPT
    {
        return static_cast<unsigned>(m_report.undeclared);
    }

    /**
     * @brief Whether it was read with the chart reader, the tables past their
     *        budget (DS142 C; DSessionView::set_lr_budget).
     *
     * @return true when it was.
     */
    bool
    fallback() const D_NOEXCEPT
    {
        return (m_report.fallback != 0u);
    }

    /**
     * @brief Where reading stopped.
     *
     * @return a byte of the sentence.
     */
    std::size_t
    stop() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_report.stop);
    }

    /**
     * @brief What the first reading saw of how the sentence was written.
     *
     * @return the evidence.
     */
    const ::dj_desc_evidence&
    seen() const D_NOEXCEPT
    {
        return m_report.seen;
    }

    /**
     * @brief The sentence read.
     *
     * @return the sentence.
     */
    const std::string& text() const D_NOEXCEPT
    {
        return m_text;
    }

    /**
     * @brief The C report.
     *
     * @return the report.
     */
    ::dj_desc_report& core() D_NOEXCEPT
    {
        return m_report;
    }

    /**
     * @brief The C report.
     *
     * @return the report.
     */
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
    /**
     * @brief An empty reply.
     */
    DReply() D_NOEXCEPT
        : m_reply(),
          m_session(D_NULLPTR)
    {}

    /**
     * @brief A copy of a C reply.
     *
     * @param[in] _session  the session its terms are of.
     * @param[in] _reply    the reply.
     */
    DReply(
        const ::dj_desc*       _session,
        const ::dj_desc_reply& _reply
    ) D_NOEXCEPT
        : m_reply(_reply),
          m_session(_session)
    {}

    /**
     * @brief Adds a term to say, after those before it.
     *
     * @param[in] _term  the term.
     * @return true when added; false when the reply holds D_DESC_REPLY_TERMS
     *         already, or the term is empty.
     */
    bool
    say(
        const DTerm& _term
    ) D_NOEXCEPT
    {
        // no term, or no room for another
        if ( (!_term.valid()) ||
             (m_reply.count >= D_DESC_REPLY_TERMS) )
        {
            return false;
        }

        m_reply.say[m_reply.count] = _term.core();
        ++m_reply.count;

        return true;
    }

    /**
     * @brief Refuses, saying why, and naming the part refused where there is
     *        one.
     *
     * @param[in] _why    why; cut to the reply's room.
     * @param[in] _about  the part refused; empty by default, for none.
     * @return DStatus::refused, for a receiver to return.
     */
    DStatus::value
    refuse(
        const std::string& _why,
        const DTerm&       _about = DTerm()
    ) D_NOEXCEPT
    {
        std::size_t size = _why.size();

        // why cut to fit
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

    /**
     * @brief How many terms the reply says.
     *
     * @return the count.
     */
    std::size_t
    count() const D_NOEXCEPT
    {
        return static_cast<std::size_t>(m_reply.count);
    }

    /**
     * @brief One of the terms the reply says.
     *
     * @param[in] _index  its index, from 0.
     * @return the term; empty past the end.
     */
    DTerm
    said(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return (_index < count()) ? DTerm(m_session,
                                          m_reply.say[_index])
                                  : DTerm();
    }

    /**
     * @brief Why the receiver refused.
     *
     * @return why; "" when it did not.
     */
    std::string why() const
    {
        return m_reply.why;
    }

    /**
     * @brief The part the receiver refused.
     *
     * @return the part; empty for none.
     */
    DTerm about() const D_NOEXCEPT
    {
        return DTerm(m_session,
                     m_reply.about);
    }

    /**
     * @brief The C reply.
     *
     * @return the reply.
     */
    ::dj_desc_reply& core() D_NOEXCEPT
    {
        return m_reply;
    }

    /**
     * @brief The C reply.
     *
     * @return the reply.
     */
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
    /**
     * @brief Frees what a derived class holds.
     */
    virtual ~DPut()
    {}

    /**
     * @brief Puts a line the run wrote.
     *
     * @param[in] _line  the line.
     * @return true to go on; false to stop the run.
     */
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
    /**
     * @brief No lines.
     */
    DLines()
        : m_lines()
    {}

    /**
     * @brief Keeps a line.
     *
     * @param[in] _line  the line.
     * @return true: go on.
     */
    bool
    put(
        const std::string& _line
    ) D_OVERRIDE
    {
        m_lines.push_back(_line);

        return true;
    }

    /**
     * @brief The lines kept.
     *
     * @return the lines.
     */
    const std::vector<std::string>&
    lines() const D_NOEXCEPT
    {
        return m_lines;
    }

    /**
     * @brief The lines kept, joined by a separator.
     *
     * @param[in] _separator  the separator; "\n" by default.
     * @return the lines joined.
     */
    std::string
    joined(
        const char* _separator = "\n"
    ) const
    {
        std::string out;
        std::size_t i;

        // each line, the separator between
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

    /**
     * @brief Drops the lines kept.
     */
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
        /**
         * @brief A DReceiver as a C receiver: its reply copied in and out, and
         *        an exception it throws turned into a refusal, so that none
         *        reaches desc's C frames.
         *
         * @param[out]    _context  the DReceiver.
         * @param[out]    _session  the session.
         * @param[in]     _meaning  the reading's meaning.
         * @param[in]     _dry      1 when only asked whether it would accept
         *                          it; 0 to act on it.
         * @param[in,out] _reply    the reply.
         * @return what the receiver's accept returns; DStatus::refused when it
         *         threw.
         */
        inline
        int
        d_internal_desc_cpp_accept(
            void*                   _context,
            ::dj_desc*              _session,
            const ::dj_desc_term*   _meaning,
            int                     _dry,
            ::dj_desc_reply*        _reply
        );

        /**
         * @brief A put as a C put: the line to a DPut.
         *
         * @param[out] _context  the DPut.
         * @param[in]  _text     the line.
         * @param[in]  _size     its size, in bytes.
         * @return 0 to go on; 1 when the DPut stops the run, or threw.
         */
        inline
        int
        d_internal_desc_cpp_put(
            void*       _context,
            const char* _text,
            std::size_t _size
        );

        /**
         * @brief A DReceiver's called() as a C receiver's call: what a
         *        question calls it by; an exception it throws gives none.
         *
         * @param[out]    _context  the DReceiver.
         * @param[in,out] _session  the session.
         * @return the term; NULL for none.
         */
        inline
        const ::dj_desc_term*
        d_internal_desc_cpp_called(
            void*      _context,
            ::dj_desc* _session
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
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DReceiver, DObject)

public:
    /**
     * @brief A receiver, its C receiver calling this object's accept.
     *
     * @param[in] _name    its name, copied.
     * @param[in] _domain  its domain, copied, whose senses it takes (L21 A); ""
     *                     by default, for the core's alone.
     */
    explicit
    DReceiver(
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
        m_receiver.call        = &internal::d_internal_desc_cpp_called;
    }

    /**
     * @brief Frees what a derived class holds.
     */
    virtual ~DReceiver()
    {}

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes _other's name, domain and C receiver, which then calls this
     *        object.
     *
     * @param[in,out] _other  the receiver to take.
     */
    DReceiver(
        DReceiver&& _other
    ) D_NOEXCEPT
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

    /**
     * @brief What the C boundary calls: accept, for a reading.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _meaning  the reading's meaning.
     * @param[in]     _dry      true when only asked whether it would accept it;
     *                          false to act on it.
     * @param[in,out] _reply    its reply: the terms to say, or why it refuses.
     * @return what accept returns, as the C core's code.
     */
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

    /**
     * @brief The receiver's name.
     *
     * @return the name.
     */
    const std::string& name() const D_NOEXCEPT
    {
        return m_name;
    }

    /**
     * @brief The receiver's domain.
     *
     * @return the domain; "" for the core's.
     */
    const std::string& domain() const D_NOEXCEPT
    {
        return m_domain;
    }

    /**
     * @brief What a question calls the receiver when several would take a
     *        sentence (DS96 A), such as (name todo), made in the session's
     *        scratch; the session calls it through the C receiver's call.
     *
     * @param[in,out] _session  the session.
     * @return the term; empty, as by default, for the session to call it by
     *         its kind or its place.
     */
    virtual DTerm
    called(
        DSessionView& _session
    )
    {
        (void)_session;

        return DTerm();
    }

    /**
     * @brief Gives the receiver what its pack says its sentences mean
     *        (desc_logic.hpp; DS99 A): from then, accept is given logic forms
     *        in place of meanings, and the session refuses what the
     *        declarations refuse.
     *
     * @param[in] _logic  the declarations, which must outlive the receiver's
     *                    use: DLogicView's core, or a pack's
     *                    (d_desc_pack_logic); NULL for meanings again.
     */
    void
    set_logic(
        ::dj_desc_logic* _logic
    ) D_NOEXCEPT
    {
        m_receiver.logic = _logic;

        return;
    }

    /**
     * @brief What the receiver's sentences mean, where it is given logic forms.
     *
     * @return the declarations, or NULL for a receiver given meanings.
     */
    ::dj_desc_logic*
    logic() const D_NOEXCEPT
    {
        return m_receiver.logic;
    }

    /**
     * @brief The C receiver this object holds, which a session is offered.
     *
     * @return the receiver.
     */
    const ::dj_desc_receiver& core() const D_NOEXCEPT
    {
        return m_receiver;
    }

    /**
     * @brief The receiver in words: its class's name and its own.
     *
     * @return "DTally tally".
     */
    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " + m_name;
    }

protected:
    /**
     * @brief What the receiver does with a reading. It acts only when not _dry,
     *        and only on the reading it accepts.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _meaning  the reading's meaning, or its logic form
     *                          (set_logic).
     * @param[in]     _dry      true when only asked whether it would accept it;
     *                          false to act on it.
     * @param[in,out] _reply    its reply: the terms to say, or why it refuses.
     * @return DStatus::ok when it means this reading (and, unless _dry, has
     *         acted on it); DStatus::not_mine when it is not something it
     *         reads; or _reply.refuse(why).
     */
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
private:
    // writer
    //   struct: d_desc_say, as whole_text calls a writer.
    struct writer
    {
        /**
         * @brief Says the term in the style: d_desc_say.
         *
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole text has, cut or not.
         */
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

        ::dj_desc*               session;
        const ::dj_desc_term*    term;
        const ::dj_desc_style*   style;
    };

    // led_writer
    //   struct: d_desc_say_led, as whole_text calls a writer.
    struct led_writer
    {
        /**
         * @brief Says a reply's term, led: d_desc_say_led.
         *
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole text has, cut or not.
         */
        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return ::d_desc_say_led(session,
                                    reply,
                                    index,
                                    style,
                                    _out,
                                    _capacity);
        }

        ::dj_desc*               session;
        const ::dj_desc_reply*   reply;
        std::size_t              index;
        const ::dj_desc_style*   style;
    };

    /**
     * @brief A group of C++ receivers as C receivers: each one's core().
     *
     * @param[in] _receivers  the group; a NULL among them stays NULL.
     * @return the C receivers.
     */
    static std::vector<const ::dj_desc_receiver*>
    internal_group(
        const std::vector<DReceiver*>& _receivers
    )
    {
        std::vector<const ::dj_desc_receiver*> group(_receivers.size(),
                                                     D_NULLPTR);
        std::size_t                            i;

        // each one's C receiver
        for (i = 0; i < _receivers.size(); ++i)
        {
            group[i] = (_receivers[i] != D_NULLPTR) ? &_receivers[i]->core()
                                                    : D_NULLPTR;
        }

        return group;
    }

public:
    /**
     * @brief A view of a session it does not own.
     *
     * @param[in,out] _session  the session; may be NULL.
     */
    explicit
    DSessionView(
        ::dj_desc* _session
    ) D_NOEXCEPT
        : m_session(_session)
    {}

    /**
     * @brief Whether there is a session.
     *
     * @return true when it is not NULL.
     */
    bool is_open() const D_NOEXCEPT
    {
        return (m_session != D_NULLPTR);
    }

    /**
     * @brief The session's language.
     *
     * @return the language; NULL for none.
     */
    const ::dj_desc_language*
    language() const D_NOEXCEPT
    {
        return ::d_desc_language(m_session);
    }

    // 3.1.1
    // Words and grammar
    /**
     * @brief Reads through a lexicon, above those used before it.
     *
     * @param[in] _lexicon  the lexicon; it must outlive the session.
     * @return 0; DStatus::bad_argument for another language's, or too many.
     */
    int
    use(
        const DLexicon& _lexicon
    ) D_NOEXCEPT
    {
        return ::d_desc_use(m_session,
                            _lexicon.core());
    }

    /**
     * @brief Reads through a C lexicon, above those used before it.
     *
     * @param[in] _lexicon  the lexicon; it must outlive the session.
     * @return 0; DStatus::bad_argument for another language's, or too many.
     */
    int
    use(
        const ::dj_desc_lexicon* _lexicon
    ) D_NOEXCEPT
    {
        return ::d_desc_use(m_session,
                            _lexicon);
    }

    /**
     * @brief Stops reading through a lexicon it used.
     *
     * @param[in] _lexicon  the lexicon.
     * @return 0; DStatus::bad_argument for one it does not use.
     */
    int
    unuse(
        const DLexicon& _lexicon
    ) D_NOEXCEPT
    {
        return ::d_desc_unuse(m_session,
                              _lexicon.core());
    }

    /**
     * @brief Adds .lex words to the session's own lexicon, its top layer.
     *
     * @param[in]  _words  the words.
     * @param[out] _why    where given, what is wrong with the first bad line;
     *                     "" when none is.
     * @return 0; else the first bad line's number.
     */
    int
    define(
        const std::string& _words,
        std::string*       _why = D_NULLPTR
    )
    {
        char      why[256] = { 0 };
        const int line     = ::d_desc_lexicon_load(::d_desc_words(m_session),
                                                   _words.data(),
                                                   _words.size(),
                                                   why,
                                                   sizeof(why));

        // why, where asked
        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return line;
    }

    /**
     * @brief Adds a grammar text's constructions.
     *
     * @param[in]  _constructions  the constructions.
     * @param[out] _why            where given, what is wrong with the first bad
     *                             line; "" when none is.
     * @return 0; else the first bad line's number; -2 for a conflict no line
     *         declares, where the session is strict (set_grammar_strict;
     *         DS142 C).
     */
    int
    grammar(
        const std::string& _constructions,
        std::string*       _why = D_NULLPTR
    )
    {
        char      why[2048] = { 0 };
        const int line     = ::d_desc_grammar(m_session,
                                              _constructions.data(),
                                              _constructions.size(),
                                              why,
                                              sizeof(why));

        // why, where asked
        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return line;
    }

    /**
     * @brief The digest of the set of grammars the session holds - the core's,
     *        the program's, its packs' - which a pack's "checked" names
     *        (d_desc_digest).
     *
     * @return the digest.
     */
    uint64_t
    digest() D_NOEXCEPT
    {
        return ::d_desc_digest(m_session);
    }

    /**
     * @brief Checks the set of grammars the session holds, and reads each
     *        pack's corpus (d_desc_check).
     *
     * @param[out] _why  where given, why it refused; "" when it did not.
     * @return DStatus::ok; DStatus::refused when a check fails.
     */
    DStatus::value
    check(
        std::string* _why = D_NULLPTR
    )
    {
        char      why[D_DESC_REPORT_TEXT] = { 0 };
        const int status                  = ::d_desc_check(m_session,
                                                           why,
                                                           sizeof(why));

        // why, where asked
        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return static_cast<DStatus::value>(status);
    }

    // 3.1.2
    // Reading
    /**
     * @brief Reads one sentence.
     *
     * @param[in] _sentence  the sentence.
     * @return the report: its status, and its terms, which last until the
     *         session's next reading.
     */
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

    /**
     * @brief Reads one sentence into a report.
     *
     * @param[in]     _sentence  the sentence.
     * @param[in,out] _report    the report.
     * @return the report's status.
     */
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

    /**
     * @brief How the session's sentences have been written so far: the evidence
     *        a reply echoes.
     *
     * @return the evidence.
     */
    const ::dj_desc_evidence&
    heard() const D_NOEXCEPT
    {
        static const ::dj_desc_evidence   none = ::dj_desc_evidence();
        const ::dj_desc_evidence*         seen = ::d_desc_heard(m_session);

        return (seen != D_NULLPTR) ? *seen : none;
    }

    // 3.1.3
    // Offering
    /**
     * @brief Offers a report's readings to a receiver, and tells it the one it
     *        accepts.
     *
     * @param[in,out] _report    the report, read; its status says what came of
     *                           it: ok, ambiguous, refused with a message and
     *                           perhaps a suggestion, or not_mine.
     * @param[in]     _receiver  the receiver.
     * @return what the receiver said.
     */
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

    /**
     * @brief Offers a report's readings to a C++ receiver, and tells it the one
     *        it accepts (offer).
     *
     * @param[in,out] _report    the report, read; its status says what came of
     *                           it.
     * @param[in,out] _receiver  the receiver.
     * @return what the receiver said.
     */
    DReply
    offer(
        DReport&   _report,
        DReceiver& _receiver
    )
    {
        return offer(_report,
                     _receiver.core());
    }

    /**
     * @brief Offers a report's readings to a group of receivers
     *        (d_desc_offer_group, DS92 A): the one that would take it acts;
     *        where several would, the session asks which is meant, answers
     *        each, or refuses, as its clarify settings say.
     *
     * @param[in,out] _report     the report, read; its status says what came
     *                            of it, asked among them.
     * @param[in]     _receivers  the group, C receivers; a DReceiver's core()
     *                            among them is one too.
     * @return what was said back.
     */
    DReply
    offer(
        DReport&                                     _report,
        const std::vector<const ::dj_desc_receiver*>& _receivers
    )
    {
        ::dj_desc_reply reply = ::dj_desc_reply();

        (void)::d_desc_offer_group(m_session,
                                   _report.m_text.data(),
                                   _report.m_text.size(),
                                   _receivers.empty() ? D_NULLPTR
                                                      : &_receivers[0],
                                   _receivers.size(),
                                   &_report.m_report,
                                   &reply);

        return DReply(m_session,
                      reply);
    }

    /**
     * @brief offer, to a group of C++ receivers.
     *
     * @param[in,out] _report     the report, read.
     * @param[in]     _receivers  the group.
     * @return what was said back.
     */
    DReply
    offer(
        DReport&                       _report,
        const std::vector<DReceiver*>& _receivers
    )
    {
        return offer(_report,
                     internal_group(_receivers));
    }

    // 3.1.4
    // Writing
    /**
     * @brief A term in words, in the default style.
     *
     * @param[in] _term  the term.
     * @return the words; "" when no construction says it.
     */
    std::string
    say(
        const DTerm& _term
    )
    {
        return say(_term,
                   DStyle());
    }

    /**
     * @brief A term in words, in a style.
     *
     * @param[in] _term   the term.
     * @param[in] _style  the style.
     * @return the words; "" when no construction says it.
     */
    std::string
    say(
        const DTerm&  _term,
        const DStyle& _style
    )
    {
        writer say_it = { m_session, _term.core(), &_style.core() };

        return internal::whole_text(say_it);
    }

    /**
     * @brief Gives back the session's scratch, as its next reading would
     *        (d_desc_scratch_clear; DS188 A): for a host that writes the terms
     *        it reads and reads no sentence between, once it holds none.
     *
     * @return 0; DStatus::bad_argument with no session.
     * @post every DTerm and DReport of the session before is invalid.
     */
    int
    clear_scratch() D_NOEXCEPT
    {
        return ::d_desc_scratch_clear(m_session);
    }

    // 3.1.5
    // Running a text
    /**
     * @brief Reads every sentence of a text, offers each to a receiver, and
     *        puts each line of each reply, refusal and suggestion, written in
     *        the style (d_desc_converse).
     *
     * @param[in]     _text      the text.
     * @param[in]     _receiver  the receiver.
     * @param[in]     _style     the style.
     * @param[in,out] _put       where each line goes.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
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

    /**
     * @brief run, with a C++ receiver.
     *
     * @param[in]     _text      the text.
     * @param[in,out] _receiver  the receiver.
     * @param[in]     _style     the style.
     * @param[in,out] _put       where each line goes.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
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

    /**
     * @brief run, adding each line to _lines.
     *
     * @param[in]     _text      the text.
     * @param[in]     _receiver  the receiver.
     * @param[in]     _style     the style.
     * @param[in,out] _lines     the lines.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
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

    /**
     * @brief run with a C++ receiver, adding each line to _lines.
     *
     * @param[in]     _text      the text.
     * @param[in,out] _receiver  the receiver.
     * @param[in]     _style     the style.
     * @param[in,out] _lines     the lines.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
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

    /**
     * @brief Reads every sentence of a text, offers each to a group of
     *        receivers, and puts each line of each reply, question, refusal
     *        and suggestion, a term answered for each led by what it is about
     *        (d_desc_converse_group, DS92 A).
     *
     * @param[in]     _text       the text.
     * @param[in]     _receivers  the group, C receivers.
     * @param[in]     _style      the style.
     * @param[in,out] _put        where each line goes.
     * @return how many sentences were not accepted, a question asked not
     *         among them; -1 for a missing argument.
     */
    int
    run(
        const std::string&                            _text,
        const std::vector<const ::dj_desc_receiver*>& _receivers,
        const DStyle&                                 _style,
        DPut&                                         _put
    )
    {
        return ::d_desc_converse_group(m_session,
                                       _text.data(),
                                       _text.size(),
                                       _receivers.empty() ? D_NULLPTR
                                                          : &_receivers[0],
                                       _receivers.size(),
                                       &_style.core(),
                                       &internal::d_internal_desc_cpp_put,
                                       &_put);
    }

    /**
     * @brief run over a group of C receivers, adding each line to _lines.
     *
     * @param[in]     _text       the text.
     * @param[in]     _receivers  the group.
     * @param[in]     _style      the style.
     * @param[in,out] _lines      the lines.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
    int
    run(
        const std::string&                            _text,
        const std::vector<const ::dj_desc_receiver*>& _receivers,
        const DStyle&                                 _style,
        std::vector<std::string>&                     _lines
    )
    {
        DLines lines;
        int    failed = run(_text,
                            _receivers,
                            _style,
                            lines);

        _lines.insert(_lines.end(),
                      lines.lines().begin(),
                      lines.lines().end());

        return failed;
    }

    /**
     * @brief run over a group of C++ receivers.
     *
     * @param[in]     _text       the text.
     * @param[in]     _receivers  the group.
     * @param[in]     _style      the style.
     * @param[in,out] _put        where each line goes.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
    int
    run(
        const std::string&             _text,
        const std::vector<DReceiver*>& _receivers,
        const DStyle&                  _style,
        DPut&                          _put
    )
    {
        return run(_text,
                   internal_group(_receivers),
                   _style,
                   _put);
    }

    /**
     * @brief run over a group of C++ receivers, adding each line to _lines.
     *
     * @param[in]     _text       the text.
     * @param[in]     _receivers  the group.
     * @param[in]     _style      the style.
     * @param[in,out] _lines      the lines.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
    int
    run(
        const std::string&             _text,
        const std::vector<DReceiver*>& _receivers,
        const DStyle&                  _style,
        std::vector<std::string>&      _lines
    )
    {
        return run(_text,
                   internal_group(_receivers),
                   _style,
                   _lines);
    }

    /**
     * @brief A reply's term in words, led by what it is about where it was
     *        answered for each ("Todo: ..."; d_desc_say_led, DS93 A).
     *
     * @param[in] _reply  the reply.
     * @param[in] _index  the term's index in it.
     * @param[in] _style  the style.
     * @return the words; "" for no such term.
     */
    std::string
    say_led(
        const DReply& _reply,
        std::size_t   _index,
        const DStyle& _style
    )
    {
        led_writer say_it = { m_session, &_reply.core(), _index,
                              &_style.core() };

        return internal::whole_text(say_it);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief run, putting each line to a callable taking the line, and
     *        returning false to stop, or nothing (section 4.2).
     *
     * @param[in]     _text      the text.
     * @param[in,out] _receiver  the receiver: a dj_desc_receiver or a
     *                           DReceiver.
     * @param[in]     _style     the style.
     * @param[in,out] _put       the callable.
     * @return how many sentences were not accepted; -1 for a missing argument.
     */
    template<typename Receiver,
             typename Put>
    int run_with(const std::string& _text,
                 Receiver&          _receiver,
                 const DStyle&      _style,
                 Put&&              _put);
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    // 3.1.6
    // Ties
    /**
     * @brief What the session does with readings that mean different things at
     *        the best cost (desc_session.h, 3.7).
     *
     * @return the ties; all zero where there is no session.
     */
    const ::dj_desc_ties&
    ties() const D_NOEXCEPT
    {
        static const ::dj_desc_ties   none = ::dj_desc_ties();
        const ::dj_desc_ties*         held = ::d_desc_ties(m_session);

        return (held != D_NULLPTR) ? *held : none;
    }

    /**
     * @brief Sets what the session does with tied readings, whole, from the
     *        next reading on.
     *
     * @param[in] _ties  the ties.
     * @return 0; DStatus::bad_argument, the session unchanged.
     */
    int
    set_ties(
        const ::dj_desc_ties& _ties
    ) D_NOEXCEPT
    {
        return ::d_desc_set_ties(m_session,
                                 &_ties);
    }

    /**
     * @brief Sets what the session does with tied readings, as desc's djin
     *        holds it, from the next reading on; the machine kept.
     *
     * @param[in] _accept  D_DESC_TIES_REFUSE or D_DESC_TIES_RESOLVE.
     * @param[in] _offer   1 to offer a reading the rules set aside; else 0.
     * @param[in] _rules   the chain of rules, as text.
     * @return 0; DStatus::bad_argument for a chain's text that is not one, the
     *         session unchanged.
     */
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

    /**
     * @brief The reader that read the session's last sentence (desc_session.h,
     *        3.3).
     *
     * @return D_DESC_READER_GLR, step 5's parser; or D_DESC_READER_CHART, the
     *         chart reader it replaced, kept as its oracle.
     */
    unsigned
    reader() const D_NOEXCEPT
    {
        return ::d_desc_reader(m_session);
    }

    /**
     * @brief Sets the reader the session reads with, from the next reading on.
     *
     * @param[in] _reader  the reader, D_DESC_READER_*.
     * @return 0; DStatus::bad_argument, the session unchanged: the chart reader
     *         reads no grammar whose category can begin with itself.
     */
    int
    set_reader(
        unsigned _reader
    ) D_NOEXCEPT
    {
        return ::d_desc_set_reader(m_session,
                                   _reader);
    }

    // 3.1.7
    // Asking which is meant
    /**
     * @brief Whether the session asks which is meant where several receivers
     *        of a group would take a sentence (desc_session.h, 3.8; DS92 A).
     *
     * @return D_DESC_CLARIFY_ASK, or D_DESC_CLARIFY_OFF (it refuses, naming
     *         them); D_DESC_CLARIFY_OFF where there is no session.
     */
    unsigned
    clarify() const D_NOEXCEPT
    {
        return ::d_desc_clarify(m_session);
    }

    /**
     * @brief Sets whether the session asks which is meant; off drops a
     *        question it holds.
     *
     * @param[in] _mode  D_DESC_CLARIFY_OFF or D_DESC_CLARIFY_ASK.
     * @return 0; DStatus::bad_argument, the session unchanged.
     */
    int
    set_clarify(
        unsigned _mode
    ) D_NOEXCEPT
    {
        return ::d_desc_set_clarify(m_session,
                                    _mode);
    }

    /**
     * @brief Below how many receivers a question is answered for each, not
     *        asked about (DS93 A).
     *
     * @return the number; 0, never, where there is no session.
     */
    unsigned
    clarify_list() const D_NOEXCEPT
    {
        return ::d_desc_clarify_list(m_session);
    }

    /**
     * @brief Sets below how many receivers a question is answered for each.
     *
     * @param[in] _below  0 to 255; 0 never.
     * @return 0; DStatus::bad_argument, the session unchanged.
     */
    int
    set_clarify_list(
        unsigned _below
    ) D_NOEXCEPT
    {
        return ::d_desc_set_clarify_list(m_session,
                                         _below);
    }

    // 3.1.8
    // One meaning for each fact
    /**
     * @brief Whether the session's readings fold a variant's meaning into its
     *        fact's (desc_session.h, 3.9; DS137 C).
     *
     * @return true when they do; false when not, or with no session.
     */
    bool
    fold() const D_NOEXCEPT
    {
        return (::d_desc_fold(m_session) != 0u);
    }

    /**
     * @brief Sets whether the session's readings fold; a receiver that needs
     *        the form said sets it off.
     *
     * @param[in] _on  true to fold.
     * @return 0; DStatus::bad_argument with no session.
     */
    int
    set_fold(
        bool _on
    ) D_NOEXCEPT
    {
        return ::d_desc_set_fold(m_session,
                                 _on ? 1u : 0u);
    }

    /**
     * @brief The fact a term says: the term with the grammar's folds applied.
     *
     * @param[in] _term  the term.
     * @return the fact's term, in the session's scratch until its next
     *         reading; the term itself where no fold applies.
     */
    DTerm
    fact(
        const DTerm& _term
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_fact(m_session,
                                   _term.core()));
    }

    /**
     * @brief Adds fold lines a host makes as it reads (d_desc_fold_add;
     *        DS145 C), kept when the grammar is composed again.
     *
     * @param[in]  _lines  the fold lines.
     * @param[out] _why    where given, why a line is refused; "" when none is.
     * @return 0; else the first bad line's number, or -1.
     */
    int
    fold_add(
        const std::string& _lines,
        std::string*       _why = D_NULLPTR
    )
    {
        char      why[512] = { 0 };
        const int line     = ::d_desc_fold_add(m_session,
                                               _lines.data(),
                                               _lines.size(),
                                               why,
                                               sizeof(why));

        // why, where asked
        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return line;
    }

    // 3.1.9
    // Reading and its tables
    /**
     * @brief Whether a word's 's reads as "is" as well as the possessive
     *        (desc_session.h, 3.10; DS149 A).
     *
     * @return true when it does; false when not, or with no session.
     */
    bool
    noun_is() const D_NOEXCEPT
    {
        return (::d_desc_noun_is(m_session) != 0u);
    }

    /**
     * @brief Sets whether a word's 's reads as "is" as well.
     *
     * @param[in] _on  true for both readings; false for the possessive alone.
     * @return 0; DStatus::bad_argument with no session.
     */
    int
    set_noun_is(
        bool _on
    ) D_NOEXCEPT
    {
        return ::d_desc_set_noun_is(m_session,
                                    _on ? 1u : 0u);
    }

    /**
     * @brief Whether a check says each finding that fails (desc_pack.h;
     *        DS154 C).
     *
     * @return true for each; false for the first, or with no session.
     */
    bool
    check_all() const D_NOEXCEPT
    {
        return (::d_desc_check_all(m_session) != 0u);
    }

    /**
     * @brief Sets whether a check says each finding that fails or the first
     *        (desc_pack.h; DS154 C).
     *
     * @param[in] _all  true for each; false for the first.
     * @return 0; DStatus::bad_argument with no session.
     */
    int
    set_check_all(
        bool _all
    ) D_NOEXCEPT
    {
        return ::d_desc_set_check_all(m_session,
                                      _all ? 1u : 0u);
    }

    /**
     * @brief Whether a sentence offered to a receiver of logic forms is said
     *        back as what it was taken to mean (desc_logic.h, 2.5; DS99 A).
     *
     * @return true when it is; false when not, or with no session.
     */
    bool
    meant() const D_NOEXCEPT
    {
        return (::d_desc_meant(m_session) != 0u);
    }

    /**
     * @brief Sets whether a sentence offered to a receiver of logic forms is
     *        said back as what it was taken to mean, before the reply, where it
     *        was said otherwise (desc_logic.h, 2.5; DS99 A).
     *
     * @param[in] _on  true to say it back.
     * @return 0; DStatus::bad_argument with no session.
     */
    int
    set_meant(
        bool _on
    ) D_NOEXCEPT
    {
        return ::d_desc_set_meant(m_session,
                                  _on ? 1u : 0u);
    }

    /**
     * @brief Whether the reader's tables are built with the exact pass
     *        (desc_session.h, 3.11; DS147 A).
     *
     * @return true when they are; false when not, or with no session.
     */
    bool
    lr_exact() const D_NOEXCEPT
    {
        return (::d_desc_lr_exact(m_session) != 0u);
    }

    /**
     * @brief Sets whether the reader's tables are built with the exact pass
     *        (desc_session.h, 3.11; DS147 A): the same tables either way.
     *
     * @param[in] _on  true to build it.
     * @return 0; DStatus::bad_argument with no session.
     */
    int
    set_lr_exact(
        bool _on
    ) D_NOEXCEPT
    {
        return ::d_desc_set_lr_exact(m_session,
                                     _on ? 1u : 0u);
    }

    /**
     * @brief The most LR items the reader's tables may hold (DS142 C).
     *
     * @return the budget, 0 for parsegen's own cap; 0 with no session.
     */
    uint32_t
    lr_budget() const D_NOEXCEPT
    {
        return ::d_desc_lr_budget(m_session);
    }

    /**
     * @brief Sets the most LR items the reader's tables may hold (DS142 C):
     *        past it, the session reads with the chart reader, and a report's
     *        fallback says so.
     *
     * @param[in] _items  the budget; 0 for parsegen's own cap.
     * @return 0; DStatus::bad_argument with no session.
     */
    int
    set_lr_budget(
        uint32_t _items
    ) D_NOEXCEPT
    {
        return ::d_desc_set_lr_budget(m_session,
                                      _items);
    }

    /**
     * @brief Whether grammar() refuses a text whose lines make a conflict no
     *        line declares (DS142 C).
     *
     * @return true when it does; false when not, or with no session.
     */
    bool
    grammar_strict() const D_NOEXCEPT
    {
        return (::d_desc_grammar_strict(m_session) != 0u);
    }

    /**
     * @brief Sets whether grammar() refuses a text whose lines make a conflict
     *        no line declares (DS142 C).
     *
     * @param[in] _strict  true to refuse it; false to take it, and say it.
     * @return 0; DStatus::bad_argument with no session.
     */
    int
    set_grammar_strict(
        bool _strict
    ) D_NOEXCEPT
    {
        return ::d_desc_set_grammar_strict(m_session,
                                           _strict ? 1u : 0u);
    }

    /**
     * @brief The conflicts no line declares in the reader's tables, each said
     *        as a pack's check says it (d_desc_undeclared; DS142 C).
     *
     * @param[out] _why  where given, each said; "" for none.
     * @return how many; -1 for no session, or tables that could not be made.
     */
    int
    undeclared(
        std::string* _why = D_NULLPTR
    )
    {
        std::vector<char> why(16384u,
                              '\0');
        const int         count = ::d_desc_undeclared(m_session,
                                                      &why[0],
                                                      why.size());

        // each, where asked
        if (_why != D_NULLPTR)
        {
            *_why = &why[0];
        }

        return count;
    }

    // 3.1.10
    // Terms
    /**
     * @brief A symbol.
     *
     * @param[in] _name  its name.
     * @return the term, made in the session's scratch, which lasts until the
     *         next reading; empty when the scratch is spent.
     */
    DTerm
    symbol(
        const char* _name
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_symbol(m_session,
                                          _name));
    }

    /**
     * @brief An integer.
     *
     * @param[in] _value  its value.
     * @return the term, made in the session's scratch, which lasts until the
     *         next reading; empty when the scratch is spent.
     */
    DTerm
    integer(
        int64_t _value
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_integer(m_session,
                                           _value));
    }

    /**
     * @brief A number.
     *
     * @param[in] _value  its value.
     * @return the term, made in the session's scratch, which lasts until the
     *         next reading; empty when the scratch is spent.
     */
    DTerm
    number(
        const ::dj_desc_number& _value
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_number(m_session,
                                          &_value));
    }

    /**
     * @brief A text.
     *
     * @param[in] _words  its words.
     * @return the term, made in the session's scratch, which lasts until the
     *         next reading; empty when the scratch is spent.
     */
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

    /**
     * @brief A list of terms.
     *
     * @param[in] _items  the items; may be NULL when _count is 0.
     * @param[in] _count  how many.
     * @return the term, made in the session's scratch, which lasts until the
     *         next reading; empty when the scratch is spent.
     */
    DTerm
    list(
        const DTerm* _items,
        std::size_t  _count
    )
    {
        std::vector<const ::dj_desc_term*>   items(_count);
        std::size_t                          i;

        // each item's core term
        for (i = 0; i < _count; ++i)
        {
            items[i] = _items[i].core();
        }

        return DTerm(m_session,
                     ::d_desc_term_list(m_session,
                                        (_count != 0u) ? &items[0] : D_NULLPTR,
                                        _count));
    }

    /**
     * @brief A list of terms.
     *
     * @param[in] _items  the items.
     * @return the term, made in the session's scratch, which lasts until the
     *         next reading; empty when the scratch is spent.
     */
    DTerm
    list(
        const std::vector<DTerm>& _items
    )
    {
        return list(_items.empty() ? D_NULLPTR : &_items[0],
                    _items.size());
    }

    /**
     * @brief A term read from its s-expression.
     *
     * @param[in] _expression  the s-expression.
     * @return the term, made in the session's scratch, which lasts until the
     *         next reading; empty when it does not read, or the scratch is
     *         spent.
     */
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

    /**
     * @brief A copy of a term that lasts as long as the session.
     *
     * @param[in] _term  the term.
     * @return the copy; empty for an empty term, or when no memory is left.
     */
    DTerm
    keep(
        const DTerm& _term
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_keep(m_session,
                                        _term.core()));
    }

    /**
     * @brief A meaning as a receiver of a domain takes it (L21 A,
     *        d_desc_scope_meaning): each word with senses in other domains in
     *        its domain's.
     *
     * @param[in] _meaning  the meaning.
     * @param[in] _domain   the domain; "" for the core's.
     * @return the scoped meaning; the meaning itself when it holds no senses.
     */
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

    /**
     * @brief A receiver's answer, yes or no, to the question it is being given
     *        (DS218 A, d_desc_answer): yes before a statement that says what
     *        the question asks without its not, no before one that says it is
     *        not so.
     *
     * @param[in] _said   the statement that says how things are.
     * @param[in] _holds  whether what is asked, its not included, is so.
     * @return the statement, for DReply::say; empty for what is no statement.
     */
    DTerm
    answer(
        const DTerm& _said,
        bool         _holds
    ) D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_answer(m_session,
                                     _said.core(),
                                     _holds ? 1 : 0));
    }

    /**
     * @brief A symbol's name.
     *
     * @param[in] _symbol  the symbol.
     * @return the name; "" for none.
     */
    std::string
    symbol_name(
        uint32_t _symbol
    ) const
    {
        return std::string(::d_desc_symbol_text(m_session,
                                                _symbol));
    }

    /**
     * @brief The C session.
     *
     * @return the session; NULL for none.
     */
    ::dj_desc* core() const D_NOEXCEPT
    {
        return m_session;
    }

protected:
    ::dj_desc* m_session;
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
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DSession, DObject)

public:
    /**
     * @brief A session of a C language, with its core lexicon and grammar
     *        loaded; not open when it could not be made.
     *
     * @param[in] _language  the language; it must outlive the session.
     */
    explicit
    DSession(
        const ::dj_desc_language& _language
    ) D_NOEXCEPT
        : DObject(),
          DSessionView(::d_desc_new(&_language))
    {}

    /**
     * @brief A session of a C++ language, whose hooks are its object's; not
     *        open when it could not be made.
     *
     * @param[in] _language  the language; it must outlive the session.
     */
    explicit
    DSession(
        const DLanguage& _language
    ) D_NOEXCEPT
        : DObject(),
          DSessionView(::d_desc_new(&_language.core()))
    {}

    /**
     * @brief The session in words: its class's name and its language's tag.
     *
     * @return "DSession en"; "DSession (not open)" when it is not open.
     */
    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " +
               ( is_open() ? std::string(language()->tag)
                           : std::string("(not open)") );
    }

    /**
     * @brief Frees the session (d_desc_free).
     */
    ~DSession()
    {
        ::d_desc_free(m_session);
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes _other's session; _other is left not open.
     *
     * @param[in,out] _other  the session to take.
     */
    DSession(
        DSession&& _other
    ) D_NOEXCEPT
        : DObject(),
          DSessionView(_other.m_session)
    {
        _other.m_session = D_NULLPTR;
    }

    /**
     * @brief Frees this session and takes _other's; _other is left not open.
     *
     * @param[in,out] _other  the session to take.
     * @return *this.
     */
    DSession&
    operator=(
        DSession&& _other
    ) D_NOEXCEPT
    {
        // not itself: its session freed, the other's taken
        if (this != &_other)
        {
            ::d_desc_free(m_session);
            m_session        = _other.m_session;
            _other.m_session = D_NULLPTR;
        }

        return *this;
    }

    /**
     * @brief Whether the session is open (is_open).
     *
     * @return true when it is open.
     */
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
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DPack, DObject)

public:
    /**
     * @brief Loads a pack into a session (d_desc_pack_load); one the session
     *        would not hold is not loaded, and says why.
     *
     * @param[in,out] _session  the session; it must outlive the pack.
     * @param[in]     _text     the pack's text.
     * @param[in]     _flags    D_DESC_PACK_TRUSTED, or 0 by default.
     * @param[in]     _limits   what the pack may hold; NULL by default, for the
     *                          knobs'.
     */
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
        char why[D_DESC_REPORT_TEXT] = { 0 };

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

    /**
     * @brief Unloads the pack, when it is loaded.
     */
    ~DPack()
    {
        // the pack, unloaded where it was loaded
        if (m_pack != D_NULLPTR)
        {
            (void)::d_desc_pack_unload(m_session,
                                       m_pack);
        }
    }

    /**
     * @brief Whether the session holds the pack.
     *
     * @return true when it does.
     */
    bool is_loaded() const D_NOEXCEPT
    {
        return (m_pack != D_NULLPTR);
    }

    /**
     * @brief What loading came to.
     *
     * @return DStatus::ok; else why it was not loaded.
     */
    DStatus::value status() const D_NOEXCEPT
    {
        return m_status;
    }

    /**
     * @brief Why the pack was not loaded.
     *
     * @return why; "" when it was.
     */
    const std::string& why() const D_NOEXCEPT
    {
        return m_why;
    }

    /**
     * @brief The pack's name, as its header says.
     *
     * @return the name; "" when it is not loaded.
     */
    std::string
    name() const
    {
        return is_loaded() ? std::string(::d_desc_pack_name(m_pack))
                           : std::string();
    }

    /**
     * @brief The pack's version, as its header says.
     *
     * @return the version; 0 when it is not loaded.
     */
    unsigned long
    version() const D_NOEXCEPT
    {
        return ::d_desc_pack_version(m_pack);
    }

    /**
     * @brief The pack's receiver, as its header says.
     *
     * @return the receiver's name; "" for none, or when it is not loaded.
     */
    std::string
    receiver() const
    {
        const char* name = ::d_desc_pack_receiver(m_pack);

        return (name != D_NULLPTR) ? std::string(name) : std::string();
    }

    /**
     * @brief Whether the session trusted the pack's stamp.
     *
     * @return true when it did.
     */
    bool
    trusted() const D_NOEXCEPT
    {
        return (::d_desc_pack_trusted(m_pack) != 0);
    }

    /**
     * @brief One of the pack's messages, by its key.
     *
     * @param[in] _key  the key.
     * @return the message; "" for a key it has not.
     */
    std::string
    say(
        const std::string& _key
    ) const
    {
        const char* message = ::d_desc_pack_say(m_pack,
                                                _key.c_str());

        return (message != D_NULLPTR) ? std::string(message) : std::string();
    }

    /**
     * @brief One of the pack's messages, by its key, in a style's address
     *        (DS140 B): its line for the address where the pack has one, else
     *        its plain line.
     *
     * @param[in] _key    the key.
     * @param[in] _style  the style.
     * @return the message; "" for a key it has not.
     */
    std::string
    say(
        const std::string& _key,
        const DStyle&      _style
    ) const
    {
        const char* message = ::d_desc_pack_say_as(m_pack,
                                                   _key.c_str(),
                                                   &_style.core());

        return (message != D_NULLPTR) ? std::string(message) : std::string();
    }

    /**
     * @brief The C pack.
     *
     * @return the pack; NULL when it is not loaded.
     */
    ::dj_desc_pack* core() const D_NOEXCEPT
    {
        return m_pack;
    }

    /**
     * @brief The pack in words: its class's name and its own.
     *
     * @return "DPack test.sled"; "DPack (not loaded)" when it is not loaded.
     */
    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " +
               ( is_loaded() ? name() : std::string("(not loaded)") );
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes _other's pack; _other is left not loaded.
     *
     * @param[in,out] _other  the pack to take.
     */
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

    /**
     * @brief Unloads this pack and takes _other's; _other is left not loaded.
     *
     * @param[in,out] _other  the pack to take.
     * @return *this.
     */
    DPack&
    operator=(
        DPack&& _other
    ) D_NOEXCEPT
    {
        // not itself: its pack unloaded, the other's taken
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
        /**
         * @brief Calls a put that returns bool.
         *
         * @param[in,out] _put   the put.
         * @param[in]     _line  the line.
         * @return what the put returns: false to stop.
         */
        static bool
        call(
            Put&               _put,
            const std::string& _line
        )
        {
            return static_cast<bool>(_put(_line));
        }
    };

    // call_put<Put, void>
    //   struct: calls a put that returns nothing, which never stops.
    template<typename Put>
    struct call_put<Put, void>
    {
        /**
         * @brief Calls a put that returns nothing.
         *
         * @param[in,out] _put   the put.
         * @param[in]     _line  the line.
         * @return true: go on.
         */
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
        /**
         * @brief A DPut over a callable.
         *
         * @param[in,out] _put  the callable; it must outlive this.
         */
        explicit
        put_fn(
            Put& _put
        )
            : m_put(_put)
        {}

        /**
         * @brief Puts a line to the callable (call_put).
         *
         * @param[in] _line  the line.
         * @return true to go on; false to stop the run.
         */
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
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DReceiverFn, DReceiver)

public:
    /**
     * @brief A receiver whose accept is a callable.
     *
     * @param[in] _name    its name.
     * @param[in] _accept  the callable, taking (DSessionView&, const DTerm&,
     *                     bool dry, DReply&) and returning DStatus::value.
     */
    DReceiverFn(
        const std::string& _name,
        Accept             _accept
    )
        : DReceiver(_name),
          m_accept(std::move(_accept))
    {}

protected:
    /**
     * @brief Calls the callable.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _meaning  the reading's meaning.
     * @param[in]     _dry      true when only asked whether it would accept it;
     *                          false to act on it.
     * @param[in,out] _reply    its reply: the terms to say, or why it refuses.
     * @return what the callable returns.
     */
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

/**
 * @brief A DReceiverFn, its callable's type deduced.
 *
 * @param[in] _name    the receiver's name.
 * @param[in] _accept  the callable.
 * @return the receiver.
 */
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
            int          status   = DStatus::not_mine;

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

// 5.3    d_internal_desc_cpp_called (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    extern "C"
    {
        // d_internal_desc_cpp_called
        //   function: a DReceiver's called() as a C receiver's call; an
        // exception it throws gives no term, so that none reaches desc's C
        // frames, and the session calls it by its kind or its place.
        inline const ::dj_desc_term*
        d_internal_desc_cpp_called(
            void*      _context,
            ::dj_desc* _session
        )
        {
            DReceiver*   receiver = static_cast<DReceiver*>(_context);
            DSessionView session(_session);

#if D_ENV_CPP98_HAS_EXCEPTION
            try
            {
                return receiver->called(session).core();
            }
            catch (...)
            {
                return D_NULLPTR;
            }
#else
            return receiver->called(session).core();
#endif  // D_ENV_CPP98_HAS_EXCEPTION
        }
    }

NS_END  // internal

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_SESSION_HPP
