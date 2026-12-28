/*******************************************************************************
* djinterp [re_std]                                            chunk_by_view.hpp
*
* chunk_by_view, and views::chunk_by:
*   The parts of a range whose elements belong together, as a predicate says of
* each two that are beside one another: the runs of equal numbers (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::chunk_by_view and
* re_std::views::chunk_by, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/chunk_by_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CHUNK_BY_VIEW_HPP
#define RE_STD_RANGES_CHUNK_BY_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"           // invoke
#include "../iterator/default_sentinel.hpp"   // default_sentinel_t
#include "../iterator/indirect_callable.hpp"  // is_indirect_binary_predicate
#include "../iterator/range_operations.hpp"   // ranges::advance, next
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../optional/in_place.hpp"           // in_place, in_place_t
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./all.hpp"                          // views::all
#include "./iterator_t.hpp"                   // iterator_t
#include "./movable_box.hpp"                  // movable_box
#include "./non_propagating_cache.hpp"        // non_propagating_cache
#include "./range_adaptor_closure.hpp"        // range_adaptor_closure
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./subrange.hpp"                     // subrange
#include "./view_interface.hpp"               // view_interface


namespace re_std
{

namespace internal
{

    // is_related
    //   trait: whether a Predicate, an object, says of two elements of a Range,
    // which is gone through more than once, whether they belong together.
    template<typename Range,
             typename Predicate,
             bool     IsForward = ( (is_forward_range<Range>::value) &&
                                    (is_object<Predicate>::value) )>
    struct is_related
        : false_type
    {};

    // is_related<Range, Predicate, true>
    //   trait: asks.
    template<typename Range,
             typename Predicate>
    struct is_related<Range, Predicate, true>
        : is_indirect_binary_predicate<Predicate,
                                       ranges::iterator_t<Range>,
                                       ranges::iterator_t<Range> >
    {};

}  // internal

namespace ranges
{

// chunk_by_view
//   class: the parts of a View whose elements belong together, as a Predicate
// says of each two that are beside one another.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_related<View, Predicate>::value))
#endif
class chunk_by_view
    : public view_interface<chunk_by_view<View, Predicate> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_related<View, Predicate>::value,
        "re_std::ranges::chunk_by_view: the view is gone through more than "
        "once, and its predicate says yes or no of two of its elements");

    class iterator;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename Other = Predicate,
             typename enable_if<
                 ( (is_default_constructible<Held>::value) &&
                   (is_default_constructible<Other>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    chunk_by_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_base(),
          m_predicate(),
          m_next()
    {}

    /**
     * @brief Makes one of a view and a predicate.
     *
     * @param[in] _base       the view.
     * @param[in] _predicate  what says of an element and the next whether they
     *                        are in one part.
     */
    RE_STD_CONSTEXPR explicit
    chunk_by_view(
        View      _base,
        Predicate _predicate
    )
        : m_base(re_std::move(_base)),
          m_predicate(re_std::move(_predicate)),
          m_next()
    {}

    /**
     * @brief Gives the view that it is made of.
     *
     * @return a copy of it.
     */
    template<typename Kept = View,
             typename enable_if<is_copy_constructible<Kept>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    Kept
    base() const&
    {
        return m_base;
    }

    /**
     * @brief Gives the view that it is made of, moved.
     *
     * @return the view.
     */
    RE_STD_CONSTEXPR_CPP14
    View
    base() &&
    {
        return re_std::move(m_base);
    }

    /**
     * @brief Gives the predicate.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Predicate&
    pred() const
    {
        return *m_predicate;
    }

    /**
     * @brief Gives an iterator to the first part; where that ends is looked for
     *        once.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    begin()
    {
        if (!m_next.has_value())
        {
            m_next.emplace(find_next(ranges::begin(m_base)));
        }

        return iterator(*this, ranges::begin(m_base), *m_next);
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator
    end()
    {
        return iterator(*this, ranges::end(m_base), ranges::end(m_base));
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return what is reached there.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    default_sentinel_t
    end()
    {
        return default_sentinel_t();
    }

private:
    // next_cache
    //   type: room for where the second part begins.
    typedef re_std::internal::non_propagating_cache<
        iterator_t<View> > next_cache;

    /**
     * @brief Finds where the next part begins.
     *
     * @param[in] _from  where this one begins.
     * @return an iterator; the end, where there is none.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    find_next(
        iterator_t<View> _from
    )
    {
        if (_from == ranges::end(m_base))
        {
            return _from;
        }

        iterator_t<View> before = _from;

        ++_from;

        while (_from != ranges::end(m_base))
        {
            if (!static_cast<bool>(
                    re_std::invoke(*m_predicate, *before, *_from)))
            {
                break;
            }

            ++before;
            ++_from;
        }

        return _from;
    }

    /**
     * @brief Finds where the part before begins.
     *
     * @param[in] _from  where this one begins: not the begin of all.
     * @return an iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    find_before(
        iterator_t<View> _from
    )
    {
        const iterator_t<View> first = ranges::begin(m_base);
        iterator_t<View>       at    = --_from;

        while (at != first)
        {
            --at;

            if (!static_cast<bool>(re_std::invoke(*m_predicate, *at, *_from)))
            {
                break;
            }

            --_from;
        }

        return _from;
    }

    View                                     m_base;
    RE_STD_NO_UNIQUE_ADDRESS re_std::internal::movable_box<
        Predicate> m_predicate;
    next_cache                               m_next;
};

// chunk_by_view::iterator
//   class: goes from part to part.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_related<View, Predicate>::value))
#endif
class chunk_by_view<View, Predicate>::iterator
{
    friend chunk_by_view;

public:
    // iterator_concept, iterator_category
    //   type: how it goes: backwards, where the view does; and an input
    // iterator to C++17, for it gives a part that it makes.
    typedef typename conditional<
        re_std::internal::is_bidirectional_range<View>::value,
        re_std::internal::std_bidirectional_tag,
        re_std::internal::std_forward_tag>::type iterator_concept;
    typedef re_std::internal::std_input_tag      iterator_category;

    // value_type, difference_type, reference, pointer
    //   type: a part, and the distance's between two elements.
    typedef subrange<iterator_t<View> > value_type;
    typedef range_difference_t<View>    difference_type;
    typedef subrange<iterator_t<View> > reference;
    typedef void                        pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() noexcept(
        is_nothrow_default_constructible<
            iterator_t<View> >::value)
        : m_parent(nullptr),
          m_current(),
          m_next()
    {}

    /**
     * @brief Gives the part.
     *
     * @return a subrange of the view.
     */
    RE_STD_CONSTEXPR
    value_type
    operator*() const
    {
        return value_type(m_current, m_next);
    }

    /**
     * @brief Goes to the next part.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        m_current = m_next;
        m_next    = m_parent->find_next(m_current);

        return *this;
    }

    /**
     * @brief Goes to the next part.
     *
     * @return one that is where this one was.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    operator++(
        int
    )
    {
        iterator old(*this);

        ++*this;

        return old;
    }

    /**
     * @brief Goes back to the part before.
     *
     * @return *this.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_bidirectional_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        m_next    = m_current;
        m_current = m_parent->find_before(m_next);

        return *this;
    }

    /**
     * @brief Goes back to the part before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_bidirectional_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator
    operator--(
        int
    )
    {
        iterator old(*this);

        --*this;

        return old;
    }

    /**
     * @brief Says whether two iterators are at the same element.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if they are.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const iterator& _b
    )
    {
        return static_cast<bool>(_a.m_current == _b.m_current);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether two iterators are not.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_a == _b);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if it is.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const default_sentinel_t&
    )
    {
        return static_cast<bool>(_a.m_current == _a.m_next);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if it is.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const default_sentinel_t& _a,
        const iterator&           _b
    )
    {
        return (_b == _a);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator&           _a,
        const default_sentinel_t& _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const default_sentinel_t& _a,
        const iterator&           _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of a view, where a part begins, and where the next does.
     *
     * @param[in,out] _parent   the view.
     * @param[in]     _current  where the part begins.
     * @param[in]     _next     where the next one does.
     */
    RE_STD_CONSTEXPR
    iterator(
        chunk_by_view&   _parent,
        iterator_t<View> _current,
        iterator_t<View> _next
    )
        : m_parent(re_std::addressof(_parent)),
          m_current(re_std::move(_current)),
          m_next(re_std::move(_next))
    {}

    chunk_by_view*   m_parent;
    iterator_t<View> m_current;
    iterator_t<View> m_next;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range,
         typename Predicate>
chunk_by_view(
    Range&&,
    Predicate
) -> chunk_by_view<views::all_t<Range>, Predicate>;

#endif

}  // ranges

using ranges::chunk_by_view;

namespace internal
{

    // chunk_by_fn
    //   struct: views::chunk_by.
    struct chunk_by_fn
    {
        /**
         * @brief Makes a view of a range.
         *
         * @param[in] _range      the range, forwarded.
         * @param[in] _predicate  what says of an element and the next whether
         *                        they are in one part.
         * @return the view.
         */
        template<typename Range,
                 typename Given,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_related<ranges::views::all_t<Range>,
                                   typename decay<Given>::type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::chunk_by_view<
            ranges::views::all_t<Range>,
            typename decay<Given>::type>
        operator()(
            Range&& _range,
            Given&& _predicate
        ) const
        {
            return ranges::chunk_by_view<
                ranges::views::all_t<Range>,
                typename decay<Given>::type>(
                ranges::views::all(re_std::forward<Range>(_range)),
                re_std::forward<Given>(_predicate));
        }

        /**
         * @brief Keeps what the view is to be made of, for a range that comes
         *        after a |.
         *
         * @param[in] _predicate  what says of an element and the next whether
         *                        they are in one part.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<chunk_by_fn, Given>
        operator()(
            Given&& _predicate
        ) const
        {
            return adaptor_bound_to<chunk_by_fn, Given>(
                in_place,
                re_std::forward<Given>(_predicate));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // chunk_by
    //   object: makes a view of the parts of a range whose elements belong
    // together.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::chunk_by_fn chunk_by{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CHUNK_BY_VIEW_HPP
