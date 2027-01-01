/*******************************************************************************
* djinterp [desc]                                                 desc_logic.hpp
*
*   desc's logic forms in C++ (desc_logic.h; DS99 A): what a pack says its
* sentences mean, by which a receiver is given one form for all the ways there
* are to say a thing.
*
* HOW TO USE
* ----------
*   DLogicView logic(pack) is a pack's; a DReceiver gives it to set_logic and is
* then given logic forms, DTerms, in place of meanings. logic.form(session,
* meaning) reads a meaning into its form and logic.say(session, form) says a
* form as its one sentence, for a program that wants either alone; in accept,
* logic.answer(session, fact, holds) is the reply to a question of whether, for
* reply.say, and logic.stands(session, asked, number) whether a number is what
* an argument asks.
*
* OPTIONS
* -------
*   DSessionView::set_meant (desc_session.hpp): whether a sentence is said back
* as what it was taken to mean.
*
* CONFIGURATION
* -------------
*   cfg_desc_session.h. C++98 or later.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_logic.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DLOGICVIEW
    ----------
    1.  Which it is
    2.  Forms
    3.  A receiver's helpers
    4.  Checking
*/

#ifndef DJINTERP_DESC_LOGIC_HPP
#define DJINTERP_DESC_LOGIC_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../c/desc/desc_logic.h"  // the C core
#include "./desc_common.hpp"          // NS_DESC, DStatus, whole_text
#include "./desc_session.hpp"         // DSessionView, DReply, DPack
#include "./desc_style.hpp"           // DStyle
#include "./desc_term.hpp"            // DTerm


NS_DJINTERP
NS_DESC

NS_INTERNAL

    // DLogicSaying
    //   functor: says a form into a buffer, for whole_text.
    struct DLogicSaying
    {
        /**
         * @brief Says the form (d_desc_logic_say).
         *
         * @param[out] _out       where to write.
         * @param[in]  _capacity  its size in bytes.
         * @return the length the whole has.
         */
        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return ::d_desc_logic_say(session,
                                      logic,
                                      form,
                                      style,
                                      _out,
                                      _capacity);
        }

        ::dj_desc*              session;  // the session
        ::dj_desc_logic*        logic;    // the declarations
        const ::dj_desc_term*   form;     // the form
        const ::dj_desc_style*  style;    // the style, or NULL
    };

NS_END  // internal


//==============================================================================
// 1.  DLOGICVIEW
//==============================================================================

// DLogicView
//   class: what a pack says its sentences mean, without owning it: a value, as
// cheap to copy as a pointer, good while the pack is loaded. An empty one, of a
// pack that says nothing of it, forms and says nothing.
class DLogicView
{
public:
    // 1.1
    // Which it is
    /**
     * @brief A C pack's declarations, or a C receiver's.
     *
     * @param[in] _logic  the declarations; NULL by default, for none.
     */
    explicit
    DLogicView(
        ::dj_desc_logic* _logic = D_NULLPTR
    ) D_NOEXCEPT
        : m_logic(_logic)
    {}

    /**
     * @brief A pack's.
     *
     * @param[in] _pack  the pack.
     */
    explicit
    DLogicView(
        const DPack& _pack
    ) D_NOEXCEPT
        : m_logic(::d_desc_pack_logic(_pack.core()))
    {}

    /**
     * @brief Whether there are declarations.
     *
     * @return true when there are.
     */
    bool
    valid() const D_NOEXCEPT
    {
        return (m_logic != D_NULLPTR);
    }

    /**
     * @brief The C declarations, for DReceiver::set_logic.
     *
     * @return the declarations, or NULL.
     */
    ::dj_desc_logic*
    core() const D_NOEXCEPT
    {
        return m_logic;
    }

    // 1.2
    // Forms
    /**
     * @brief A meaning's logic form (d_desc_logic_form).
     *
     * @param[in,out] _session  the session, whose scratch holds the form until
     *                          its next reading.
     * @param[in]     _meaning  the meaning.
     * @param[out]    _why      where given, why there is none; "" where the
     *                          meaning is not the domain's.
     * @param[out]    _status   where given, what it came to.
     * @return the form; empty for none.
     */
    DTerm
    form(
        DSessionView&   _session,
        const DTerm&    _meaning,
        std::string*    _why    = D_NULLPTR,
        DStatus::value* _status = D_NULLPTR
    ) const
    {
        const ::dj_desc_term* form  = D_NULLPTR;
        ::dj_desc_reply       reply = ::dj_desc_reply();
        const int             came  = ::d_desc_logic_form(_session.core(),
                                                          m_logic,
                                                          _meaning.core(),
                                                          &form,
                                                          &reply);

        // why, where asked
        if (_why != D_NULLPTR)
        {
            *_why = reply.why;
        }

        // what it came to, where asked
        if (_status != D_NULLPTR)
        {
            *_status = static_cast<DStatus::value>(came);
        }

        return DTerm(_session.core(),
                     form);
    }

    /**
     * @brief The meaning a form is said as (d_desc_logic_meaning).
     *
     * @param[in,out] _session  the session.
     * @param[in]     _form     the form.
     * @return the meaning; empty where nothing says it.
     */
    DTerm
    meaning(
        DSessionView& _session,
        const DTerm&  _form
    ) const
    {
        return DTerm(_session.core(),
                     ::d_desc_logic_meaning(_session.core(),
                                            m_logic,
                                            _form.core()));
    }

    /**
     * @brief A form as its one sentence, in the style the session replies in.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _form     the form.
     * @return the sentence; "" where nothing says it.
     */
    std::string
    say(
        DSessionView& _session,
        const DTerm&  _form
    ) const
    {
        const internal::DLogicSaying saying = { _session.core(),
                                                m_logic,
                                                _form.core(),
                                                D_NULLPTR };

        return internal::whole_text(saying);
    }

    /**
     * @brief A form as its one sentence, in a style.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _form     the form.
     * @param[in]     _style    the style.
     * @return the sentence; "" where nothing says it.
     */
    std::string
    say(
        DSessionView& _session,
        const DTerm&  _form,
        const DStyle& _style
    ) const
    {
        const internal::DLogicSaying saying = { _session.core(),
                                                m_logic,
                                                _form.core(),
                                                &_style.core() };

        return internal::whole_text(saying);
    }

    // 1.3
    // A receiver's helpers
    /**
     * @brief The reply to a question of whether a fact is so
     *        (d_desc_logic_answer): yes or no, then the fact as it truly is.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _fact     the fact asked: the question's P.
     * @param[in]     _holds    whether it is so.
     * @return the statement, for DReply::say; empty where nothing says it.
     */
    DTerm
    answer(
        DSessionView& _session,
        const DTerm&  _fact,
        bool          _holds
    ) const
    {
        return DTerm(_session.core(),
                     ::d_desc_logic_answer(_session.core(),
                                           m_logic,
                                           _fact.core(),
                                           _holds ? 1 : 0));
    }

    /**
     * @brief Whether a number is what an argument asks (d_desc_logic_stands):
     *        equal to it, or standing to it as (rel OP X) says.
     *
     * @param[in,out] _session  the session.
     * @param[in]     _asked    the argument.
     * @param[in]     _number   the number.
     * @return true when it is; false when not, and where the argument is no
     *         number or has no exact value.
     */
    static bool
    stands(
        DSessionView&             _session,
        const DTerm&              _asked,
        const ::dj_desc_number&   _number
    ) D_NOEXCEPT
    {
        return (::d_desc_logic_stands(_session.core(),
                                      _asked.core(),
                                      &_number,
                                      D_NULLPTR) == 1);
    }

    // 1.4
    // Checking
    /**
     * @brief Checks the declarations (d_desc_logic_check): each template reads
     *        and means what its line says, and each form's one sentence reads
     *        back to it.
     *
     * @param[in,out] _session  the session.
     * @param[out]    _why      where given, why they are refused; "" for not.
     * @return DStatus::ok, or why not.
     */
    DStatus::value
    check(
        DSessionView& _session,
        std::string*  _why = D_NULLPTR
    ) const
    {
        char      why[D_DESC_REPORT_TEXT] = { 0 };
        const int came = ::d_desc_logic_check(_session.core(),
                                              m_logic,
                                              why,
                                              sizeof(why));

        // why, where asked
        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return static_cast<DStatus::value>(came);
    }

private:
    ::dj_desc_logic* m_logic;  // the declarations, or NULL
};

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_LOGIC_HPP
