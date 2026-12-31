/*******************************************************************************
* re_std [ranges]                                             enumerate_view.hpp
*
* enumerate_view view header:
*   enumerate_view - pairs each element with its zero-based position.
*
*   THE INDEX IS CARRIED, NOT COMPUTED.  It would be tempting to derive the
* position by subtracting iterators, but that only works for random-access
* ranges; enumerate must work over an input range that can be traversed once
* and cannot be subtracted.  So the iterator holds a counter and increments it
* alongside the base iterator, which is why enumerate costs one extra integer
* per iterator and nothing else.
*
*   THE INDEX COMES FIRST in the yielded tuple - `(index, element)` - matching
* std.  It reads backwards to anyone expecting the element to lead, but it is
* what structured bindings make natural: `for (auto [i, x] : enumerate(r))`.
*
*   THE ELEMENT IS A REFERENCE, the index a value.  Writing through the second
* member mutates the underlying range; the index is a snapshot and assigning
* to it does nothing useful.
*
*   STD IS C++23; re_std IS C++11 - a twelve-year back-port.
*
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::enumerate_view, part of re_std's
* <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/enumerate_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_RANGES_ENUMERATE_VIEW_HPP
#define RE_STD_RANGES_ENUMERATE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../utility/declval.hpp"              // declval
#include "./all.hpp"                           // all_dispatch
#include "./range_adaptor_closure.hpp"         // range_adaptor_closure
#include "./common_range.hpp"                  // common_range
#include "./sized_range.hpp"                   // sized_range
#include "../iterator/iterator_traits.hpp"     // iterator_traits
#include "../iterator/size.hpp"                // size
#include "../type_traits/type_traits.hpp"      // remove_reference
#include "../tuple/tuple.hpp"                  // tuple
#include "./view_interface.hpp"                // view_interface
#include "../iterator/input_iterator_tag.hpp"  // input_iterator_tag
#include "./ranges_access.hpp"                 // begin, end
#include "./iterator_t.hpp"                    // iterator_t
#include "./range_reference_t.hpp"             // range_reference_t
#include "./sentinel_t.hpp"                    // sentinel_t


namespace re_std
{
namespace ranges
{

// enumerate_view
//   class: yields (index, element) for each element of the base range.
template<typename View>
class enumerate_view : public view_interface<enumerate_view<View> >
{
private:
    // base_iterator
    //   type: the underlying view's iterator type.
    typedef iterator_t<View> base_iterator;

    // base_sentinel
    //   type: the underlying view's sentinel type.
    typedef sentinel_t<View> base_sentinel;

public:
    // sentinel
    //   class: the enumerate_view's sentinel, which the iterator meets at the
    // end.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        sentinel()
            : m_end()
        {}

        /**
         * @brief Constructs a sentinel at the underlying range's end.
         *
         * @param[in] _e  the underlying view's sentinel.
         */
        explicit
        sentinel(
            const base_sentinel& _e
        )
            : m_end(_e)
        {}

        /**
         * @brief Returns the underlying sentinel.
         *
         * @return a copy of the underlying sentinel.
         */
        const base_sentinel& base() const
        {
            return m_end;
        }

    private:
        base_sentinel m_end;
    };

    // iterator
    //   class: the enumerate_view's iterator.
    class iterator
    {
    public:
        // value_type
        //   type: the type of an element.
        typedef tuple<ptrdiff_t,
                      typename remove_reference<
                          range_reference_t<View> >::type> value_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef tuple<ptrdiff_t, range_reference_t<View> > reference;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              base_iterator
                          >::difference_type     difference_type;

        // pointer
        //   type: void: the iterator has no operator->.
        typedef void pointer;

        // iterator_category
        //   type: the underlying iterator's category tag.
        typedef typename iterator_traits<
                              base_iterator
                          >::iterator_category   iterator_category;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        iterator()
            : m_it(),
              m_index(0)
        {}

        /**
         * @brief Constructs an iterator at _it, counting it as element _index.
         *
         * @param[in] _it  the position in the underlying view.
         * @param[in] _index  the position's index, from 0.
         */
        iterator(
            const base_iterator& _it,
            ptrdiff_t            _index
        )
            : m_it(_it),
              m_index(_index)
        {}

        /**
         * @brief Returns the underlying iterator.
         *
         * @return a copy of the underlying iterator.
         */
        const base_iterator& base() const
        {
            return m_it;
        }

        /**
         * @brief Returns the index of the element the iterator refers to.
         *
         * @return the index, from 0.
         */
        ptrdiff_t index() const
        {
            return m_index;
        }

        /**
         * @brief Returns the index and the element the iterator refers to, the
         *        index first, as in C++23.
         *
         * @return a tuple of the index and a reference to the element.
         */
        reference operator*() const
        {
            return reference(m_index,
                             *m_it);
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator++()
        {
            ++m_it;
            ++m_index;

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator operator++(
            int
        )
        {
            iterator tmp = *this;
            ++m_it;
            ++m_index;

            return tmp;
        }

        /**
         * @brief Moves the iterator back to the previous element. It compiles
         *        only where the underlying iterator can step back.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator--()
        {
            --m_it;
            --m_index;

            return *this;
        }

        /**
         * @brief Moves the iterator back to the previous element.
         *
         * @return the iterator as it was before the decrement.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator operator--(
            int
        )
        {
            iterator tmp = *this;
            --m_it;
            --m_index;

            return tmp;
        }

        /**
         * @brief Advances the iterator by _n elements. Like the other
         *        random-access operations, it compiles only where the
         *        underlying iterator is random-access.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator+=(
            difference_type _n
        )
        {
            m_it    += _n;
            m_index += _n;

            return *this;
        }

        /**
         * @brief Moves the iterator back by _n elements.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator-=(
            difference_type _n
        )
        {
            m_it    -= _n;
            m_index -= _n;

            return *this;
        }

        /**
         * @brief Returns an iterator _n elements past this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator+(
            difference_type _n
        ) const
        {
            return iterator(m_it + _n,
                            m_index + _n);
        }

        /**
         * @brief Returns an iterator _n elements before this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator-(
            difference_type _n
        ) const
        {
            return iterator(m_it - _n,
                            m_index - _n);
        }

        /**
         * @brief Measures the distance between two positions.
         *
         * @param[in] _rhs  the position to measure from.
         * @return the number of elements from _rhs to this.
         */
        RE_STD_CONSTEXPR
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return (m_it - _rhs.m_it);
        }

        /**
         * @brief Applies the view's function to the element _n positions from
         *        the iterator.
         *
         * @param[in] _n  the offset from the current position.
         * @return what the function returns.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type _n
        ) const
        {
            return reference(m_index + _n,
                             m_it[_n]);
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
            return (m_it == _rhs.m_it);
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
            return (m_it != _rhs.m_it);
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is before _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator<(
            iterator const& _rhs
        ) const
        {
            return (m_it < _rhs.m_it);
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is not after _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator<=(
            iterator const& _rhs
        ) const
        {
            return (m_it <= _rhs.m_it);
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is after _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator>(
            iterator const& _rhs
        ) const
        {
            return (m_it > _rhs.m_it);
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is not before _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator>=(
            iterator const& _rhs
        ) const
        {
            return (m_it >= _rhs.m_it);
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _a  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at the end.
         */
        friend
        bool operator==(
            const iterator& _a,
            const sentinel& _s
        )
        {
            return _a.m_it == _s.base();
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _a  the iterator.
         * @return true when the iterator is at the end.
         */
        friend
        bool operator==(
            const sentinel& _s,
            const iterator& _a
        )
        {
            return _a.m_it == _s.base();
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _a  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is short of the end.
         */
        friend
        bool operator!=(
            const iterator& _a,
            const sentinel& _s
        )
        {
            return !(_a.m_it == _s.base());
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _a  the iterator.
         * @return true when the iterator is short of the end.
         */
        friend
        bool operator!=(
            const sentinel& _s,
            const iterator& _a
        )
        {
            return !(_a.m_it == _s.base());
        }

    private:
        base_iterator m_it;
        ptrdiff_t     m_index;
    };

    // is_common
    //   type: true_type where the underlying end is an iterator and the
    // size is known, so that the
    // view can be walked back from its end.
    typedef integral_constant<bool,
                              ( common_range<View>::value &&
                                sized_range<View>::value )> is_common;

    // end_type
    //   type: what end() gives: an iterator where the end can be one, and a
    // sentinel elsewhere.
    typedef typename conditional<is_common::value,
                                 iterator,
                                 sentinel>::type end_type;

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    enumerate_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view that pairs each element of _base with its
     *        index.
     *
     * @param[in] _base  the view to enumerate.
     */
    explicit
    enumerate_view(
        View _base
    )
        : m_base(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first element, at index 0.
     */
    iterator begin() const
    {
        return iterator(ranges::begin(m_range()),
                        0);
    }

    /**
     * @brief Returns the end of the view.
     *
     * @return the position past the last element.
     */
    end_type end() const
    {
        return m_make_end(is_common());
    }

    /**
     * @brief Returns the underlying view's size, where it has one.
     *
     * @return re_std::size of the underlying view.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        return re_std::size(m_range());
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

    /**
     * @brief Returns the end as an iterator.
     *
     * @return an iterator past the last element.
     */
    iterator m_make_end(
        true_type
    ) const
    {
        return iterator(ranges::end(m_range()),
                        static_cast<ptrdiff_t>(re_std::size(m_range())));
    }

    /**
     * @brief Returns the end as a sentinel.
     *
     * @return a sentinel past the last element.
     */
    RE_STD_CONSTEXPR
    sentinel m_make_end(
        false_type
    ) const
    {
        return sentinel(ranges::end(m_range()));
    }

    View m_base;
};

}  // ranges


//==============================================================================
// 2.  VIEWS::ENUMERATE
//==============================================================================

namespace views
{
    // enumerate_fn
    //   class: closure-fn for enumerate.
    struct enumerate_fn : range_adaptor_closure<enumerate_fn>
    {
        /**
         * @brief Pairs each element of _r with its index, as views::enumerate
         *        does.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap.
         * @return the view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        ranges::enumerate_view<
            typename internal::all_dispatch<R>::type> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;

            return ranges::enumerate_view<
            view_type>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r)));
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR enumerate_fn enumerate = enumerate_fn();
#else
    static RE_STD_CONSTEXPR enumerate_fn enumerate = enumerate_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ENUMERATE_VIEW_HPP
