/*******************************************************************************
* re_std [ranges]                                              adjacent_view.hpp
*
* adjacent_view view header:
*   adjacent_view<V, N> - every window of N consecutive elements of ONE range.
* adjacent_transform_view applies a callable to each window.
*
*   IT IS NOT zip OF A RANGE WITH ITSELF, and the difference is what makes it
* a separate type.  zip holds N iterators into N ranges, advanced in lockstep
* from a common start.  adjacent holds N iterators into ONE range, STAGGERED -
* the k'th starts k positions in - and advanced together.  The shapes look
* alike and the end conditions do not.
*
*   A RANGE SHORTER THAN N YIELDS NOTHING AT ALL.  Constructing begin() has to
* walk the last iterator N-1 positions forward, and if it hits the end on the
* way the view is empty.  That is checked during construction rather than
* inferred later, because for an input range there is no way to ask "how many
* are left" without consuming them.  A naive implementation that only compared
* the FIRST iterator against the end would happily yield a window running past
* the end of the range - undefined behaviour, not a wrong count.
*
*   THE END CONDITION IS ON THE LAST ITERATOR, not the first, for the same
* reason: the window is exhausted when its trailing edge reaches the end.
*
*   STD IS C++23; re_std IS C++11.
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::adjacent_view and
* re_std::ranges::adjacent_transform_view, part of re_std's <ranges>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/ranges/adjacent_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_RANGES_ADJACENT_VIEW_HPP
#define RE_STD_RANGES_ADJACENT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./all.hpp"                             // all_dispatch
#include "./range_adaptor_closure.hpp"           // range_adaptor_closure
#include "../type_traits/type_traits.hpp"        // remove_cv, remove_reference
#include "../utility/utility.hpp"                // index_sequence, operator
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../tuple/tuple.hpp"                    // tuple
#include "../tuple/tuple_get.hpp"                // get
#include "../functional/invoke.hpp"              // invoke
#include "./view_interface.hpp"                  // view_interface
#include "../iterator/input_iterator_tag.hpp"    // input_iterator_tag
#include "./ranges_access.hpp"                   // begin, end
#include "./iterator_t.hpp"                      // iterator_t
#include "./range_reference_t.hpp"               // range_reference_t
#include "./sentinel_t.hpp"                      // sentinel_t


namespace re_std
{
namespace ranges
{

namespace internal
{

    // repeat_tuple
    //   trait: tuple<Type, Type, ...> with Count members.  Needed because
    // adjacent's window is N copies of ONE reference type, which no pack
    // expansion over the view list can produce.
    template<typename Type,
             size_t Count,
             typename... Acc>
    struct repeat_tuple
        : repeat_tuple<Type, Count - 1, Type, Acc...>
    {};

    // repeat_tuple<Type, 0, Acc...>
    //   struct: the recursion's end: a tuple of the Count copies of Type
    // gathered in Acc.
    template<typename Type,
             typename... Acc>
    struct repeat_tuple<Type, 0, Acc...>
    {
        // type
        //   type: tuple<Acc...>, the Count copies of Type.
        typedef tuple<Acc...> type;
    };

    // adjacent_result
    //   trait: the type of f applied to Count copies of Ref.  Needed
    // because the window is N repeats of ONE type, and there is no pack to
    // expand - the same reason repeat_tuple exists, but yielding a call
    // result rather than a tuple.
    template<typename Func,
             typename Ref,
             size_t Count,
             typename... Acc>
    struct adjacent_result
        : adjacent_result<Func, Ref, Count - 1, Ref, Acc...>
    {};

    // adjacent_result<Func, Ref, 0, Acc...>
    //   struct: the recursion's end: the type of Func called with the Count
    // references gathered in Acc.
    template<typename Func,
             typename Ref,
             typename... Acc>
    struct adjacent_result<Func, Ref, 0, Acc...>
    {
        // type
        //   type: what Func returns for the Count arguments of type Ref.
        typedef decltype(re_std::invoke(declval<const Func&>(),
                                        declval<Acc>()...)) type;
    };

}  // internal

// adjacent_view
//   class: sliding windows of N consecutive elements.
template<typename View,
         size_t Count>
class adjacent_view : public view_interface<adjacent_view<View, Count> >
{
private:
    // base_iterator
    //   type: the underlying view's iterator type.
    typedef iterator_t<View> base_iterator;

    // base_sentinel
    //   type: the underlying view's sentinel type.
    typedef sentinel_t<View> base_sentinel;

public:
    // window_type
    //   type: a tuple of Count references to the view's elements: one window.
    typedef typename internal::repeat_tuple<
        range_reference_t<View>, Count>::type window_type;

    // sentinel
    //   class: the adjacent_view's sentinel, which the iterator meets at the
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
    //   class: the adjacent_view's iterator.
    class iterator
    {
    public:
        // reference
        //   type: what dereferencing an iterator gives.
        typedef window_type reference;

        // value_type
        //   type: the type of an element.
        typedef window_type value_type;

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
            : m_valid(false)
        {}

        /**
         * @brief Constructs an iterator at the window that starts at _first,
         *        stepping its Count positions out one after another.
         *
         * @note If the range ends before the window fills, the iterator is
         *       marked invalid and compares equal to the sentinel at once.
         *
         * @param[in] _first  the window's first position.
         * @param[in] _last  the underlying view's end.
         */
        iterator(
            base_iterator        _first,
            const base_sentinel& _last
        )
            : m_valid(true)
        {
            //   fill the window one position at a time, checking BEFORE each
            // store. If the range runs out first the window can never be
            // formed and the iterator is born equal to the sentinel.
            base_iterator it = _first;
            // fill the window one position at a time
            for (size_t i = 0; i < Count; ++i)
            {
                // the range ran out before the window filled
                if (it == _last)
                {
                    m_valid = false;

                    break;
                }

                m_its[i] = it;
                ++it;
            }
        }

        /**
         * @brief Tests whether the window filled.
         *
         * @return false when the range was too short for one window.
         */
        bool valid() const
        {
            return m_valid;
        }

        /**
         * @brief Returns the window's last position, which decides when the
         *        walk is over.
         *
         * @return a const reference to the last underlying iterator.
         */
        const base_iterator& last_iter() const
        {
            return m_its[Count - 1];
        }

        /**
         * @brief Returns the window: the Count adjacent elements at the
         *        iterator.
         *
         * @return a tuple of a reference to each.
         */
        reference operator*() const
        {
            return m_deref(make_index_sequence<Count>());
        }

        /**
         * @brief Moves the window on by one element.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            // move every position of the window on by one
            for (size_t i = 0; i < Count; ++i)
            {
                ++m_its[i];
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
            return _a.m_its[0] == _b.m_its[0];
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
            return !(_a.m_its[0] == _b.m_its[0]);
        }

        /**
         * @brief Tests whether the window has reached the end: whether it never
         *        filled, or its last position is at the end.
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
            return ( (!_a.m_valid) ||
                     (_a.m_its[Count - 1] == _s.base()) );
        }

        /**
         * @brief Tests whether the window has reached the end: whether it never
         *        filled, or its last position is at the end.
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
            return ( (!_a.m_valid) ||
                     (_a.m_its[Count - 1] == _s.base()) );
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
            return !(_a == _s);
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
            return !(_a == _s);
        }

    private:
        /**
         * @brief Gives the window, one element per index in the sequence.
         *
         * @return a tuple of a reference to each.
         */
        template<size_t... I>
        window_type m_deref(
            index_sequence<I...>
        ) const
        {
            return window_type(*m_its[I]...);
        }

        base_iterator m_its[Count];
        bool          m_valid;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    adjacent_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view of each window of Count adjacent elements of
     *        _base.
     *
     * @param[in] _base  the view to slide the window over.
     */
    explicit
    adjacent_view(
        View _base
    )
        : m_base(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first window.
     */
    iterator begin() const
    {
        return iterator(ranges::begin(m_range()),
                        ranges::end(m_range()));
    }

    /**
     * @brief Returns a sentinel at the underlying view's end.
     *
     * @return the sentinel.
     */
    sentinel end() const
    {
        return sentinel(ranges::end(m_range()));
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

    View m_base;
};

// adjacent_transform_view
//   class: f applied to each window, as zip_transform is to zip.
template<typename View,
         typename Func,
         size_t Count>
class adjacent_transform_view
    : public view_interface<adjacent_transform_view<View, Func, Count> >
{
private:
    // adjacent_type
    //   type: the adjacent_view the iterator walks underneath.
    typedef adjacent_view<View, Count> adjacent_type;

public:
    // sentinel
    //   type: the adjacent_view's sentinel, which the iterator meets at the
    // end.
    typedef typename adjacent_type::sentinel sentinel;

    // iterator
    //   class: the adjacent_transform_view's iterator.
    class iterator
    {
    public:
        // reference
        //   type: what the function returns for a window, worked out by
        // adjacent_result: decltype of a member call here would name the class
        // still being defined.
        typedef typename internal::adjacent_result<
            Func, range_reference_t<View>, Count>::type reference;

        // value_type
        //   type: the type of an element.
        typedef typename remove_cv<
            typename remove_reference<reference>::type>::type value_type;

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
            : m_func(0),
              m_it()
        {}

        /**
         * @brief Constructs an iterator over the window at _it, applying _f.
         *
         * @param[in] _f  the view's function; it must outlive the iterator.
         * @param[in] _it  the adjacent_view iterator.
         */
        iterator(
            const Func&                             _f,
            const typename adjacent_type::iterator& _it
        )
            : m_func(&_f),
              m_it(_it)
        {}

        /**
         * @brief Calls the function with the window's elements, as separate
         *        arguments.
         *
         * @return what the function returns.
         */
        reference operator*() const
        {
            return m_call(make_index_sequence<Count>());
        }

        /**
         * @brief Moves the window on by one element.
         *
         * @return *this.
         */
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
         * @brief Tests whether the window has reached the end.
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
            return _a.m_it == _s;
        }

        /**
         * @brief Tests whether the window has reached the end.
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
            return _a.m_it == _s;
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
            return !(_a.m_it == _s);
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
            return !(_a.m_it == _s);
        }

    private:
        /**
         * @brief Calls the function with the window's elements, one argument
         *        per index in the sequence.
         *
         * @return what the function returns.
         */
        template<size_t... I>
        reference m_call(
            index_sequence<I...>
        ) const
        {
            typename adjacent_type::window_type w = *m_it;

            return re_std::invoke(*m_func,
                                  re_std::get<I>(w)...);
        }

        const Func*                      m_func;
        typename adjacent_type::iterator m_it;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    adjacent_transform_view()
        : m_func(),
          m_adjacent()
    {}

    /**
     * @brief Constructs the view that applies _f to each window of Count
     *        adjacent elements of _base.
     *
     * @param[in] _base  the view to slide the window over.
     * @param[in] _f  the function, called with the Count elements of a window.
     */
    adjacent_transform_view(
        View _base,
        Func _f
    )
        : m_func(static_cast<Func&&>(_f)),
          m_adjacent(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first window.
     */
    iterator begin() const
    {
        return iterator(m_func,
                        m_adjacent.begin());
    }

    /**
     * @brief Returns a sentinel at the underlying view's end.
     *
     * @return the sentinel.
     */
    sentinel end() const
    {
        return m_adjacent.end();
    }

private:
    Func          m_func;
    adjacent_type m_adjacent;
};

}  // ranges


//==============================================================================
// 3.  VIEWS::ADJACENT, ADJACENT_TRANSFORM
//==============================================================================

namespace views
{
    // adjacent_fn
    //   class: closure-fn for adjacent: windows of Count elements.
    template<size_t Count>
    struct adjacent_fn : range_adaptor_closure<adjacent_fn<Count>>
    {
        /**
         * @brief Windows _r as tuples of Count neighbors, as views::adjacent
         *        does.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap.
         * @return the view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        ranges::adjacent_view<
            typename internal::all_dispatch<R>::type,
            Count> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;

            return ranges::adjacent_view<
            view_type,
            Count>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r)));
        }
    };

    // adjacent_transform_closure
    //   class: the bound form of views::adjacent_transform: holds the function.
    template<size_t   Count,
             typename Func>
    struct adjacent_transform_closure
        : range_adaptor_closure<adjacent_transform_closure<Count, Func> >
    {
        /**
         * @brief Binds a function.
         *
         * @param[in] _f  the function of Count neighbors.
         */
        RE_STD_CONSTEXPR explicit
        adjacent_transform_closure(
            Func _f
        )
            : m_func(static_cast<Func&&>(_f))
        {}

        /**
         * @brief Views the function's result over each Count neighbors of _r.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap.
         * @return the view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        ranges::adjacent_transform_view<
            typename internal::all_dispatch<R>::type,
            Func,
            Count> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;

            return ranges::adjacent_transform_view<view_type, Func, Count>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
                m_func);
        }

        Func m_func;
    };

    // adjacent_transform_fn
    //   class: views::adjacent_transform, called with a range and a function or
    // with the function alone.
    template<size_t Count>
    struct adjacent_transform_fn
    {
        /**
         * @brief Views the function's result over each Count neighbors of _r.
         *
         * @param[in] _r  the range.
         * @param[in] _f  the function of Count neighbors.
         * @return the view over _r.
         */
        template<typename R,
                 typename Func>
        RE_STD_CONSTEXPR_INLINE
        ranges::adjacent_transform_view<
            typename internal::all_dispatch<R>::type,
            typename decay<Func>::type,
            Count> operator()(
            R&&    _r,
            Func&& _f
        ) const
        {
            return adjacent_transform_closure<Count,
                                              typename decay<Func>::type>(
                static_cast<Func&&>(_f))(static_cast<R&&>(_r));
        }

        /**
         * @brief Binds a function, for a range to be piped into.
         *
         * @param[in] _f  the function of Count neighbors.
         * @return the closure.
         */
        template<typename Func>
        RE_STD_CONSTEXPR_INLINE
        adjacent_transform_closure<Count, typename decay<Func>::type>
        operator()(
            Func&& _f
        ) const
        {
            return adjacent_transform_closure<Count,
                                              typename decay<Func>::type>(
                static_cast<Func&&>(_f));
        }
    };

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
    // adjacent<Count>
    //   variable: the adaptor for windows of Count.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    template<size_t Count>
    inline RE_STD_CONSTEXPR adjacent_fn<Count> adjacent = adjacent_fn<Count>();
#else
    template<size_t Count>
    RE_STD_CONSTEXPR adjacent_fn<Count> adjacent = adjacent_fn<Count>();
#endif
#endif  // variable templates

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
    // adjacent_transform<Count>
    //   variable: the adaptor for a function of Count.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    template<size_t Count>
    inline RE_STD_CONSTEXPR adjacent_transform_fn<Count> adjacent_transform =
        adjacent_transform_fn<Count>();
#else
    template<size_t Count>
    RE_STD_CONSTEXPR adjacent_transform_fn<Count> adjacent_transform =
        adjacent_transform_fn<Count>();
#endif
#endif  // variable templates

    // pairwise
    //   variable: the adaptor for windows of two.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR adjacent_fn<2> pairwise = adjacent_fn<2>();
#else
    static RE_STD_CONSTEXPR adjacent_fn<2> pairwise = adjacent_fn<2>();
#endif

    // pairwise_transform
    //   variable: the adaptor for a function of two neighbors.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR adjacent_transform_fn<2> pairwise_transform =
        adjacent_transform_fn<2>();
#else
    static RE_STD_CONSTEXPR adjacent_transform_fn<2> pairwise_transform =
        adjacent_transform_fn<2>();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ADJACENT_VIEW_HPP
