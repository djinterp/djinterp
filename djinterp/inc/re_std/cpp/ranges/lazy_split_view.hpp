/*******************************************************************************
* djinterp [re_std]                                          lazy_split_view.hpp
*
* lazy_split_view header:
*   Provides the C++20 lazy_split_view adaptor. lazy_split_view<V, T>
* splits an underlying view V at occurrences of a delimiter value T,
* yielding inner views over the segments between delimiters.
*
*   DESIGN — INPUT-RANGE-FRIENDLY (vs split_view):
*   re_std's split_view is forward-iterator-strength
* only — it pre-scans to locate each chunk's end and yields a
* subrange<iterator_t<V>>. That design requires the underlying
* iterator type to support multi-pass traversal.
*
*   lazy_split_view supports input-only ranges. The inner view yielded
* by *outer is NOT a subrange but a custom inner_view whose iterator
* holds a back-pointer to the outer iterator. Advancing the inner
* iterator advances the SAME underlying iterator that outer tracks.
* This means:
*   - inner_view iteration is fundamentally single-pass.
*   - Saving an inner_view and then ++outer invalidates the saved
*     inner_view (the underlying iterator has moved past the
*     delimiter).
*
*   This is the trade-off the C++20 lazy_split was designed around.
* Use lazy_split_view when you don't need to materialise chunks
* (just pipe each through algorithms in turn); use split_view
* when you do need backed-by-subrange chunks.
*
*   SCOPE — single-element delimiter only (as split_view).
*   The C++23 sub-range-pattern form is deferred.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom outer/inner iterators.
*   - Forward-iterator-strength outer (single delimiter scan per ++).
*     Inner iterator inherits the underlying iterator category up
*     to forward (clamped — input iterators allowed too).
*
*   COLOCATED:
*   re_std::views::lazy_split(r, delim) — direct form.
*   re_std::views::lazy_split(delim)    — bound form for pipe syntax.
*
* HOW TO USE
* ----------
*   Include this header for re_std::lazy_split_view and
* re_std::views::lazy_split, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/lazy_split_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LAZY_SPLIT_VIEW
    ---------------
    1.  outer_iterator
    2.  outer_sentinel
    3.  inner_iterator + inner_sentinel
    4.  inner_view
2.  LAZY_SPLIT_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    -----------------------------------------------
3.  VIEWS::LAZY_SPLIT
    -----------------
*/

#ifndef RE_STD_RANGES_LAZY_SPLIT_VIEW_HPP
#define RE_STD_RANGES_LAZY_SPLIT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"   // decay
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  LAZY_SPLIT_VIEW
//==============================================================================

// lazy_split_view<View, Delim>
//   class: input-range-friendly split. Each outer iteration yields
// an inner_view whose iterators share state with the outer.
template<typename View,
         typename Delim>
class lazy_split_view : public view_interface<lazy_split_view<View, Delim> >
{
public:
    // forward declarations
    class outer_iterator;  // defined in 1.1
    class inner_view;      // defined in 1.4
    class inner_iterator;  // defined in 1.3
    class inner_sentinel;  // defined in 1.3

    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // delimiter_type
    //   type: the type of the delimiter.
    typedef Delim delimiter_type;

    // 1.1  outer_iterator
    //--------------------------------------------------------------------------
    // outer_iterator
    //   class: tracks the "current position" in the underlying view.
    // Iterators returned by *outer share this state through a
    // pointer back to *this outer_iterator.
    class outer_iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef forward_iterator_tag iterator_category;

        // value_type
        //   type: the type of an element.
        typedef inner_view value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type                    difference_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef inner_view reference;

        // pointer
        //   type: void: the iterator has no operator->.
        typedef void pointer;

        friend class inner_iterator;

        friend class inner_sentinel;

        friend class inner_view;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        outer_iterator()
            : m_current(),
              m_base_end(),
              m_trailing(false),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an outer iterator at the chunk that starts at
         *        _begin.
         *
         * @param[in] _parent  the lazy_split_view it walks; it must outlive the
         *                     iterator.
         * @param[in] _begin  the chunk's first position.
         * @param[in] _end  the underlying view's end.
         */
        outer_iterator(
            lazy_split_view const* _parent,
            iterator_t<View>       _begin,
            sentinel_t<View>       _end
        )
            : m_current(_begin),
              m_base_end(_end),
              m_trailing(_begin == _end),
              m_parent(_parent)
        {}

        /**
         * @brief Tests whether a delimiter ended the range, so that one empty
         *        chunk still follows it.
         *
         * @return true when that empty chunk is still to come.
         */
        RE_STD_CONSTEXPR
        bool trailing() const RE_STD_NOEXCEPT
        {
            return m_trailing;
        }

        /**
         * @brief Returns the current chunk, as an inner_view that walks it
         *        through this outer iterator.
         *
         * @return the inner_view.
         */
        inner_view operator*() const
        {
            // cast away the constness of *this since inner_view
            // needs a mutable handle (it advances the underlying
            // iterator). Conceptually the iterator is mutable
            // (input-iteration); the C++20 spec also treats it
            // this way (inner_view sits on a const outer_iterator
            // pointer in some implementations, but the held
            // iterator_t<V> within is mutable).
            return inner_view(const_cast<outer_iterator*>(this));
        }

        /**
         * @brief Moves to the next chunk: past the next delimiter, or to the
         *        underlying end.
         *
         * @note A delimiter at the very end leaves one empty chunk to come.
         *
         * @return *this.
         */
        outer_iterator& operator++()
        {
            if (m_current == m_base_end)
            {
                // we already exhausted the underlying — the just-
                // yielded chunk was the (final, possibly empty)
                // chunk. Mark trailing so we compare equal to the
                // sentinel.
                m_trailing = true;

                return *this;
            }

            // scan forward to the delimiter.
            while ( (m_current != m_base_end) &&
                    (!(*m_current == m_parent->m_delim)) )
            {
                ++m_current;
            }

            // we're now at the delimiter OR at base_end.
            if (m_current == m_base_end)
            {
                // no delimiter encountered for this chunk and the
                // chunk's deref already walked us to the end. The
                // chunk we just yielded was the last one.
                m_trailing = true;
            }
            else
            {
                // at the delimiter; step past it. If we land at
                // base_end, the next yielded chunk is empty (the
                // trailing-empty case).
                ++m_current;
            }

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        outer_iterator operator++(
            int
        )
        {
            outer_iterator tmp = *this;
            ++(*this);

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
            outer_iterator const& _rhs
        ) const
        {
            return ( ( (m_trailing) &&
                       (_rhs.m_trailing) ) ||
                     ( (!m_trailing)       &&
                       (!_rhs.m_trailing)  &&
                       (m_current == _rhs.m_current) ) );
        }

        /**
         * @brief Compares two iterators for inequality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when they refer to different positions.
         */
        RE_STD_CONSTEXPR
        bool operator!=(
            outer_iterator const& _rhs
        ) const
        {
            return !(*this == _rhs);
        }

    private:
        iterator_t<View>       m_current;
        sentinel_t<View>       m_base_end;
        bool                   m_trailing;
        lazy_split_view const* m_parent;
    };

    // 1.2  outer_sentinel
    //--------------------------------------------------------------------------
    // outer_sentinel
    //   class: the end of the walk over the chunks, which the outer iterator
    // meets past the last.
    class outer_sentinel
    {
    public:
        /**
         * @brief Constructs the sentinel, which holds nothing.
         */
        RE_STD_CONSTEXPR
        outer_sentinel()
        {}

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            outer_iterator const& _it,
            outer_sentinel const&
        )
        {
            return _it.trailing();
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
            outer_iterator const& _it,
            outer_sentinel const& _s
        )
        {
            return !(_it == _s);
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            outer_sentinel const& _s,
            outer_iterator const& _it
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
            outer_sentinel const& _s,
            outer_iterator const& _it
        )
        {
            return !(_it == _s);
        }
    };

    // 1.3  inner_iterator + inner_sentinel
    //--------------------------------------------------------------------------
    // inner_iterator
    //   class: shares state with an outer_iterator via pointer-back.
    // operator* dereferences the outer's underlying iterator;
    // operator++ advances that underlying iterator.
    class inner_iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef forward_iterator_tag iterator_category;

        // value_type
        //   type: the type of an element.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::value_type                         value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type                    difference_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::reference                          reference;

        // pointer
        //   type: what operator-> gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::pointer                            pointer;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        inner_iterator()
            : m_outer(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an inner iterator at the start of _outer's current
         *        chunk.
         *
         * @param[in] _outer  the outer iterator whose position it shares.
         */
        RE_STD_CONSTEXPR explicit
        inner_iterator(
            outer_iterator* _outer
        )
            : m_outer(_outer)
        {}

        /**
         * @brief Tests whether the chunk is over: whether the shared position
         *        is at the underlying end or at a delimiter.
         *
         * @return true when it is.
         */
        bool at_end() const
        {
            return ( (m_outer->m_current == m_outer->m_base_end) ||
                     (*(m_outer->m_current) == m_outer->m_parent->m_delim) );
        }

        /**
         * @brief Returns the element at the shared position.
         *
         * @return the current element.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return *(m_outer->m_current);
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        inner_iterator& operator++()
        {
            ++(m_outer->m_current);

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        inner_iterator operator++(
            int
        )
        {
            inner_iterator tmp = *this;
            ++(*this);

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
            inner_iterator const& _rhs
        ) const
        {
            return m_outer == _rhs.m_outer;
        }

        /**
         * @brief Compares two iterators for inequality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when they refer to different positions.
         */
        RE_STD_CONSTEXPR
        bool operator!=(
            inner_iterator const& _rhs
        ) const
        {
            return m_outer != _rhs.m_outer;
        }

    private:
        outer_iterator* m_outer;
    };

    // inner_sentinel
    //   class: the end of one chunk, which the inner iterator meets at a
    // delimiter or the end.
    class inner_sentinel
    {
    public:
        /**
         * @brief Constructs the sentinel, which holds nothing.
         */
        RE_STD_CONSTEXPR
        inner_sentinel()
        {}

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end.
         */
        friend
        bool operator==(
            inner_iterator const& _it,
            inner_sentinel const&
        )
        {
            return _it.at_end();
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _it  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is short of the end.
         */
        friend
        bool operator!=(
            inner_iterator const& _it,
            inner_sentinel const& _s
        )
        {
            return !(_it == _s);
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end.
         */
        friend
        bool operator==(
            inner_sentinel const& _s,
            inner_iterator const& _it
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
        friend
        bool operator!=(
            inner_sentinel const& _s,
            inner_iterator const& _it
        )
        {
            return !(_it == _s);
        }
    };

    // 1.4  inner_view
    //--------------------------------------------------------------------------
    // inner_view
    //   class: a single chunk. Iterators are pointer-coupled to the
    // outer_iterator that produced this inner_view. The inner_view
    // and its iterators MUST NOT outlive the outer_iterator they
    // share state with.
    class inner_view : public view_interface<inner_view>
    {
    public:
        /**
         * @brief Constructs the view over a value-initialized base.
         */
        RE_STD_CONSTEXPR
        inner_view()
            : m_outer(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs the view of _outer's current chunk.
         *
         * @param[in] _outer  the outer iterator whose position it walks.
         */
        RE_STD_CONSTEXPR explicit
        inner_view(
            outer_iterator* _outer
        )
            : m_outer(_outer)
        {}

        /**
         * @brief Returns an inner iterator at the start of the chunk.
         *
         * @return the inner iterator.
         */
        RE_STD_CONSTEXPR
        inner_iterator begin() const
        {
            return inner_iterator(m_outer);
        }

        /**
         * @brief Returns the inner sentinel, which the inner iterator meets at
         *        the chunk's end.
         *
         * @return the inner sentinel.
         */
        RE_STD_CONSTEXPR
        inner_sentinel end() const
        {
            return inner_sentinel();
        }

    private:
        outer_iterator* m_outer;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    lazy_split_view()
        : m_base(),
          m_delim()
    {}

    /**
     * @brief Constructs the view that splits _base, lazily, at each element
     *        equal to _delim.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _delim  the delimiter.
     */
    RE_STD_CONSTEXPR
    lazy_split_view(
        View  _base,
        Delim _delim
    )
        : m_base(static_cast<View&&>(_base)),
          m_delim(static_cast<Delim&&>(_delim))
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
     * @brief Returns the stored delimiter.
     *
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    Delim const& delim() const RE_STD_NOEXCEPT
    {
        return m_delim;
    }

    /**
     * @brief Returns an outer iterator at the first chunk.
     *
     * @note It walks the underlying view through a const_cast: the inner
     *       iterators share the outer one's position, so the view's base must
     *       stay where it is, not be copied for each begin().
     *
     * @return the outer iterator.
     */
    outer_iterator begin() const
    {
        return outer_iterator(
            this,
            re_std::begin(m_range()),
            re_std::end(m_range())
        );
    }

    /**
     * @brief Returns the outer sentinel.
     *
     * @return the outer sentinel.
     */
    RE_STD_CONSTEXPR
    outer_sentinel end() const
    {
        return outer_sentinel();
    }

private:
    /**
     * @brief Returns the base as the range this view's iterators walk, which
     *        begin() needs on a const view as well.
     *
     * @return the base, not const.
     */
    RE_STD_CONSTEXPR
    View& m_range() const
    {
        return const_cast<View&>(m_base);
    }

    View  m_base;
    Delim m_delim;
};


//==============================================================================
// 2.  LAZY_SPLIT_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// lazy_split_closure
//   struct: the closure views::lazy_split(_delim) returns, holding the
// delimiter for a pipe.
template<typename Delim>
struct lazy_split_closure : range_adaptor_closure<lazy_split_closure<Delim> >
{
    /**
     * @brief Constructs the closure with a value-initialized delimiter.
     */
    RE_STD_CONSTEXPR
    lazy_split_closure()
        : m_delim()
    {}

    /**
     * @brief Constructs the closure holding _d.
     *
     * @param[in] _d  the delimiter.
     */
    RE_STD_CONSTEXPR explicit
    lazy_split_closure(
        Delim _d
    )
        : m_delim(static_cast<Delim&&>(_d))
    {}

    /**
     * @brief Splits _r, lazily, at each element equal to the held delimiter.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a lazy_split_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    lazy_split_view<typename internal::all_dispatch<R>::type, Delim> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return lazy_split_view<view_type, Delim>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_delim
        );
    }

    Delim m_delim;
};

}  // internal


//==============================================================================
// 3.  VIEWS::LAZY_SPLIT
//==============================================================================

namespace views
{
    /**
     * @brief Splits _r, lazily, at each element equal to _delim, as
     *        views::lazy_split does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _delim  the delimiter.
     * @return a lazy_split_view over _r.
     */
    template<typename R,
             typename Delim>
    RE_STD_CONSTEXPR_INLINE
    lazy_split_view<typename internal::all_dispatch<R>::type,
                    typename decay<Delim>::type>
    lazy_split(
        R&&     _r,
        Delim&& _delim
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Delim>::type delim_type;

        return lazy_split_view<view_type, delim_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Delim&&>(_delim)
        );
    }

    /**
     * @brief Binds _delim for a pipe: r | views::lazy_split(_delim) splits r,
     *        lazily, at each element equal to _delim.
     *
     * @param[in] _delim  the delimiter.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename Delim>
    RE_STD_CONSTEXPR_INLINE
    internal::lazy_split_closure<typename decay<Delim>::type>
    lazy_split(
        Delim&& _delim
    )
    {
        return internal::lazy_split_closure<typename decay<Delim>::type>(
            static_cast<Delim&&>(_delim)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_LAZY_SPLIT_VIEW_HPP
