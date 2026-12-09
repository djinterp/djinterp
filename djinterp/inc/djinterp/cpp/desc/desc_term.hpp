/*******************************************************************************
* djinterp [cpp][desc]                                             desc_term.hpp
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
*   None.
*
* CONFIGURATION
* -------------
*   None of its own. C++98 or later.
*
*
* path:      /inc/djinterp/cpp/desc/desc_term.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.08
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
#include <cstring>  // std::strlen
#include <string>   // std::string
// djinterp
#include "./desc_common.hpp"  // NS_DESC, whole_text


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
        const ::dj_desc*        session;
        const ::dj_desc_term*   term;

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
    };

    // write_source
    //   struct: d_desc_source, as whole_text calls a writer.
    struct write_source
    {
        const ::dj_desc*        session;
        const ::dj_desc_term*   term;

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
    // an empty term
    DTerm() D_NOEXCEPT
        : m_session(D_NULLPTR),
          m_term(D_NULLPTR)
    {}

    // a term of a session
    DTerm(
        const ::dj_desc*      _session,
        const ::dj_desc_term* _term
    ) D_NOEXCEPT
        : m_session(_session),
          m_term(_term)
    {}

    // valid
    //   function: whether there is a term to show.
    bool valid() const D_NOEXCEPT
    {
        return (m_term != D_NULLPTR);
    }

    // kind
    //   function: what the term is; DTermKind::none for an empty term.
    DTermKind::value
    kind() const D_NOEXCEPT
    {
        return (m_term != D_NULLPTR)
                   ? static_cast<DTermKind::value>(m_term->kind)
                   : DTermKind::none;
    }

    bool is_symbol() const D_NOEXCEPT
    {
        return (kind() == DTermKind::symbol);
    }

    bool is_number() const D_NOEXCEPT
    {
        return (kind() == DTermKind::number);
    }

    bool is_text() const D_NOEXCEPT
    {
        return (kind() == DTermKind::text);
    }

    bool is_list() const D_NOEXCEPT
    {
        return (kind() == DTermKind::list);
    }

    // is_new
    //   function: whether the term is a word no lexicon had (written with a
    // trailing *).
    bool
    is_new() const D_NOEXCEPT
    {
        return (m_term != D_NULLPTR) &&
               ((m_term->flags & D_DESC_TERM_FLAG_NEW) != 0u);
    }

    // count, item
    //   functions: a list's items, and one of them (empty past the end or
    // for a term not a list).
    std::size_t
    count() const D_NOEXCEPT
    {
        return is_list() ? static_cast<std::size_t>(m_term->count) : 0u;
    }

    DTerm
    item(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_desc_term_item(m_term,
                                        _index));
    }

    // is, head, part
    //   functions: whether the term is a list headed by the symbol named;
    // its head's name ("" for none); and its first item that is a list
    // headed by the symbol named - a clause's (subj X) - or empty.
    bool
    is(
        const char* _head
    ) const D_NOEXCEPT
    {
        return (::d_desc_term_is(m_session,
                                 m_term,
                                 _head) != 0);
    }

    std::string
    head() const
    {
        return std::string(::d_desc_symbol_text(m_session,
                                                ::d_desc_term_head(m_term)));
    }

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

    // name
    //   function: a symbol's name, or a text's words; "" for anything else.
    std::string
    name() const
    {
        if ( (m_term == D_NULLPTR) ||
             ( (m_term->kind != D_DESC_TERM_SYMBOL) &&
               (m_term->kind != D_DESC_TERM_TEXT) ) )
        {
            return std::string();
        }

        return std::string(::d_desc_symbol_text(m_session,
                                                m_term->symbol));
    }

    // named
    //   function: whether the term is the symbol named.
    bool
    named(
        const char* _name
    ) const
    {
        return is_symbol() &&
               (_name != D_NULLPTR) &&
               (std::strcmp(::d_desc_symbol_text(m_session,
                                                 m_term->symbol),
                            _name) == 0);
    }

    // integer, number
    //   functions: a number that is an integer, into _out (false for any
    // other term); and a number's exact value (zero for a term not one).
    bool
    integer(
        int64_t& _out
    ) const D_NOEXCEPT
    {
        return (::d_desc_term_integer_of(m_term,
                                         &_out) == 0);
    }

    ::dj_desc_number
    number() const D_NOEXCEPT
    {
        ::dj_desc_number value = ::dj_desc_number();

        if (is_number())
        {
            value = m_term->number;
        }

        return value;
    }

    // is_sum, value
    //   functions: whether the term is a sum, (calc TREE); and a sum's
    // value, or a number's, worked out exactly into _out (desc_calc.h's
    // d_desc_calc_value): D_DESC_CALC_EXACT, or why there is none.
    bool
    is_sum() const D_NOEXCEPT
    {
        return (::d_desc_calc_is(m_session,
                                 m_term) != 0);
    }

    int
    value(
        ::dj_desc_number& _out
    ) const D_NOEXCEPT
    {
        return ::d_desc_calc_value(m_session,
                                   m_term,
                                   &_out);
    }

    // write, source
    //   functions: the term as its s-expression; and the words it was read
    // from, as written ("" for a term not read).
    std::string
    write() const
    {
        internal::write_term writer = { m_session, m_term };

        return internal::whole_text(writer);
    }

    std::string
    source() const
    {
        internal::write_source writer = { m_session, m_term };

        return internal::whole_text(writer);
    }

    // equal
    //   function: whether two terms are the same term, as
    // d_desc_term_equal compares them (not their spans, nor how a number
    // was written).
    bool
    equal(
        const DTerm& _other
    ) const D_NOEXCEPT
    {
        return (::d_desc_term_equal(m_term,
                                    _other.m_term) != 0);
    }

    bool operator==(const DTerm& _other) const D_NOEXCEPT
    {
        return equal(_other);
    }

    bool operator!=(const DTerm& _other) const D_NOEXCEPT
    {
        return !equal(_other);
    }

    // core, session
    //   functions: the C term and its session.
    const ::dj_desc_term* core() const D_NOEXCEPT
    {
        return m_term;
    }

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
