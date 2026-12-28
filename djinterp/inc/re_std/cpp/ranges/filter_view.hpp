/*******************************************************************************
* djinterp [re_std]                                              filter_view.hpp
*
* filter_view, and views::filter:
*   The elements of a range of which a predicate says yes, found as the view is
* gone through. The first is looked for once, where the range can be gone
* through again: so begin is not there for a const view.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::filter_view and
* re_std::views::filter, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/filter_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_FILTER_VIEW_HPP
#define RE_STD_RANGES_FILTER_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"     // compares_equal, is_copyable
#include "../functional/invoke.hpp"           // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/indirect_callable.hpp"  // is_indirect_unary_predicate
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../memory/addressof.hpp"            // addressof
#include "../optional/in_place.hpp"           // in_place, in_place_t
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./all.hpp"                          // views::all
#include "./iterator_t.hpp"                   // iterator_t
#include "./movable_box.hpp"                  // movable_box
#include "./non_propagating_cache.hpp"        // non_propagating_cache
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./range_reference_t.hpp"            // range_reference_t
#include "./range_rvalue_reference_t.hpp"     // range_rvalue_reference_t
#include "./range_value_t.hpp"                // range_value_t
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators


namespace re_std
{

namespace internal
{

    // is_tested
    //   trait: whether a Predicate, an object, says yes or no of a Range's
    // elements.
    template<typename Range,
             typename Predicate,
             bool     IsRead = ( (is_input_range<Range>::value) &&
                                 (is_object<Predicate>::value) )>
    struct is_tested
        : false_type
    {};

    // is_tested<Range, Predicate, true>
    //   trait: asks.
    template<typename Range,
             typename Predicate>
    struct is_tested<Range, Predicate, true>
        : is_indirect_unary_predicate<Predicate, ranges::iterator_t<Range> >
    {};

    // filtered_category
    //   trait: the category of an iterator that leaves elements out: the
    // base's, and bidirectional at most.
    template<typename Iter>
    struct filtered_category
        : conditional<
              is_base_of<std_random_access_tag,
                         typename category_of<Iter>::type>::value,
              type_identity<std_bidirectional_tag>,
              category_of<Iter> >::type
    {};

    // filtered_concept
    //   trait: the same of how it goes.
    template<typename Range>
    struct filtered_concept
    {
        // type
        //   type: std's tag.
        typedef typename conditional<
            is_bidirectional_range<Range>::value,
            std_bidirectional_tag,
            typename traversal_tag<Range>::type>::type type;
    };

}  // internal

namespace ranges
{

// filter_view
//   class: the elements of a View of which a Predicate says yes.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_tested<View, Predicate>::value))
#endif
class filter_view
    : public view_interface<filter_view<View, Predicate> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_tested<View, Predicate>::value,
        "re_std::ranges::filter_view: its predicate says yes or no of the "
        "view's elements");

    class iterator;
    class sentinel;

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
    filter_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_base(),
          m_predicate(),
          m_begin()
    {}

    /**
     * @brief Makes one of a view and a predicate.
     *
     * @param[in] _base       the view.
     * @param[in] _predicate  what says yes or no of each of its elements.
     */
    RE_STD_CONSTEXPR explicit
    filter_view(
        View      _base,
        Predicate _predicate
    )
        : m_base(re_std::move(_base)),
          m_predicate(re_std::move(_predicate)),
          m_begin()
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
     * @brief Gives an iterator to the first element of which the predicate says
     *        yes; looked for once, where the view can be gone through again.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    begin()
    {
        return begin_by(re_std::internal::is_forward_range<View>());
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
        return iterator(*this, ranges::end(m_base));
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel
    end()
    {
        return sentinel(ranges::end(m_base));
    }

private:
    /**
     * @brief Finds the first element, from one on.
     *
     * @param[in] _at  where to begin.
     * @return where it is, or the end.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    find_from(
        iterator_t<View> _at
    )
    {
        const sentinel_t<View> last = ranges::end(m_base);

        while ( (_at != last) &&
                (!static_cast<bool>(re_std::invoke(*m_predicate, *_at))) )
        {
            ++_at;
        }

        return _at;
    }

    /**
     * @brief Gives the begin of a view that is gone through again: looks for it
     *        once.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP20
    iterator
    begin_by(
        true_type
    )
    {
        if (!m_begin.has_value())
        {
            m_begin.emplace(find_from(ranges::begin(m_base)));
        }

        return iterator(*this, *m_begin);
    }

    /**
     * @brief Gives the begin of one that is not.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator
    begin_by(
        false_type
    )
    {
        return iterator(*this, find_from(ranges::begin(m_base)));
    }

    // begin_cache
    //   type: room for the begin, where it is looked for once.
    typedef typename conditional<
        re_std::internal::is_forward_range<View>::value,
        re_std::internal::non_propagating_cache<iterator_t<View> >,
        re_std::internal::no_cache>::type begin_cache;

    View                                     m_base;
    RE_STD_NO_UNIQUE_ADDRESS re_std::internal::movable_box<
        Predicate> m_predicate;
    begin_cache                              m_begin;
};

// filter_view::iterator
//   class: an iterator of the view.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_tested<View, Predicate>::value))
#endif
class filter_view<View, Predicate>::iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<View>::value,
          re_std::internal::filtered_category<iterator_t<View> > >
{

    friend filter_view;

public:
    // iterator_concept
    //   type: how it goes: backwards at most.
    typedef typename re_std::internal::filtered_concept<View>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: those of the view's iterator.
    typedef range_value_t<View>      value_type;
    typedef range_difference_t<View> difference_type;
    typedef range_reference_t<View>  reference;
    typedef typename re_std::internal::pointer_of<iterator_t<View> >::type
        pointer;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = iterator_t<View>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_current(),
          m_parent(nullptr)
    {}

    /**
     * @brief Gives the iterator of the view.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const iterator_t<View>&
    base() const& RE_STD_NOEXCEPT
    {
        return m_current;
    }

    /**
     * @brief Gives the iterator of the view, moved.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    base() &&
    {
        return re_std::move(m_current);
    }

    /**
     * @brief Gives the element.
     *
     * @return what the view's iterator gives.
     */
    RE_STD_CONSTEXPR
    range_reference_t<View>
    operator*() const
    {
        return *m_current;
    }

    /**
     * @brief Gives the view's iterator, for its ->.
     *
     * @return a copy of it.
     */
    template<typename Held = iterator_t<View>,
             typename enable_if<
                 ( (re_std::internal::has_arrow<Held>::value) &&
                   (re_std::internal::is_copyable<Held>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    Held
    operator->() const
    {
        return m_current;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        ++m_current;
        m_current = m_parent->find_from(re_std::move(m_current));

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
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
     * @brief Goes to the next element, of a range that is read once.
     */
    template<typename Held = View,
             typename enable_if<
                 !re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    void
    operator++(
        int
    )
    {
        ++*this;

        return;
    }

    /**
     * @brief Goes back to the element before.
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
        do
        {
            --m_current;
        }
        while (!static_cast<bool>(re_std::invoke(*m_parent->m_predicate,
                                                 *m_current)));

        return *this;
    }

    /**
     * @brief Goes back to the element before.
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
    template<typename Held = iterator_t<View>,
             typename enable_if<
                 re_std::internal::compares_equal<Held, Held>::value,
                 int>::type = 0>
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
    template<typename Held = iterator_t<View>,
             typename enable_if<
                 re_std::internal::compares_equal<Held, Held>::value,
                 int>::type = 0>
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
     * @brief Gives the element, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return what the view's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    range_rvalue_reference_t<View>
    iter_move(
        const iterator& _at
    ) noexcept(noexcept(ranges::iter_move(_at.m_current)))
    {
        return ranges::iter_move(_at.m_current);
    }

    /**
     * @brief Exchanges two elements.
     *
     * @param[in] _a  an iterator to the one.
     * @param[in] _b  an iterator to the other.
     */
    template<typename Held = iterator_t<View>,
             typename enable_if<
                 re_std::internal::is_indirectly_swappable<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const iterator& _a,
        const iterator& _b
    ) noexcept(noexcept(ranges::iter_swap(_a.m_current, _b.m_current)))
    {
        ranges::iter_swap(_a.m_current, _b.m_current);

        return;
    }

private:
    /**
     * @brief Makes one of a view and where it is in that.
     *
     * @param[in] _parent   the view.
     * @param[in] _current  where.
     */
    RE_STD_CONSTEXPR
    iterator(
        filter_view&     _parent,
        iterator_t<View> _current
    )
        : m_current(re_std::move(_current)),
          m_parent(re_std::addressof(_parent))
    {}

    iterator_t<View> m_current;
    filter_view*     m_parent;
};

// filter_view::sentinel
//   class: the end of the view, where that is no iterator.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_tested<View, Predicate>::value))
#endif
class filter_view<View, Predicate>::sentinel
{
    friend filter_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = sentinel_t<View>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_end()
    {}

    /**
     * @brief Gives the view's end.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR
    sentinel_t<View>
    base() const
    {
        return m_end;
    }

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
        const sentinel& _b
    )
    {
        return static_cast<bool>(_a.base() == _b.m_end);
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
        const sentinel& _a,
        const iterator& _b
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
        const iterator& _a,
        const sentinel& _b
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
        const sentinel& _a,
        const iterator& _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of the view's end.
     *
     * @param[in] _end  that.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        sentinel_t<View> _end
    )
        : m_end(re_std::move(_end))
    {}

    sentinel_t<View> m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range,
         typename Predicate>
filter_view(
    Range&&,
    Predicate
) -> filter_view<views::all_t<Range>, Predicate>;

#endif

}  // ranges

using ranges::filter_view;

namespace internal
{

    // filter_fn
    //   struct: views::filter.
    struct filter_fn
    {
        /**
         * @brief Makes a view of a range.
         *
         * @param[in] _range      the range, forwarded.
         * @param[in] _predicate  what says yes or no of each element.
         * @return the view.
         */
        template<typename Range,
                 typename Given,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_tested<ranges::views::all_t<Range>,
                                  typename decay<Given>::type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::filter_view<
            ranges::views::all_t<Range>,
            typename decay<Given>::type>
        operator()(
            Range&& _range,
            Given&& _predicate
        ) const
        {
            return ranges::filter_view<
                ranges::views::all_t<Range>,
                typename decay<Given>::type>(
                ranges::views::all(re_std::forward<Range>(_range)),
                re_std::forward<Given>(_predicate));
        }

        /**
         * @brief Keeps what the view is to be made of, for a range that comes
         *        after a |.
         *
         * @param[in] _predicate  what says yes or no of each element.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<filter_fn, Given>
        operator()(
            Given&& _predicate
        ) const
        {
            return adaptor_bound_to<filter_fn, Given>(
                in_place,
                re_std::forward<Given>(_predicate));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // filter
    //   object: makes a view of the elements of which a predicate says yes.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::filter_fn filter{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_FILTER_VIEW_HPP
