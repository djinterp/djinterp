/*******************************************************************************
* re_std [ranges]                                              elements_view.hpp
*
* elements_view view header:
*   elements_view<V, N> - projects each tuple-like element onto its N'th
* member.  keys_view and values_view are the N=0 and N=1 spellings.
*
*   WHY IT IS NOT JUST transform_view WITH A LAMBDA.
*   `r | transform([](auto& p){ return get<0>(p); })` returns by VALUE, which
* copies every key and makes the result read-only.  elements_view yields a
* REFERENCE into the underlying element, so `for (auto& k : keys(m)) k = ...`
* modifies the map's elements in place and no copy is made.  Preserving the
* reference is the entire reason this adaptor exists as its own type rather
* than as a convenience alias over transform.
*
*   THE REFERENCE TYPE IS COMPUTED, NOT ASSUMED.  It is whatever
* `get<N>(*base_iterator)` yields - which for a pair<const K, V>& is
* `const K&` for N=0 and `V&` for N=1, asymmetrically.  Hard-coding either
* would break the other, so the iterator derives it with decltype rather than
* naming a type.
*
*   STD IS C++20 (keys/values C++20, elements C++20); re_std IS C++11.
*
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::elements_view,
* re_std::ranges::keys_view_of and re_std::ranges::values_view_of, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/elements_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_RANGES_ELEMENTS_VIEW_HPP
#define RE_STD_RANGES_ELEMENTS_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../iterator/size.hpp"                // size
#include "../utility/declval.hpp"              // declval
#include "./all.hpp"                           // all_dispatch
#include "./range_adaptor_closure.hpp"         // range_adaptor_closure
#include "./common_range.hpp"                  // common_range
#include "../iterator/iterator_traits.hpp"     // iterator_traits
#include "../type_traits/type_traits.hpp"      // remove_cv, remove_reference
#include "../tuple/tuple.hpp"                  // tuple
#include "../tuple/tuple_get.hpp"              // get
#include "../utility/utility.hpp"              // operator
#include "./view_interface.hpp"                // view_interface
#include "../iterator/input_iterator_tag.hpp"  // input_iterator_tag
#include "./ranges_access.hpp"                 // begin, end
#include "./iterator_t.hpp"                    // iterator_t
#include "./sentinel_t.hpp"                    // sentinel_t


namespace re_std
{

namespace ranges
{

namespace internal
{

    // the name, for a get that only the argument's namespace has; a call that
    // spells its template argument out needs one to be in sight
    using re_std::get;

    /**
     * @brief Returns an element of a tuple or a pair, re_std's or std's: a
     *        map's elements are std::pair.
     *
     * @param[in] _t  the tuple or pair.
     * @return what get<Index> gives.
     */
    template<size_t Index,
             typename Tuple>
    RE_STD_CONSTEXPR
    auto adl_get(
        Tuple&& _t
    ) -> decltype(get<Index>(static_cast<Tuple&&>(_t)))
    {
        return get<Index>(static_cast<Tuple&&>(_t));
    }

}  // internal

// elements_view
//   class: projects each element onto its N'th tuple member.
template<typename View,
         size_t Index>
class elements_view : public view_interface<elements_view<View, Index> >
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
    //   class: the elements_view's sentinel, which the iterator meets at the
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
    //   class: the elements_view's iterator.
    class iterator
    {
    public:
        // reference
        //   type: re_std::get<Index> of the underlying reference, worked out,
        // not named: of a pair<const K, V>&, the first member is const K& and
        // the second V&.
        typedef decltype(internal::adl_get<Index>(
            *declval<base_iterator&>())) reference;

        // value_type
        //   type: the type of an element.
        typedef typename remove_cv<
            typename remove_reference<reference>::type>::type value_type;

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
            : m_it()
        {}

        /**
         * @brief Constructs an iterator at _it in the underlying view.
         *
         * @param[in] _it  the position in the underlying view.
         */
        explicit
        iterator(
            const base_iterator& _it
        )
            : m_it(_it)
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
         * @brief Returns the Index-th member of the tuple-like element the
         *        iterator refers to.
         *
         * @return re_std::get<Index> of the current element.
         */
        reference operator*() const
        {
            return internal::adl_get<Index>(*m_it);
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
            return iterator(m_it + _n);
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
            return iterator(m_it - _n);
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
            return internal::adl_get<Index>(m_it[_n]);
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
    elements_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view of the Index-th members of _base's tuple-like
     *        elements.
     *
     * @param[in] _base  the view of tuple-like elements.
     */
    explicit
    elements_view(
        View _base
    )
        : m_base(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first element's member.
     */
    iterator begin() const
    {
        return iterator(ranges::begin(m_range()));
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
        return iterator(ranges::end(m_range()));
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

// keys_view_of
//   struct: the elements_view of the first members: what views::keys gives.
// Like values_view_of, a spelling of elements_view, not a type of its own.
template<typename View>
struct keys_view_of
{
    // type
    //   type: elements_view<View, 0>, the view of the first members.
    typedef elements_view<View, 0> type;
};

// values_view_of
//   struct: the elements_view of the second members: what views::values gives.
template<typename View>
struct values_view_of
{
    // type
    //   type: elements_view<View, 1>, the view of the second members.
    typedef elements_view<View, 1> type;
};

// keys_view
//   type: the view of each element's first member, a map's keys.
template<typename View>
using keys_view = elements_view<View, 0>;

// values_view
//   type: the view of each element's second member, a map's values.
template<typename View>
using values_view = elements_view<View, 1>;

}  // ranges


//==============================================================================
// 2.  VIEWS::ELEMENTS, KEYS, VALUES
//==============================================================================

namespace views
{
    // elements_fn
    //   class: closure-fn for elements: the member at Index of each element.
    template<size_t Index>
    struct elements_fn : range_adaptor_closure<elements_fn<Index>>
    {
        /**
         * @brief Projects each element of _r onto its member at Index, as
         *        views::elements does.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap.
         * @return the view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        ranges::elements_view<
            typename internal::all_dispatch<R>::type,
            Index> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;

            return ranges::elements_view<
            view_type,
            Index>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r)));
        }
    };

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
    // elements<Index>
    //   variable: the adaptor for the members at Index.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    template<size_t Index>
    inline RE_STD_CONSTEXPR elements_fn<Index> elements = elements_fn<Index>();
#else
    template<size_t Index>
    RE_STD_CONSTEXPR elements_fn<Index> elements = elements_fn<Index>();
#endif
#endif  // variable templates

    // keys
    //   variable: the adaptor for the first members, a map's keys.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR elements_fn<0> keys = elements_fn<0>();
#else
    static RE_STD_CONSTEXPR elements_fn<0> keys = elements_fn<0>();
#endif

    // values
    //   variable: the adaptor for the second members, a map's values.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR elements_fn<1> values = elements_fn<1>();
#else
    static RE_STD_CONSTEXPR elements_fn<1> values = elements_fn<1>();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ELEMENTS_VIEW_HPP
