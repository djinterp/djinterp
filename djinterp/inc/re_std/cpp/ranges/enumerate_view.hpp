/*******************************************************************************
* djinterp [re_std]                                           enumerate_view.hpp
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
* path:      /inc/re_std/cpp/ranges/enumerate_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_RANGES_ENUMERATE_VIEW_HPP
#define RE_STD_RANGES_ENUMERATE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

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
        typedef ptrdiff_t difference_type;

        // pointer
        //   type: void: the iterator has no operator->.
        typedef void pointer;

        // iterator_category
        //   type: the iterator's category tag.
        typedef input_iterator_tag iterator_category;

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
        iterator operator++(
            int
        )
        {
            iterator t = *this;
            ++(*this);

            return t;
        }

        /**
         * @brief Compares two iterators for equality.
         *
         * @param[in] _a  the iterator on the left.
         * @param[in] _b  the iterator on the right.
         * @return true when both refer to the same position.
         */
        friend
        bool operator==(
            const iterator& _a,
            const iterator& _b
        )
        {
            return _a.m_it == _b.m_it;
        }

        /**
         * @brief Compares two iterators for inequality.
         *
         * @param[in] _a  the iterator on the left.
         * @param[in] _b  the iterator on the right.
         * @return true when they refer to different positions.
         */
        friend
        bool operator!=(
            const iterator& _a,
            const iterator& _b
        )
        {
            return !(_a.m_it == _b.m_it);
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
    iterator begin()
    {
        return iterator(ranges::begin(m_base),
                        0);
    }

    /**
     * @brief Returns a sentinel at the underlying view's end.
     *
     * @return the underlying end, wrapped.
     */
    sentinel end()
    {
        return sentinel(ranges::end(m_base));
    }

private:
    View m_base;
};

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ENUMERATE_VIEW_HPP
