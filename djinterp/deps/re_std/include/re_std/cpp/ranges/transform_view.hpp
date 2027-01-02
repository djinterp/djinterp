/*******************************************************************************
* re_std [ranges]                                             transform_view.hpp
*
* transform_view header:
*   Provides the C++20 lazy-projection adaptor. transform_view<V, F>
* presents an underlying view V with each element transformed by a
* function F. The function is applied lazily on dereference; no
* storage is allocated for the transformed elements.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator class.
*   - The function F is stored by value (move-construction
*     required). The C++20 'movable-box' wrapper is omitted; F must
*     be at least movable. Default construction of transform_view
*     requires F to be default-constructible.
*   - The iterator holds a back-pointer to its parent transform_view
*     to access F at dereference time. As a consequence,
*     transform_view::iterator does not satisfy borrowed_range — an
*     iterator that outlives its parent is dangling. (No
*     enable_borrowed_range specialisation is provided.)
*
*   SIMPLIFICATION RELATIVE TO C++20:
*   The C++20 spec sets iterator_category to a strict combination
* of the underlying iterator's category AND whether F returns a
* reference. Re_std retains the underlying iterator_category
* unchanged. For pure functions this is correct; for impure F that
* returns a prvalue, the resulting iterator may report a stronger
* category than it strictly models. Sufficient for SFINAE constraint
* use; not a strict iterator-concept binding.
*
*   COLOCATED:
*   re_std::views::transform(r, f).
*
* HOW TO USE
* ----------
*   Include this header for re_std::transform_view and re_std::views::transform,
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
* path:      /include/re_std/cpp/ranges/transform_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSFORM_VIEW
    --------------
    1.  Nested iterator
    2.  Nested sentinel
2.  TRANSFORM_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    ----------------------------------------------
3.  VIEWS::TRANSFORM
    ----------------
*/

#ifndef RE_STD_RANGES_TRANSFORM_VIEW_HPP
#define RE_STD_RANGES_TRANSFORM_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./common_range.hpp"               // common_range
#include "../type_traits/type_traits.hpp"   // decay
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../utility/declval.hpp"           // declval
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./movable_box.hpp"                // movable_box
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  TRANSFORM_VIEW
//==============================================================================

// transform_view<View, Fn>
//   class: lazy projection of View through Fn. Fn is invoked on
// dereference; no transformed elements are stored.
template<typename View,
         typename Fn>
class transform_view : public view_interface<transform_view<View, Fn> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // function_type
    //   type: the type of the function applied.
    typedef Fn function_type;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: wraps iterator_t<View> + a back-pointer to the
    // parent transform_view. Operator* applies the parent's stored
    // function to the underlying iterator's deref.
    class iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::iterator_category   iterator_category;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type     difference_type;

        // reference
        //   type: what the function returns for an element, by decltype;
        // value_type is it without reference or cv.
        typedef decltype(
                    declval<Fn const&>()(
                        *declval<iterator_t<View>&>()
                    )
                )                                  reference;

        // value_type
        //   type: the type of an element.
        typedef typename decay<reference>::type value_type;

        // pointer
        //   type: void: the function may return a prvalue, so there is no
        // element to point to.
        typedef void pointer;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_it(),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an iterator at _it in _parent's underlying view.
         *
         * @param[in] _parent  the transform_view whose function it applies; it
         *                     must outlive the iterator.
         * @param[in] _it  the position in the underlying range.
         */
        RE_STD_CONSTEXPR
        iterator(
            transform_view const* _parent,
            iterator_t<View>      _it
        )
            : m_it(_it),
              m_parent(_parent)
        {}

        /**
         * @brief Returns the underlying iterator.
         *
         * @return a copy of the underlying iterator.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> base() const
        {
            return m_it;
        }

        /**
         * @brief Applies the view's function to the underlying element.
         *
         * @return what the function returns.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return (*(m_parent->m_fn))(*m_it);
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
            m_it += _n;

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
            m_it -= _n;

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
            return iterator(m_parent,
                            m_it + _n);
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
            return iterator(m_parent,
                            m_it - _n);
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
            return (*(m_parent->m_fn))(m_it[_n]);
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

    private:
        iterator_t<View>      m_it;
        transform_view const* m_parent;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: thin wrapper over sentinel_t<View>. Compares equal
    // to iterator when the underlying iterators compare equal.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        RE_STD_CONSTEXPR
        sentinel()
            : m_end()
        {}

        /**
         * @brief Constructs a sentinel at the underlying range's end.
         *
         * @param[in] _e  the underlying view's sentinel.
         */
        RE_STD_CONSTEXPR explicit
        sentinel(
            sentinel_t<View> _e
        )
            : m_end(_e)
        {}

        /**
         * @brief Returns the underlying sentinel.
         *
         * @return a copy of the underlying sentinel.
         */
        RE_STD_CONSTEXPR
        sentinel_t<View> base() const
        {
            return m_end;
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel.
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
            return (_it.base() == _s.m_end);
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
         * @brief Tests whether the iterator has reached the sentinel.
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
        sentinel_t<View> m_end;
    };

    // is_common
    //   type: true_type where the underlying end is an iterator, so that the
    // view can be walked back from its end.
    typedef integral_constant<bool,
                              common_range<View>::value> is_common;

    // end_type
    //   type: what end() gives: an iterator where the end can be one, and a
    // sentinel elsewhere.
    typedef typename conditional<is_common::value,
                                 iterator,
                                 sentinel>::type end_type;

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    transform_view()
        : m_base(),
          m_fn()
    {}

    /**
     * @brief Constructs the view that applies _fn to each element of _base.
     *
     * @note Both are moved in.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _fn  the function applied to each element.
     */
    RE_STD_CONSTEXPR
    transform_view(
        View _base,
        Fn   _fn
    )
        : m_base(static_cast<View&&>(_base)),
          m_fn(static_cast<Fn&&>(_fn))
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
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first element.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(this,
                        re_std::begin(m_range()));
    }

    /**
     * @brief Returns the end of the view.
     *
     * @return the position past the last element.
     */
    RE_STD_CONSTEXPR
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
    RE_STD_CONSTEXPR
    iterator m_make_end(
        true_type
    ) const
    {
        return iterator(this,
                        re_std::end(m_range()));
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
        return sentinel(re_std::end(m_range()));
    }

    View                      m_base;
    internal::movable_box<Fn> m_fn;
};


//==============================================================================
// 2.  TRANSFORM_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// transform_closure
//   class: the bound form of views::transform. Holds a function
// and, when invoked with a range, constructs the transform_view
// directly.
template<typename Fn>
struct transform_closure : range_adaptor_closure<transform_closure<Fn> >
{
    /**
     * @brief Constructs the closure with a value-initialized function.
     */
    RE_STD_CONSTEXPR
    transform_closure()
        : m_fn()
    {}

    /**
     * @brief Constructs the closure holding _f.
     *
     * @param[in] _f  the function applied to each element.
     */
    RE_STD_CONSTEXPR explicit
    transform_closure(
        Fn _f
    )
        : m_fn(static_cast<Fn&&>(_f))
    {}

    /**
     * @brief Applies the held function to each element of _r.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a transform_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    transform_view<typename internal::all_dispatch<R>::type, Fn> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return transform_view<view_type, Fn>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_fn
        );
    }

    Fn m_fn;
};

}  // internal


//==============================================================================
// 3.  VIEWS::TRANSFORM
//==============================================================================

namespace views
{
    /**
     * @brief Applies _fn to each element of _r, as views::transform does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _fn  the function applied to each element.
     * @return a transform_view over _r.
     */
    template<typename R,
             typename Fn>
    RE_STD_CONSTEXPR_INLINE
    transform_view<typename internal::all_dispatch<R>::type,
                   typename decay<Fn>::type>
    transform(
        R&&  _r,
        Fn&& _fn
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Fn>::type fn_type;

        return transform_view<view_type, fn_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Fn&&>(_fn)
        );
    }

    /**
     * @brief Binds _fn for a pipe: r | views::transform(_fn) applies _fn to
     *        each element of r.
     *
     * @param[in] _fn  the function applied to each element.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename Fn>
    RE_STD_CONSTEXPR_INLINE
    internal::transform_closure<typename decay<Fn>::type>
    transform(
        Fn&& _fn
    )
    {
        return internal::transform_closure<typename decay<Fn>::type>(
            static_cast<Fn&&>(_fn)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_TRANSFORM_VIEW_HPP
