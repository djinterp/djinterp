/*******************************************************************************
* djinterp [re_std]                                        cache_latest_view.hpp
*
* cache_latest_view, and views::cache_latest:
*   A range each of whose elements is asked for once, however often it is looked
* at: what is dear to make by transform is not made twice for a filter after it
* (C++26).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::cache_latest_view and
* re_std::views::cache_latest, part of re_std's <ranges>; it needs C++11 or
* later.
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
* path:      /inc/re_std/cpp/ranges/cache_latest_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CACHE_LATEST_VIEW_HPP
#define RE_STD_RANGES_CACHE_LATEST_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./all.hpp"                          // views::all
#include "./iterator_t.hpp"                   // iterator_t
#include "./non_propagating_cache.hpp"        // non_propagating_cache
#include "./range_adaptor_closure.hpp"        // range_adaptor_closure
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./range_reference_t.hpp"            // range_reference_t
#include "./range_rvalue_reference_t.hpp"     // range_rvalue_reference_t
#include "./range_size_t.hpp"                 // range_size_t
#include "./range_value_t.hpp"                // range_value_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators


namespace re_std
{

namespace ranges
{

// cache_latest_view
//   class: the elements of a View, each of which is asked for once, however
// often it is looked at.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class cache_latest_view
    : public view_interface<cache_latest_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_input_range<View>::value,
        "re_std::ranges::cache_latest_view: the view is one that is read");

    class iterator;
    class sentinel;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    cache_latest_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base(),
          m_latest()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    cache_latest_view(
        View _base
    )
        : m_base(re_std::move(_base)),
          m_latest()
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
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    begin()
    {
        return iterator(*this);
    }

    /**
     * @brief Gives the end.
     *
     * @return a sentinel.
     */
    RE_STD_CONSTEXPR_CPP14
    sentinel
    end()
    {
        return sentinel(*this);
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_size_t<Base>
    size()
    {
        return ranges::size(m_base);
    }

    /**
     * @brief Says how many elements there are, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    range_size_t<Base>
    size() const
    {
        return ranges::size(m_base);
    }

    /**
     * @brief Says about how many elements there are.
     *
     * @return about how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::range_hint_t<Base>
    reserve_hint()
    {
        return ranges::reserve_hint(m_base);
    }

    /**
     * @brief Says about how many elements there are, of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::range_hint_t<Base>
    reserve_hint() const
    {
        return ranges::reserve_hint(m_base);
    }

private:
    // latest_cache
    //   type: room for what an iterator gave last, or for a pointer to it,
    // where it is there.
    typedef re_std::internal::non_propagating_cache<
        typename conditional<
            is_reference<range_reference_t<View> >::value,
            typename add_pointer<range_reference_t<View> >::type,
            range_reference_t<View> >::type> latest_cache;

    View         m_base;
    latest_cache m_latest;
};

// cache_latest_view::iterator
//   class: goes on once: not to be copied.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class cache_latest_view<View>::iterator
    : public re_std::internal::category_member<
          false,
          re_std::internal::input_category>
{
    friend cache_latest_view;

public:
    // iterator_concept, value_type, difference_type, reference, pointer
    //   type: it goes on once; the elements', and the distance's between two.
    typedef re_std::internal::std_input_tag iterator_concept;
    typedef range_value_t<View>      value_type;
    typedef range_difference_t<View> difference_type;
    typedef range_reference_t<View>& reference;
    typedef void                     pointer;

    // one that is copied would go on for both
    iterator(const iterator&) = delete;
    iterator(iterator&&)      = default;

    iterator& operator=(const iterator&) = delete;
    iterator& operator=(iterator&&)      = default;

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
     * @brief Gives the element: what the view gave for it the first time.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    reference
    operator*() const
    {
        return latest(is_reference<range_reference_t<View> >());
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
        m_parent->m_latest.reset();
        ++m_current;

        return *this;
    }

    /**
     * @brief Goes to the next element.
     */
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
     * @brief Gives the element, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return what the view's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    range_rvalue_reference_t<View>
    iter_move(
        const iterator& _at
    ) noexcept(
        noexcept(ranges::iter_move(
            re_std::declval<const iterator_t<View>&>())))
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
    ) noexcept(
        noexcept(ranges::iter_swap(
            re_std::declval<const Held&>(),
            re_std::declval<const Held&>())))
    {
        ranges::iter_swap(_a.m_current, _b.m_current);

        return;
    }

private:
    /**
     * @brief Makes one of the view.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    iterator(
        cache_latest_view& _parent
    )
        : m_parent(re_std::addressof(_parent)),
          m_current(ranges::begin(_parent.m_base))
    {}

    /**
     * @brief Gives what is there, by the pointer that is kept.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    reference
    latest(
        true_type
    ) const
    {
        if (!m_parent->m_latest.has_value())
        {
            range_reference_t<View> given = *m_current;

            m_parent->m_latest.emplace(re_std::addressof(given));
        }

        return **m_parent->m_latest;
    }

    /**
     * @brief Gives what is kept.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    reference
    latest(
        false_type
    ) const
    {
        if (!m_parent->m_latest.has_value())
        {
            m_parent->m_latest.emplace_deref(m_current);
        }

        return *m_parent->m_latest;
    }

    cache_latest_view* m_parent;
    iterator_t<View>   m_current;
};

// cache_latest_view::sentinel
//   class: the end of the view.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class cache_latest_view<View>::sentinel
{
    friend cache_latest_view;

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

    /**
     * @brief Says how far it is from an iterator to the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return how many elements.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<View>
    operator-(
        const sentinel& _a,
        const iterator& _b
    )
    {
        return (_a.m_end - _b.base());
    }

    /**
     * @brief Says how far it is from the end back to an iterator.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return how many elements, less than 0.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<View>
    operator-(
        const iterator& _a,
        const sentinel& _b
    )
    {
        return -(_b - _a);
    }

private:
    /**
     * @brief Makes one of a view's end.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        cache_latest_view& _parent
    )
        : m_end(ranges::end(_parent.m_base))
    {}

    sentinel_t<View> m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
cache_latest_view(
    Range&&
) -> cache_latest_view<views::all_t<Range>>;

#endif

}  // ranges

using ranges::cache_latest_view;

namespace internal
{

    // cache_latest_fn
    //   struct: views::cache_latest.
    struct cache_latest_fn
        : ranges::range_adaptor_closure<cache_latest_fn>
    {
        /**
         * @brief Makes a view of a range whose elements are each asked for
         *        once.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_input_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::cache_latest_view<ranges::views::all_t<Range> >
        operator()(
            Range&& _range
        ) const
        {
            return ranges::cache_latest_view<ranges::views::all_t<Range> >(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // cache_latest
    //   object: makes a view of a range whose elements are each asked for once.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::cache_latest_fn cache_latest{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CACHE_LATEST_VIEW_HPP
