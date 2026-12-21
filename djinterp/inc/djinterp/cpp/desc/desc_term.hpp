/*******************************************************************************
* djinterp [desc]                                                  desc_term.hpp
*
*   desc's terms in C++: DTerm, a view of a term of the intermediate form.
*
*   A term lives in its session, as the C core keeps it: one read lasts until
* the session's next reading, one made lasts as long as the scratch it was made
* in, and one kept (DSessionView::keep) as long as the session. A DTerm is two
* pointers, the term and its session, and copies freely; it never owns what it
* shows. Every member forwards to desc_term.h.
*
* HOW TO USE
* ----------
*   A receiver is handed its reading as a DTerm and looks into it:
* meaning.is("command"), meaning.item(1).part("obj"), term.integer(value),
* term.name(), and a sum's value, term.value(number). Terms are made by the
* session (DSessionView::symbol, integer, list, term) and written with
* write(), which gives the s-expression.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. C++98 or later.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_term.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TERMS
    -----
    1.  DTermKind
    2.  DTerm
*/

#ifndef DJINTERP_DESC_TERM_HPP
#define DJINTERP_DESC_TERM_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::strlen
#include <string>   // std::string
// djinterp
#include "./desc_common.hpp"  // NS_DESC, whole_text
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // int64_t


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  TERMS
//==============================================================================

// 1.1    DTermKind
//------------------------------------------------------------------------------
// DTermKind
//   struct: what a term is, desc_term.h's D_DESC_TERM_* by name.
struct DTermKind
{
    enum value
    {
        none   = 0,
        symbol = D_DESC_TERM_SYMBOL,
        number = D_DESC_TERM_NUMBER,
        text   = D_DESC_TERM_TEXT,
        list   = D_DESC_TERM_LIST,
        slot   = D_DESC_TERM_SLOT
    };
};

NS_INTERNAL

    // write_term
    //   struct: d_desc_term_write, as whole_text calls a writer.
    struct write_term
    {
        /**
         * @brief Writes the term: d_desc_term_write.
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
            return ::d_desc_term_write(session,
                                       term,
                                       _out,
                                       _capacity);
        }

        const ::dj_desc*        session;
        const ::dj_desc_term*   term;
    };

    // write_source
    //   struct: d_desc_source, as whole_text calls a writer.
    struct write_source
    {
        /**
         * @brief Writes the term's source: d_desc_source.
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
            return ::d_desc_source(session,
                                   term,
                                   _out,
                                   _capacity);
        }

        const ::dj_desc*        session;
        const ::dj_desc_term*   term;
    };

NS_END  // internal

// 1.2    DTerm
//------------------------------------------------------------------------------
// DTerm
//   class: a view of a term in its session. An empty DTerm (no term) is
// valid to ask: it is no kind, holds nothing, and is no list.
class DTerm
{
public:
    /**
     * @brief An empty term.
     */
    DTerm() D_NOEXCEPT
        : m_session(D_NULLPTR),
          m_term(D_NULLPTR)
    {}

    /**
     * @brief A term of a session.
     *
     * @param[in] _session  the session, which holds the symbols' text.
     * @param[in] _term     the term; NULL for an empty one.
     */
    DTerm(
        const ::dj_desc*      _session,
        const ::dj_desc_term* _term
    ) D_NOEXCEPT
        : m_session(_session),
          m_term(_term)
    {}

    /**
     * @brief Whether there is a term to show.
     *
     * @return true when it is not empty.
     */
    bool valid() const D_NOEXCEPT
    {
        return (m_term != D_NULLPTR);
    }

    /**
     * @brief What the term is.
     *
     * @return its kind; DTermKind::none for an empty term.
     */
    DTermKind::value
    kind() const D_NOEXCEPT
    {
        return (m_term != D_NULLPTR)
                   ? static_cast<DTermKind::value>(m_term->kind)
                   : DTermKind::none;
    }

    /**
     * @brief Whether the term is a symbol.
     *
     * @return true when it is.
     */
    bool is_symbol() const D_NOEXCEPT
    {
        return (kind() == DTermKind::symbol);
    }

    /**
     * @brief Whether the term is a number.
     *
     * @return true when it is.
     */
    bool is_number() const D_NOEXCEPT
    {
        return (kind() == DTermKind::number);
    }

    /**
     * @brief Whether the term is a text.
     *
     * @return true when it is.
     */
    bool is_text() const D_NOEXCEPT
    {
        return (kind() == DTermKind::text);
    }

    /**
     * @brief Whether the term is a list.
     *
     * @return true when it is.
     */
    bool is_list() const D_NOEXCEPT
    {
        return (kind() == DTermKind::list);
    }

    /**
     * @brief Whether the term is a word no lexicon had (written with a trailing
     *        *).
     *
     * @return true when it is.
     */
    bool
    is_new() const D_NOEXCEPT
    {
        return ( (m_term != D_NULLPTR) &&
                 ((m_term->flags & D_DESC_TERM_FLAG_NEW) != 0u) );
    }

    /**
     * @brief How many items a list holds.
     *
     * @return the count; 0 for a term not a list.
     */
    std::size_t
    count() const D_NOEXCEPT
    {
        return is_list() ? static_cast<std::size_t>(m_term->count) : 0u;
    }

    /**
     * @brief One of a list's items.
     *
     * @param[in] _index  its index, from 0; a list's head is item 0.
     * @return the item; empty past the end, or for a term not a list.
     */
    DTerm
    item(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_item(m_term,
                                        _index));
    }

    /**
     * @brief Whether the term is a list headed by the symbol named.
     *
     * @param[in] _head  the symbol's name.
     * @return true when it is.
     */
    bool
    is(
        const char* _head
    ) const D_NOEXCEPT
    {
        return (::d_desc_term_is(m_session,
                                 m_term,
                                 _head) != 0);
    }

    /**
     * @brief The name of a list's head.
     *
     * @return the name; "" for none.
     */
    std::string
    head() const
    {
        return std::string(::d_desc_symbol_text(m_session,
                                                ::d_desc_term_head(m_term)));
    }

    /**
     * @brief A clause's part: its first item that is a list headed by the
     *        symbol named, (subj X).
     *
     * @param[in] _head  the symbol's name.
     * @return the part; empty when there is none.
     */
    DTerm
    part(
        const char* _head
    ) const D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_part(m_session,
                                        m_term,
                                        _head));
    }

    /**
     * @brief A symbol's name, or a text's words.
     *
     * @return the name or the words; "" for anything else.
     */
    std::string
    name() const
    {
        // no term, or one that is neither a word nor a text
        if ( (m_term == D_NULLPTR) ||
             ( (m_term->kind != D_DESC_TERM_SYMBOL) &&
               (m_term->kind != D_DESC_TERM_TEXT) ) )
        {
            return std::string();
        }

        return std::string(::d_desc_symbol_text(m_session,
                                                m_term->symbol));
    }

    /**
     * @brief Whether the term is the symbol named.
     *
     * @param[in] _name  the name.
     * @return true when it is.
     */
    bool
    named(
        const char* _name
    ) const
    {
        return ( (is_symbol())         &&
                 (_name != D_NULLPTR)  &&
                 (std::strcmp(::d_desc_symbol_text(m_session,
                                                   m_term->symbol),
                              _name) == 0) );
    }

    /**
     * @brief A number that is an integer (d_desc_term_integer_of).
     *
     * @param[out] _out  the integer.
     * @return true when the term is one; false for any other term, _out
     *         untouched.
     */
    bool
    integer(
        int64_t& _out
    ) const D_NOEXCEPT
    {
        return (::d_desc_term_integer_of(m_term,
                                         &_out) == 0);
    }

    /**
     * @brief A number's exact value.
     *
     * @return the value; zero for a term not a number.
     */
    ::dj_desc_number
    number() const D_NOEXCEPT
    {
        ::dj_desc_number value = ::dj_desc_number();

        // a number: its value
        if (is_number())
        {
            value = m_term->number;
        }

        return value;
    }

    /**
     * @brief Whether the term is a sum, (calc TREE).
     *
     * @return true when it is.
     */
    bool
    is_sum() const D_NOEXCEPT
    {
        return (::d_desc_calc_is(m_session,
                                 m_term) != 0);
    }

    /**
     * @brief A sum's value, or a number's, worked out exactly (desc_calc.h's
     *        d_desc_calc_value).
     *
     * @param[out] _out  the value.
     * @return D_DESC_CALC_EXACT; else why there is none.
     */
    int
    value(
        ::dj_desc_number& _out
    ) const D_NOEXCEPT
    {
        return ::d_desc_calc_value(m_session,
                                   m_term,
                                   &_out);
    }

    /**
     * @brief The term as its s-expression.
     *
     * @return the s-expression; "?" for an empty term.
     */
    std::string
    write() const
    {
        internal::write_term writer = { m_session, m_term };

        return internal::whole_text(writer);
    }

    /**
     * @brief The words the term was read from, as written.
     *
     * @return the words; "" for a term not read.
     */
    std::string
    source() const
    {
        internal::write_source writer = { m_session, m_term };

        return internal::whole_text(writer);
    }

    /**
     * @brief Whether two terms are the same term, as d_desc_term_equal compares
     *        them (not their spans, nor how a number was written).
     *
     * @param[in] _other  the other term.
     * @return true when they are.
     */
    bool
    equal(
        const DTerm& _other
    ) const D_NOEXCEPT
    {
        return (::d_desc_term_equal(m_term,
                                    _other.m_term) != 0);
    }

    /**
     * @brief Whether two terms are the same term (equal).
     *
     * @param[in] _other  the other term.
     * @return true when they are.
     */
    bool operator==(const DTerm& _other) const D_NOEXCEPT
    {
        return equal(_other);
    }

    /**
     * @brief Whether two terms differ (equal).
     *
     * @param[in] _other  the other term.
     * @return true when they do.
     */
    bool operator!=(const DTerm& _other) const D_NOEXCEPT
    {
        return !equal(_other);
    }

    /**
     * @brief The C term.
     *
     * @return the term; NULL for an empty one.
     */
    const ::dj_desc_term* core() const D_NOEXCEPT
    {
        return m_term;
    }

    /**
     * @brief The term's session.
     *
     * @return the session; NULL for an empty term.
     */
    const ::dj_desc* session() const D_NOEXCEPT
    {
        return m_session;
    }

private:
    const ::dj_desc*        m_session;
    const ::dj_desc_term*   m_term;
};

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_TERM_HPP
