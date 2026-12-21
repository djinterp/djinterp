/*******************************************************************************
* djinterp [re_std]                                           join_with_view.hpp
*
* join_with_view header:
*   Provides the C++23 separator-join adaptor. join_with_view<V, S>
* flattens a range-of-ranges V, inserting a separator value S
* between consecutive inner ranges (but not before the first or
* after the last). For V = {{1,2},{3},{4,5}} and S = 0 the result
* is {1, 2, 0, 3, 0, 4, 5}.
*
*   SCOPE LIMITATION RELATIVE TO C++23:
*   The C++23 std::ranges::join_with_view accepts a separator that
* is either a single value OR a range of values. Re_std ships only
* the single-value separator (most common case: comma, space,
* newline, etc.). The range-separator form requires interleaving
* iteration through TWO range types and roughly doubles iterator
* state.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator + sentinel.
*   - Same lvalue-reference inner constraint as join_view (no
*     non-propagating-cache for prvalue inners).
*   - Forward-iterator-strength only.
*   - The separator is stored by value; the iterator alternates
*     between "iterating an inner range" and "yielding the separator"
*     via an internal state flag.
*
*   COLOCATED:
*   re_std::views::join_with(r, sep) — direct form.
*   re_std::views::join_with(sep)    — bound form for pipe syntax.
*
* HOW TO USE
* ----------
*   Include this header for re_std::join_with_view and re_std::views::join_with,
* part of re_std's <ranges>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/ranges/join_with_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  JOIN_WITH_VIEW
    --------------
    1.  Nested iterator
    2.  Nested sentinel
2.  JOIN_WITH_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    ----------------------------------------------
3.  VIEWS::JOIN_WITH
    ----------------
*/

#ifndef RE_STD_RANGES_JOIN_WITH_VIEW_HPP
#define RE_STD_RANGES_JOIN_WITH_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"   // remove_reference,
                                            // is_lvalue_reference,
                                            // is_rvalue_reference, decay,
                                            // conditional, is_base_of
#include "../type_traits/common_type.hpp"   // common_type
#include "../iterator/iterator_traits.hpp"  // iterator_traits,
                                            // bidirectional_iterator_tag
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./range_reference_t.hpp"          // range_reference_t
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  JOIN_WITH_VIEW
//==============================================================================

// join_with_view<View, Sep>
//   class: flattens a range-of-ranges, inserting Sep between each
// pair of consecutive inner ranges.
template<typename View,
         typename Sep>
class join_with_view : public view_interface<join_with_view<View, Sep> >
{
private:
    // inner_range
    //   type: the inner range type, references removed.
    typedef typename remove_reference<
                          range_reference_t<View>
                      >::type inner_range;

    // outer_reference
    //   type: what dereferencing the outer iterator gives: an inner range.
    typedef typename iterator_traits<
                          iterator_t<View>
                      >::reference                         outer_reference;

    static_assert(
        ( (is_lvalue_reference<outer_reference>::value) ||
          (is_rvalue_reference<outer_reference>::value) ),
        "re_std::join_with_view requires the outer range's reference "
        "type to be a reference; prvalue inner ranges need a "
        "non-propagating cache, not yet shipped in re_std."
    );

public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // separator_type
    //   type: the type of the separator.
    typedef Sep separator_type;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: alternates between yielding inner-range elements and
    // yielding the separator. State 'in_sep' toggles. Outer
    // advancement on inner-exhaustion plus the toggle implements
    // the C++23 interleave semantics.
    class iterator
    {
    private:
        // bidi_clamp
        //   struct: the iterator category, clamped: a random-access or stronger
        // one comes out bidirectional.
        template<typename Cat>
        struct bidi_clamp
        {
            // type
            //   type: bidirectional_iterator_tag where Cat derives from it,
            // Cat otherwise.
            typedef typename conditional<
                is_base_of<bidirectional_iterator_tag, Cat>::value,
                bidirectional_iterator_tag,
                Cat
            >::type type;
        };

    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef typename bidi_clamp<
                              typename iterator_traits<
                                            iterator_t<View>
                                        >::iterator_category
                          >::type iterator_category;

        // value_type
        //   type: the type of an element.
        typedef typename common_type<
                              typename iterator_traits<
                                            iterator_t<inner_range>
                                        >::value_type,
                              Sep
                          >::type value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<inner_range>
                          >::difference_type                   difference_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef value_type reference;

        // pointer
        //   type: void: the iterator has no operator->.
        typedef void pointer;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_outer(),
              m_inner(),
              m_in_sep(false),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an iterator at the first element of _parent's first
         *        non-empty inner range.
         *
         * @param[in] _parent  the join_with_view the iterator walks; it must
         *                     outlive the iterator.
         */
        iterator(
            join_with_view const* _parent
        )
            : m_outer(re_std::begin(_parent->m_base)),
              m_inner(),
              m_in_sep(false),
              m_parent(_parent)
        {
            m_satisfy_outer();
        }

        /**
         * @brief Returns the position in the outer range.
         *
         * @return the outer iterator.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> outer_base() const
        {
            return m_outer;
        }

        /**
         * @brief Returns the current element: the separator, copied, between
         *        two inner ranges, or the inner range's element.
         *
         * @return the current element.
         */
        reference operator*() const
        {
            // at the separator, the element is the separator's
            if (m_in_sep)
            {
                return reference(m_parent->m_sep);
            }

            return reference(*m_inner);
        }

        /**
         * @brief Advances to the next element: the separator when an inner
         *        range ends and a non-empty one follows, the next inner element
         *        otherwise.
         *
         * @note At the separator the outer iterator already stands at the next
         *       non-empty inner range, so that walking forward and walking back
         *       reach the same state there, and equal iterators compare equal.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            sentinel_t<View> outer_end = re_std::end(m_parent->m_base);
            // leaving the separator: into the inner range it precedes
            if (m_in_sep)
            {
                m_in_sep = false;
                // state (m_outer / m_inner) already at the next
                // inner's begin — set by the previous ++ pass.
            }
            else
            {
                inner_range& inner = *m_outer;
                ++m_inner;
                // the inner range is spent: move to the next one
                if (m_inner == re_std::end(inner))
                {
                    ++m_outer;
                    // skip empties; positions m_inner if found
                    m_satisfy_outer();
                    // another inner range follows: the separator comes first
                    if (m_outer != outer_end)
                    {
                        m_in_sep = true;
                    }

                    // else: done; m_outer == outer_end.
                }
            }

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        iterator operator++(
            int
        )
        {
            iterator tmp = *this;
            ++(*this);

            return tmp;
        }

        /**
         * @brief Moves back to the previous element.
         *
         * @note From the end, it backs up to the last element of the last
         *       non-empty inner range; from the separator, to the last element
         *       of the inner range before it; from an inner range's first
         *       element, to the separator before it; otherwise one inner
         *       element back.
         *
         * @note It compiles only where the outer and inner iterators can step
         *       back and the outer range is a common_range.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            sentinel_t<View> outer_end = re_std::end(m_parent->m_base);

            // from the end: back to the end of the last non-empty inner range
            if (m_outer == outer_end)
            {
                // (a) past-end
                m_back_up_to_inner_last();
                m_in_sep = false;

                return *this;
            }

            // from the separator: back to the end of the inner range before it
            if (m_in_sep)
            {
                // (b) was at separator
                m_in_sep = false;
                m_back_up_to_inner_last();

                return *this;
            }

            inner_range& inner = *m_outer;
            // at an inner range's start: back onto the separator before it
            if (m_inner == re_std::begin(inner))
            {
                // (c) previous element is separator
                m_in_sep = true;

                return *this;
            }

            // (d) general retreat
            --m_inner;

            return *this;
        }

        /**
         * @brief Moves the iterator back to the previous element.
         *
         * @return the iterator as it was before the decrement.
         */
        iterator operator--(
            int
        )
        {
            iterator tmp = *this;
            --(*this);

            return tmp;
        }

        /**
         * @brief Compares two iterators for equality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when both refer to the same position.
         */
        RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _rhs
        ) const
        {
            return ( (m_outer == _rhs.m_outer) &&
                     ( (m_parent == RE_STD_NULLPTR)                ||
                       (m_outer == re_std::end(m_parent->m_base))  ||
                       ( (m_in_sep == _rhs.m_in_sep) &&
                         (m_inner == _rhs.m_inner) ) ) );
        }

        /**
         * @brief Compares two iterators for inequality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when they refer to different positions.
         */
        RE_STD_CONSTEXPR
        bool operator!=(
            iterator const& _rhs
        ) const
        {
            return !(*this == _rhs);
        }

    private:
        /**
         * @brief Skips the empty inner ranges from the outer position, and sets
         *        the inner iterator to the start of the next non-empty one.
         */
        void m_satisfy_outer()
        {
            sentinel_t<View> outer_end = re_std::end(m_parent->m_base);
            // walk the outer range to the first non-empty inner range
            while (m_outer != outer_end)
            {
                inner_range& inner = *m_outer;
                m_inner = re_std::begin(inner);
                // this inner range has an element: stop here
                if (m_inner != re_std::end(inner))
                {
                    return;
                }

                ++m_outer;
            }

            return;
        }

        /**
         * @brief Steps the outer iterator back past empty inner ranges, and
         *        sets the inner iterator to the last element of the first
         *        non-empty one.
         *
         * @note There must be a non-empty inner range before the outer
         *       position.
         */
        void m_back_up_to_inner_last()
        {
            // step back until a non-empty inner range is found
            while (true)
            {
                --m_outer;
                inner_range& inner = *m_outer;
                iterator_t<inner_range> inner_begin = re_std::begin(inner);
                iterator_t<inner_range> inner_end   = re_std::end(inner);
                // a non-empty inner range: stand at its last element
                if (inner_begin != inner_end)
                {
                    m_inner = inner_end;
                    --m_inner;

                    return;
                }
            }

            return;
        }

        iterator_t<View>        m_outer;
        iterator_t<inner_range> m_inner;
        bool                    m_in_sep;
        join_with_view const*   m_parent;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: the join_with_view's sentinel, which the iterator meets at the
    // end.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        RE_STD_CONSTEXPR
        sentinel()
            : m_outer_end()
        {}

        /**
         * @brief Constructs a sentinel at the underlying range's end.
         *
         * @param[in] _e  the outer range's sentinel.
         */
        RE_STD_CONSTEXPR explicit
        sentinel(
            sentinel_t<View> _e
        )
            : m_outer_end(_e)
        {}

        /**
         * @brief Tests whether the iterator has reached the end of the outer
         *        range.
         *
         * @param[in] _it  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _it,
            sentinel const& _s
        )
        {
            return (_it.outer_base() == _s.m_outer_end);
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _it  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is short of the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            iterator const& _it,
            sentinel const& _s
        )
        {
            return !(_it == _s);
        }

        /**
         * @brief Tests whether the iterator has reached the end of the outer
         *        range.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            sentinel const& _s,
            iterator const& _it
        )
        {
            return (_it == _s);
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the iterator.
         * @return true when the iterator is short of the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            sentinel const& _s,
            iterator const& _it
        )
        {
            return !(_it == _s);
        }

    private:
        sentinel_t<View> m_outer_end;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    join_with_view()
        : m_base(),
          m_sep()
    {}

    /**
     * @brief Constructs the view that joins the inner ranges of _base, with
     *        _sep between each two.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _sep  the separator.
     */
    RE_STD_CONSTEXPR
    join_with_view(
        View _base,
        Sep  _sep
    )
        : m_base(static_cast<View&&>(_base)),
          m_sep(static_cast<Sep&&>(_sep))
    {}

    /**
     * @brief Returns the underlying view.
     *
     * @return a copy of the underlying view.
     */
    RE_STD_CONSTEXPR
    View base() const
    {
        return m_base;
    }

    /**
     * @brief Returns the stored separator.
     *
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    Sep const& sep() const RE_STD_NOEXCEPT
    {
        return m_sep;
    }

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first element.
     */
    iterator begin() const
    {
        return iterator(this);
    }

    /**
     * @brief Returns the end of the view.
     *
     * @return the position past the last element.
     */
    RE_STD_CONSTEXPR
    sentinel end() const
    {
        return sentinel(re_std::end(m_base));
    }

private:
    View m_base;
    Sep  m_sep;
};


//==============================================================================
// 2.  JOIN_WITH_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// join_with_closure
//   struct: the closure views::join_with(_sep) returns, holding the separator
// for a pipe.
template<typename Sep>
struct join_with_closure : range_adaptor_closure<join_with_closure<Sep> >
{
    /**
     * @brief Constructs the closure with a value-initialized separator.
     */
    RE_STD_CONSTEXPR
    join_with_closure()
        : m_sep()
    {}

    /**
     * @brief Constructs the closure holding _s.
     *
     * @param[in] _s  the separator.
     */
    RE_STD_CONSTEXPR explicit
    join_with_closure(
        Sep _s
    )
        : m_sep(static_cast<Sep&&>(_s))
    {}

    /**
     * @brief Joins the inner ranges of _r, with the held separator between each
     *        two.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a join_with_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    join_with_view<typename internal::all_dispatch<R>::type, Sep> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return join_with_view<view_type, Sep>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_sep
        );
    }

    Sep m_sep;
};

}  // internal


//==============================================================================
// 3.  VIEWS::JOIN_WITH
//==============================================================================

namespace views
{
    /**
     * @brief Joins the inner ranges of _r, with _sep between each two, as
     *        views::join_with does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _sep  the separator.
     * @return a join_with_view over _r.
     */
    template<typename R,
             typename Sep>
    RE_STD_CONSTEXPR_INLINE
    join_with_view<typename internal::all_dispatch<R>::type,
                   typename decay<Sep>::type>
    join_with(
        R&&   _r,
        Sep&& _sep
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Sep>::type sep_type;

        return join_with_view<view_type, sep_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Sep&&>(_sep)
        );
    }

    /**
     * @brief Binds _sep for a pipe: r | views::join_with(_sep) joins the inner
     *        ranges of r, with _sep between each two.
     *
     * @param[in] _sep  the separator.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename Sep>
    RE_STD_CONSTEXPR_INLINE
    internal::join_with_closure<typename decay<Sep>::type>
    join_with(
        Sep&& _sep
    )
    {
        return internal::join_with_closure<typename decay<Sep>::type>(
            static_cast<Sep&&>(_sep)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_JOIN_WITH_VIEW_HPP
