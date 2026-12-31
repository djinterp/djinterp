/*******************************************************************************
* re_std [ranges]                                                   zip_view.hpp
*
* zip_view view header:
*   zip_view - walks N ranges in lockstep, yielding a tuple of references.
*
*   IT ENDS AT THE SHORTEST RANGE, and that single rule is most of the design.
* The sentinel comparison is therefore "is ANY component at its end", not
* "are ALL components at their ends" - the second would run off the end of
* every range shorter than the longest one, which is undefined behaviour
* rather than a wrong answer.  There is a test for exactly this with ranges of
* differing length.
*
*   DEREFERENCING YIELDS A TUPLE OF REFERENCES, not of values, so writing
* through a zipped element mutates the underlying range.  That is what makes
* `zip(a, b)` usable as an output range and what makes zip + sort work.  It
* also means value_type and reference are DIFFERENT types - tuple<T...> versus
* tuple<T&...> - which is why the iterator declares both rather than deriving
* one from the other.
*
*   COMPONENT ITERATORS ARE ADVANCED IN LOCKSTEP by a recursive helper rather
* than an index_sequence fold, because a fold expression is C++17 and this
* header reaches C++11.
*
*   STD IS C++23; re_std IS C++11 - a twelve-year back-port. The adaptor needs
* variadic templates and a tuple, both C++11; std was late because <ranges>
* itself was.
*
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::zip_view, part of re_std's <ranges>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/zip_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_RANGES_ZIP_VIEW_HPP
#define RE_STD_RANGES_ZIP_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../tuple/tuple_compare.hpp"            // operator==
#include "./all.hpp"                             // all_dispatch
#include "../type_traits/type_traits.hpp"        // remove_reference
#include "../utility/utility.hpp"                // index_sequence, operator
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../tuple/tuple.hpp"                    // tuple
#include "../tuple/tuple_get.hpp"                // get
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

    // zip_ops
    //   struct: lockstep operations over a tuple of component iterators.
    // Recursive rather than a fold expression, which would need C++17.
    template<size_t Index,
             size_t Count>
    struct zip_ops
    {
        /**
         * @brief Tests whether any of the iterators from Index on has reached
         *        its own sentinel.
         *
         * @note Any, not all: the zip ends with its shortest range.
         *
         * @param[in] _its  the tuple of iterators.
         * @param[in] _sents  the tuple of sentinels, one for each.
         * @return true when one of them is at its end.
         */
        template<typename Its,
                 typename Sents>
        static
        bool any_at_end(
            const Its&   _its,
            const Sents& _sents
        )
        {
            //   ANY, not all - see the header note.
            return ( (re_std::get<Index>(_its) == re_std::get<Index>(_sents)) ||
                     (zip_ops<Index + 1, Count>::any_at_end(_its,
                                                            _sents)) );
        }

        /**
         * @brief Advances each of the iterators from Index on.
         *
         * @param[in,out] _its  the tuple of iterators.
         */
        template<typename Its>
        static
        void advance(
            Its& _its
        )
        {
            ++re_std::get<Index>(_its);
            zip_ops<Index + 1, Count>::advance(_its);

            return;
        }
    };

    // zip_ops<Count, Count>
    //   struct: the recursion's end: past the last iterator, nothing is left to
    // do.
    template<size_t Count>
    struct zip_ops<Count, Count>
    {
        /**
         * @brief Ends the recursion: past the last iterator, none is at its
         *        end.
         *
         * @return false.
         */
        template<typename Its,
                 typename Sents>
        static
        bool any_at_end(
            const Its&,
            const Sents&
        )
        {
            return false;
        }

        /**
         * @brief Ends the recursion: past the last iterator, there is none to
         *        advance.
         */
        template<typename Its>
        static
        void advance(
            Its&
        )
        {
            return;
        }
    };

}  // internal

// zip_view
//   class: N ranges walked in lockstep.
template<typename... Views>
class zip_view : public view_interface<zip_view<Views...> >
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
    //   class: the zip_view's sentinel, which the iterator meets at the end.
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
         * @param[in] _ends  the tuple of sentinels.
         */
        explicit
        sentinel(
            const sentinel_tuple& _ends
        )
            : m_ends(_ends)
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
    //   class: the zip_view's iterator.
    class iterator
    {
    public:
        // value_type
        //   type: a tuple of the ranges' value types. It differs from
        // reference, a tuple of references: an algorithm can copy an element
        // out, and write through one.
        typedef tuple<typename remove_reference<
                    range_reference_t<Views> >::type...> value_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef tuple<range_reference_t<Views>...> reference;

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
            : m_its()
        {}

        /**
         * @brief Constructs an iterator at the ranges' positions in _its.
         *
         * @param[in] _its  the tuple of iterators, one a range.
         */
        explicit
        iterator(
            const iterator_tuple& _its
        )
            : m_its(_its)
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
         * @brief Returns the ranges' current elements together.
         *
         * @return a tuple of a reference to each.
         */
        reference operator*() const
        {
            return m_deref(make_index_sequence<sizeof...(Views)>());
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
         * @note The comparisons are friends defined in the class. A
         *       namespace-scope template taking a zip_view<Views...>::iterator
         *       could never deduce Views, so it would never be called; a friend
         *       needs no deduction, and argument-dependent lookup finds it.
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
         *        any range is at its end, the zip ending with its shortest
         *        range.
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
         * @brief Gives a tuple of the ranges' current elements, one per index
         *        in the sequence.
         *
         * @return a tuple of a reference to each.
         */
        template<size_t... I>
        tuple<range_reference_t<Views>...> m_deref(
            index_sequence<I...>
        ) const
        {
            return tuple<range_reference_t<Views>...>(
                *re_std::get<I>(m_its)...);
        }

        iterator_tuple m_its;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    zip_view()
        : m_views()
    {}

    /**
     * @brief Constructs the view that walks _views in lockstep.
     *
     * @param[in] _views  the views to zip, each moved in.
     */
    explicit
    zip_view(
        Views... _views
    )
        : m_views(static_cast<Views&&>(_views)...)
    {}

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator at each range's first element.
     */
    iterator begin() const
    {
        return iterator(m_make_begin(indices()));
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

    tuple<Views...> m_views;
};

}  // ranges


//==============================================================================
// 2.  VIEWS::ZIP
//==============================================================================

namespace views
{
    // zip_fn
    //   class: views::zip, called with the ranges.
    struct zip_fn
    {
        /**
         * @brief Walks the ranges together, as views::zip does: each element is
         *        a tuple of theirs, and the shortest ends it.
         *
         * @param[in] _rs  the ranges: views, or ranges views::all can wrap.
         * @return the view over them.
         */
        template<typename... Rs>
        RE_STD_CONSTEXPR_INLINE
        ranges::zip_view<typename internal::all_dispatch<Rs>::type...>
        operator()(
            Rs&&... _rs
        ) const
        {
            return ranges::zip_view<
                typename internal::all_dispatch<Rs>::type...>(
                internal::all_dispatch<Rs>::call(static_cast<Rs&&>(_rs))...);
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR zip_fn zip = zip_fn();
#else
    static RE_STD_CONSTEXPR zip_fn zip = zip_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ZIP_VIEW_HPP
