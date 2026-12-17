/*******************************************************************************
* djinterp [paradigm]                                              path_span.hpp
*
* The C++ face of c/text/path_span.h: a generic path read from its rendering.
*   path_span wraps a dj_path_span - it copies no text and allocates nothing
* but what str() and join() return - and walks its labels with a forward
* iterator, so a loop, or from C++11 a range-for, reads a path label by label.
* It is C++98 throughout, as the C layer beneath it is C99.
*
* HOW TO USE
* ----------
*   Include it, make a DPathSpan over the text and a dj_path_grammar (both must
* outlive it), and iterate its labels from begin() to end(); str() and join()
* give the text back.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* path:      /inc/djinterp/cpp/paradigm/path/path_span.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.20
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_PARADIGM_PATH_SPAN_HPP
#define DJINTERP_PARADIGM_PATH_SPAN_HPP 1

// std
#include <cstddef>   // std::size_t, std::ptrdiff_t
#include <iterator>  // std::forward_iterator_tag
#include <string>    // std::string
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../../c/text/path_span.h"  // dj_path_span, dj_path_grammar


NS_DJINTERP

// DPathSpan
//   class: a path read from text it does not own, by a grammar
// (dj_path_grammar) - a file path, an n-ary tree's path or a URL's path
// alike. The text and the grammar must outlive it.
class DPathSpan
{
public:
    // const_iterator
    //   class: steps through a path's labels, of which the anchor is none.
    class const_iterator
    {
    public:
        typedef std::forward_iterator_tag iterator_category;
        typedef dj_path_label              value_type;
        typedef std::ptrdiff_t            difference_type;
        typedef const dj_path_label*       pointer;
        typedef const dj_path_label&       reference;

        // const_iterator (end)
        /**
         * @brief Constructs the end iterator.
         */
        const_iterator()
            : m_span(D_NULLPTR),
              m_cursor(0),
              m_label(m_no_label())
        {}

        // const_iterator (path)
        /**
         * @brief Constructs an iterator at a path's first label; the end
         *        iterator where it has none.
         *
         * @param[in] _span  the path to step through; it must outlive the
         *                   iterator.
         */
        explicit const_iterator(
            const dj_path_span* _span
        )
            : m_span(_span),
              m_cursor(0),
              m_label(m_no_label())
        {
            m_step();
        }

        // operator*
        /**
         * @brief The label the iterator is at.
         *
         * @return a reference to it.
         */
        reference operator*() const
        {
            return m_label;
        }

        // operator->
        /**
         * @brief The label the iterator is at.
         *
         * @return a pointer to it.
         */
        pointer operator->() const
        {
            return &m_label;
        }

        // operator++ (prefix)
        /**
         * @brief Steps to the path's next label, or to the end.
         *
         * @return `*this`.
         */
        const_iterator& operator++()
        {
            m_step();

            return *this;
        }

        // operator++ (postfix)
        /**
         * @brief Steps to the path's next label, or to the end.
         *
         * @return the iterator as it was before the step.
         */
        const_iterator operator++(
            int
        )
        {
            const const_iterator was(*this);

            m_step();

            return was;
        }

        // operator==
        /**
         * @brief Whether two iterators are at the same place of the same path.
         *
         * @param[in] _other  the other iterator.
         * @return `true` if they are; two end iterators are equal.
         */
        bool operator==(
            const const_iterator& _other
        ) const
        {
            return ( (m_span == _other.m_span) &&
                     (m_cursor == _other.m_cursor) );
        }

        // operator!=
        /**
         * @brief Whether two iterators are at different places.
         *
         * @param[in] _other  the other iterator.
         * @return `true` if they are.
         */
        bool operator!=(
            const const_iterator& _other
        ) const
        {
            return !(*this == _other);
        }

    private:
        // no_label
        /**
         * @brief The empty label.
         *
         * @return a label with no text.
         */
        static
        dj_path_label m_no_label()
        {
            const dj_path_label none = { D_NULLPTR, 0 };

            return none;
        }

        // step
        /**
         * @brief Moves to the path's next label; past the last, the iterator
         *        becomes the end iterator.
         */
        void m_step()
        {
            // past the last label, an iterator is end()'s
            if ( (m_span) &&
                 (!d_path_span_next(m_span,
                                    &m_cursor,
                                    &m_label)) )
            {
                m_span   = D_NULLPTR;
                m_cursor = 0;
                m_label  = m_no_label();
            }

            return;
        }

        const dj_path_span* m_span;
        std::size_t        m_cursor;
        dj_path_label       m_label;
    };

    // DPathSpan (empty)
    /**
     * @brief Constructs an empty path.
     */
    DPathSpan()
        : m_span(m_no_span())
    {}

    // DPathSpan (terminated text)
    /**
     * @brief Reads a path from NUL-terminated text by a grammar.
     *
     * @param[in] _text     the rendering; it must outlive the span.
     * @param[in] _grammar  how to read it; it must outlive the span.
     */
    DPathSpan(
        const char*           _text,
        const dj_path_grammar& _grammar
    )
        : m_span(d_path_span_of(_text,
                                D_PATH_SPAN_TERMINATED,
                                &_grammar))
    {}

    // DPathSpan (text + length)
    /**
     * @brief Reads a path from text by a grammar.
     *
     * @param[in] _text     the rendering; it must outlive the span.
     * @param[in] _length   bytes of `_text` to read, or D_PATH_SPAN_TERMINATED.
     * @param[in] _grammar  how to read it; it must outlive the span.
     */
    DPathSpan(
        const char*           _text,
        std::size_t           _length,
        const dj_path_grammar& _grammar
    )
        : m_span(d_path_span_of(_text,
                                _length,
                                &_grammar))
    {}

    // DPathSpan (C span)
    /**
     * @brief Wraps a C path span.
     *
     * @param[in] _span  the span; its text must outlive this.
     */
    explicit DPathSpan(
        const dj_path_span& _span
    )
        : m_span(_span)
    {}

    // begin
    /**
     * @brief An iterator at the path's first label.
     *
     * @return the iterator; the end iterator for a path of no label.
     */
    const_iterator begin() const
    {
        return const_iterator(&m_span);
    }

    // end
    /**
     * @brief The end iterator.
     *
     * @return the end iterator.
     */
    const_iterator end() const
    {
        return const_iterator();
    }

    // the parts and the order, as c/text/path_span.h has them
    // level
    /**
     * @brief The number of labels the path has.
     *
     * @return its level.
     */
    std::size_t level() const
    {
        return d_path_span_level(&m_span);
    }

    // anchored
    /**
     * @brief Whether an anchor begins the path.
     *
     * @return `true` if one does.
     */
    bool anchored() const
    {
        return d_path_span_is_anchored(&m_span);
    }

    // anchor
    /**
     * @brief The path's anchor's text.
     *
     * @return the anchor; empty where there is none.
     */
    dj_path_label anchor() const
    {
        return d_path_span_anchor(&m_span);
    }

    // last
    /**
     * @brief The path's last label.
     *
     * @return the label; empty at level 0.
     */
    dj_path_label last() const
    {
        return d_path_span_last(&m_span);
    }

    // rest
    /**
     * @brief The text after the path proper (a URL's "?q#f").
     *
     * @return that text; empty where there is none.
     */
    dj_path_label rest() const
    {
        return d_path_span_rest(&m_span);
    }

    // parent
    /**
     * @brief The path less its last label, the anchor kept and the rest
     *        dropped.
     *
     * @return the parent; the path itself at level 0.
     */
    DPathSpan parent() const
    {
        return DPathSpan(d_path_span_parent(&m_span));
    }

    // meet
    /**
     * @brief The level of two paths' meet: the labels they share from the
     *        anchor.
     *
     * @param[in] _other  the other path.
     * @return the labels in common, or D_PATH_SPAN_NO_MEET for paths in
     *         different anchors.
     */
    std::size_t meet(
        const DPathSpan& _other
    ) const
    {
        return d_path_span_meet(&m_span,
                                &_other.m_span);
    }

    // starts_with
    /**
     * @brief Whether another path's labels begin this one, under the same
     *        anchor.
     *
     * @param[in] _prefix  the path that may begin this one.
     * @return `true` if they do.
     */
    bool starts_with(
        const DPathSpan& _prefix
    ) const
    {
        return d_path_span_starts_with(&m_span,
                                       &_prefix.m_span);
    }

    // render
    /**
     * @brief Writes the path in its grammar's form, as d_path_span_render does.
     *
     * @param[out] _buf   receives the text and a terminator; may be `D_NULLPTR`
     *                    where `_size` is 0.
     * @param[in]  _size  capacity of `_buf`, in bytes.
     * @return the bytes the whole rendering takes, its terminator aside: more
     *         than `_size - 1` says it was cut short.
     */
    std::size_t render(
        char*       _buf,
        std::size_t _size
    ) const
    {
        return d_path_span_render(&m_span,
                                  _buf,
                                  _size);
    }

    // str
    /**
     * @brief The path rendered in its grammar's form.
     *
     * @return the rendering.
     */
    std::string str() const
    {
        const std::size_t need = d_path_span_render(&m_span,
                                                    D_NULLPTR,
                                                    0);
        std::string       text(need + 1,
                               '\0');

        (void)d_path_span_render(&m_span,
                                 &text[0],
                                 text.size());
        text.resize(need);

        return text;
    }

    // join (d_path_span_render_join)
    /**
     * @brief Another path taken from this one, rendered: the other alone where
     *        it is anchored, and otherwise this one's labels then its own
     *        (d_path_span_render_join).
     *
     * @param[in] _more  the path taken from this one.
     * @return the rendering.
     */
    std::string join(
        const DPathSpan& _more
    ) const
    {
        const std::size_t need = d_path_span_render_join(&m_span,
                                                         &_more.m_span,
                                                         D_NULLPTR,
                                                         0);
        std::string       text(need + 1,
                               '\0');

        (void)d_path_span_render_join(&m_span,
                                      &_more.m_span,
                                      &text[0],
                                      text.size());
        text.resize(need);

        return text;
    }

    // get
    /**
     * @brief The C span this wraps.
     *
     * @return a const reference to it.
     */
    const dj_path_span& get() const
    {
        return m_span;
    }

private:
    // no_span
    /**
     * @brief The empty span.
     *
     * @return a span with every field zero.
     */
    static
    dj_path_span m_no_span()
    {
        const dj_path_span none = { D_NULLPTR, 0, 0, 0, D_NULLPTR };

        return none;
    }

    dj_path_span m_span;
};

// old name, until 0.9.0-rc.1
typedef DPathSpan path_span;

NS_END  // djinterp

#endif  // DJINTERP_PARADIGM_PATH_SPAN_HPP
