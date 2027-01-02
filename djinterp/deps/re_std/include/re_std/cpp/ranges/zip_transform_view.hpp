/*******************************************************************************
* re_std [ranges]                                         zip_transform_view.hpp
*
* zip_transform_view view header:
*   zip_transform_view - walks N ranges in lockstep and yields f(a, b, ...)
* rather than the tuple.
*
*   IT IS NOT zip | transform, AND THE DIFFERENCE IS THE CALL SHAPE.
*   Layering transform over zip would hand the callable ONE tuple argument, so
*   every user would have to write `[](auto t){ return get<0>(t)+get<1>(t); }`
*   and unpack by hand.  std specifies the callable as taking the elements as
*   SEPARATE arguments - `[](int a, int b){ return a+b; }` - which is what
*   people actually want and what makes it composable with ordinary binary
*   functions like plus<>.  Implementing it directly rather than as a
*   composition is what preserves that.
*
*   The result is therefore invoke_result over the PACK of references, not
*   over a tuple - which is also why the reference type may legitimately be a
*   prvalue: f may return by value, and usually does.
*
*   SHORTEST-RANGE RULE, as zip - the sentinel test is "ANY component at its
*   end".  See zip_view.hpp.
*
*   STD IS C++23; re_std IS C++11.
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::zip_transform_view, part of re_std's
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
* path:      /include/re_std/cpp/ranges/zip_transform_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_RANGES_ZIP_TRANSFORM_VIEW_HPP
#define RE_STD_RANGES_ZIP_TRANSFORM_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./all.hpp"                       // all_dispatch
#include "../type_traits/type_traits.hpp"  // remove_cv, remove_reference
#include "../utility/utility.hpp"          // index_sequence, operator
#include "../tuple/tuple.hpp"              // tuple
#include "../functional/invoke.hpp"        // invoke
#include "../utility/declval.hpp"          // declval
#include "./view_interface.hpp"            // view_interface
#include "./zip_view.hpp"                  // zip_ops


namespace re_std
{
namespace ranges
{

// zip_transform_view
//   class: f applied to the lockstep elements of N ranges.
template<typename Func,
         typename... Views>
class zip_transform_view
    : public view_interface<zip_transform_view<Func, Views...> >
{
private:
    // iterator_tuple
    //   type: a tuple of each range's iterator type.
    typedef tuple<iterator_t<Views>...> iterator_tuple;

    // sentinel_tuple
    //   type: a tuple of each range's sentinel type.
    typedef tuple<sentinel_t<Views>...> sentinel_tuple;

    // ops
    //   type: the lockstep operations over the tuple of iterators.
    typedef internal::zip_ops<0, sizeof...(Views)> ops;

    // indices
    //   type: the index sequence over the ranges.
    typedef make_index_sequence<sizeof...(Views)> indices;

public:
    // sentinel
    //   class: the zip_transform_view's sentinel, which the iterator meets at
    // the end.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        sentinel()
            : m_ends()
        {}

        /**
         * @brief Constructs a sentinel holding each range's sentinel.
         *
         * @param[in] _e  the tuple of sentinels.
         */
        explicit
        sentinel(
            const sentinel_tuple& _e
        )
            : m_ends(_e)
        {}

        /**
         * @brief Returns the ranges' sentinels.
         *
         * @return a const reference to the tuple of sentinels.
         */
        const sentinel_tuple& ends() const
        {
            return m_ends;
        }

    private:
        sentinel_tuple m_ends;
    };

    // iterator
    //   class: the zip_transform_view's iterator.
    class iterator
    {
    public:
        // reference
        //   type: what the function returns for the ranges' current elements,
        // passed as separate arguments, not one tuple.
        typedef decltype(re_std::invoke(
            declval<const Func&>(),
            declval<range_reference_t<Views> >()...)) reference;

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
              m_its()
        {}

        /**
         * @brief Constructs an iterator at the ranges' positions in _its,
         *        applying _f.
         *
         * @param[in] _f  the view's function; it must outlive the iterator.
         * @param[in] _its  the tuple of iterators, one a range.
         */
        iterator(
            const Func&           _f,
            const iterator_tuple& _its
        )
            : m_func(&_f),
              m_its(_its)
        {}

        /**
         * @brief Returns the ranges' iterators.
         *
         * @return a const reference to the tuple of iterators.
         */
        const iterator_tuple& iters() const
        {
            return m_its;
        }

        /**
         * @brief Calls the function with the ranges' current elements, as
         *        separate arguments.
         *
         * @return what the function returns.
         */
        reference operator*() const
        {
            return m_call(make_index_sequence<sizeof...(Views)>());
        }

        /**
         * @brief Advances each range's iterator.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            ops::advance(m_its);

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
            return _a.m_its == _b.m_its;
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
            return !(_a.m_its == _b.m_its);
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel: whether
         *        any range is at its end.
         *
         * @param[in] _it  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at the end.
         */
        friend
        bool operator==(
            const iterator& _it,
            const sentinel& _s
        )
        {
            return ops::any_at_end(_it.m_its,
                                   _s.ends());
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
            const sentinel& _s,
            const iterator& _it
        )
        {
            return ops::any_at_end(_it.m_its,
                                   _s.ends());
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
            const iterator& _it,
            const sentinel& _s
        )
        {
            return !ops::any_at_end(_it.m_its,
                                    _s.ends());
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
            const sentinel& _s,
            const iterator& _it
        )
        {
            return !ops::any_at_end(_it.m_its,
                                    _s.ends());
        }

    private:
        /**
         * @brief Calls the function with the ranges' current elements, one
         *        argument per index in the sequence.
         *
         * @return what the function returns.
         */
        template<size_t... I>
        auto m_call(
            index_sequence<I...>
        ) const
            -> decltype(re_std::invoke(
                re_std::declval<Func const&>(),
                *re_std::get<I>(re_std::declval<iterator_tuple const&>())...))
        {
            return re_std::invoke(*m_func,
                                  *re_std::get<I>(m_its)...);
        }

        const Func*    m_func;
        iterator_tuple m_its;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    zip_transform_view()
        : m_func(),
          m_views()
    {}

    /**
     * @brief Constructs the view that applies _f to the elements of _views,
     *        taken in lockstep.
     *
     * @param[in] _f  the function, called with one element of each view.
     * @param[in] _views  the views, each moved in.
     */
    zip_transform_view(
        Func     _f,
        Views... _views
    )
        : m_func(static_cast<Func&&>(_f)),
          m_views(static_cast<Views&&>(_views)...)
    {}

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator at each range's first element.
     */
    iterator begin() const
    {
        return iterator(m_func,
                        m_make_begin(indices()));
    }

    /**
     * @brief Returns a sentinel holding each range's end.
     *
     * @return the sentinel.
     */
    sentinel end() const
    {
        return sentinel(m_make_end(indices()));
    }

private:
    /**
     * @brief Returns the views as the ranges the iterators walk, which begin()
     *        needs on a const view as well.
     *
     * @return the views, not const.
     */
    tuple<Views...>& m_ranges() const
    {
        return const_cast<tuple<Views...>&>(m_views);
    }

    /**
     * @brief Gives a tuple of the ranges' begins.
     *
     * @return the tuple of iterators.
     */
    template<size_t... I>
    iterator_tuple m_make_begin(
        index_sequence<I...>
    ) const
    {
        return iterator_tuple(ranges::begin(re_std::get<I>(m_ranges()))...);
    }

    /**
     * @brief Gives a tuple of the ranges' ends.
     *
     * @return the tuple of sentinels.
     */
    template<size_t... I>
    sentinel_tuple m_make_end(
        index_sequence<I...>
    ) const
    {
        return sentinel_tuple(ranges::end(re_std::get<I>(m_ranges()))...);
    }

    Func m_func;
    tuple<Views...> m_views;
};

}  // ranges


//==============================================================================
// 2.  VIEWS::ZIP_TRANSFORM
//==============================================================================

namespace views
{
    // zip_transform_fn
    //   class: views::zip_transform, called with a function and the ranges.
    struct zip_transform_fn
    {
        /**
         * @brief Views the function's result over an element of each range, as
         *        views::zip_transform does; the shortest ends it.
         *
         * @param[in] _f  the function of one element of each.
         * @param[in] _rs  the ranges: views, or ranges views::all can wrap.
         * @return the view over them.
         */
        template<typename Func,
                 typename... Rs>
        RE_STD_CONSTEXPR_INLINE
        ranges::zip_transform_view<
            typename decay<Func>::type,
            typename internal::all_dispatch<Rs>::type...> operator()(
            Func&&  _f,
            Rs&&... _rs
        ) const
        {
            return ranges::zip_transform_view<
                typename decay<Func>::type,
                typename internal::all_dispatch<Rs>::type...>(
                static_cast<Func&&>(_f),
                internal::all_dispatch<Rs>::call(static_cast<Rs&&>(_rs))...);
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR zip_transform_fn zip_transform = zip_transform_fn();
#else
    static RE_STD_CONSTEXPR zip_transform_fn zip_transform = zip_transform_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ZIP_TRANSFORM_VIEW_HPP
