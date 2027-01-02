/*******************************************************************************
* djinterp [re_std]                                               chunk_view.hpp
*
* chunk_view, and views::chunk:
*   The parts of a range, of so many elements each; the last one may have fewer:
* the lines of a table that is given as one row (C++23). Of a range that is read
* once each part has to be gone through before the next.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::chunk_view and re_std::views::chunk,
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
* path:      /inc/re_std/cpp/ranges/chunk_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CHUNK_VIEW_HPP
#define RE_STD_RANGES_CHUNK_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"     // compares_equal, is_copyable
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/default_sentinel.hpp"   // default_sentinel_t
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../iterator/range_operations.hpp"   // ranges::advance, next
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../optional/in_place.hpp"           // in_place, in_place_t
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./all.hpp"                          // views::all
#include "./divided_up.hpp"                   // divided_up, lacked_by_last
#include "./enable_borrowed_range.hpp"        // enable_borrowed_range
#include "./iterator_t.hpp"                   // iterator_t
#include "./non_propagating_cache.hpp"        // non_propagating_cache
#include "./range_adaptor_closure.hpp"        // range_adaptor_closure
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./range_reference_t.hpp"            // range_reference_t
#include "./range_rvalue_reference_t.hpp"     // range_rvalue_reference_t
#include "./range_value_t.hpp"                // range_value_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./subrange.hpp"                     // subrange
#include "./take_view.hpp"                    // views::take
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace ranges
{

// chunk_view
//   class: the parts of so many elements each of a View, the last one may have
// fewer: here of one that is read once.
template<typename View,
         bool     IsForward = re_std::internal::is_forward_range<View>::value>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class chunk_view
    : public view_interface<chunk_view<View, IsForward> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_input_range<View>::value,
        "re_std::ranges::chunk_view: the view is one that is read");

    class outer_iterator;
    class inner_iterator;
    class part;

public:
    /**
     * @brief Makes one of a view and a number.
     *
     * @param[in] _base   the view.
     * @param[in] _count  how many elements a part has; more than 0.
     */
    RE_STD_CONSTEXPR explicit
    chunk_view(
        View                     _base,
        range_difference_t<View> _count
    )
        : m_base(re_std::move(_base)),
          m_count(_count),
          m_left(0),
          m_current()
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
     * @brief Gives an iterator to the first part.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    outer_iterator
    begin()
    {
        m_current.emplace(ranges::begin(m_base));
        m_left = m_count;

        return outer_iterator(*this);
    }

    /**
     * @brief Gives the end.
     *
     * @return what is reached there.
     */
    RE_STD_CONSTEXPR
    default_sentinel_t
    end() const RE_STD_NOEXCEPT
    {
        return default_sentinel_t();
    }

    /**
     * @brief Says how many there are.
     *
     * @return how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<Base> >::type
    size()
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(ranges::size(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says how many there are, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Base> >::type
    size() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(ranges::size(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says about how many there are.
     *
     * @return about how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<Base> >::type
    reserve_hint()
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(
                    ranges::reserve_hint(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says about how many there are, of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Base> >::type
    reserve_hint() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(
                    ranges::reserve_hint(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

private:
    // current_cache
    //   type: room for the iterator over the elements.
    typedef re_std::internal::non_propagating_cache<
        iterator_t<View> > current_cache;

    /**
     * @brief Says how many elements are left of the part.
     *
     * @return how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    range_difference_t<View>
    left() const
    {
        return ( ((ranges::end(m_base) - *m_current) < m_left)
                 ? static_cast<range_difference_t<View> >(
                       ranges::end(m_base) - *m_current)
                 : m_left );
    }

    View                     m_base;
    range_difference_t<View> m_count;
    range_difference_t<View> m_left;
    current_cache            m_current;
};

// chunk_view::outer_iterator
//   class: goes from part to part, once: not to be copied.
template<typename View,
         bool     IsForward>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class chunk_view<View, IsForward>::outer_iterator
    : public re_std::internal::category_member<
          false,
          re_std::internal::input_category>
{

    friend chunk_view;

public:
    // iterator_concept, value_type, difference_type, reference, pointer
    //   type: it goes on once; a part, and the distance's between two.
    typedef re_std::internal::std_input_tag iterator_concept;
    typedef part                     value_type;
    typedef range_difference_t<View> difference_type;
    typedef part                     reference;
    typedef void                     pointer;

    // one that is copied would go on for both
    outer_iterator(const outer_iterator&) = delete;
    outer_iterator(outer_iterator&&)      = default;

    outer_iterator& operator=(const outer_iterator&) = delete;
    outer_iterator& operator=(outer_iterator&&)      = default;

    /**
     * @brief Gives the part.
     *
     * @return a range of its elements.
     */
    RE_STD_CONSTEXPR
    value_type
    operator*() const
    {
        return value_type(*m_parent);
    }

    /**
     * @brief Goes to the next part.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    outer_iterator&
    operator++()
    {
        ranges::advance(*m_parent->m_current,
                        m_parent->m_left,
                        ranges::end(m_parent->m_base));
        m_parent->m_left = m_parent->m_count;

        return *this;
    }

    /**
     * @brief Goes to the next part.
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
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if it is.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const outer_iterator& _a,
        const default_sentinel_t&
    )
    {
        return _a.is_at_end();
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
        const outer_iterator&     _b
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
        const outer_iterator&     _a,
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
        const outer_iterator&     _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says how many parts are left.
     *
     * @param[in] _b  the iterator.
     * @return how many.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const default_sentinel_t&,
        const outer_iterator& _b
    )
    {
        return _b.left();
    }

    /**
     * @brief Says how many parts are left, as a number less than 0.
     *
     * @param[in] _a  the iterator.
     * @return how many, less than 0.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const outer_iterator& _a,
        const default_sentinel_t&
    )
    {
        return -_a.left();
    }

private:
    /**
     * @brief Makes one of the view.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    outer_iterator(
        chunk_view& _parent
    )
        : m_parent(re_std::addressof(_parent))
    {}

    /**
     * @brief Says whether no part is left.
     *
     * @return true if none is.
     */
    RE_STD_CONSTEXPR
    bool
    is_at_end() const
    {
        return ( (static_cast<bool>(*m_parent->m_current ==
                                    ranges::end(m_parent->m_base))) &&
                 (m_parent->m_left != 0) );
    }

    /**
     * @brief Says how many parts are left.
     *
     * @return how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    difference_type
    left() const
    {
        const difference_type all = static_cast<difference_type>(
            ranges::end(m_parent->m_base) - *m_parent->m_current);

        if (all < m_parent->m_left)
        {
            return static_cast<difference_type>(all != 0);
        }

        return static_cast<difference_type>(
            1 + re_std::internal::divided_up<difference_type>(
                    static_cast<difference_type>(all - m_parent->m_left),
                    m_parent->m_count));
    }

    chunk_view* m_parent;
};

// chunk_view::part
//   class: the next elements, so many of them.
template<typename View,
         bool     IsForward>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class chunk_view<View, IsForward>::part
    : public view_interface<
          typename chunk_view<View, IsForward>::part>
{
    friend class outer_iterator;

    friend chunk_view;

public:
    /**
     * @brief Gives an iterator to its first element.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    inner_iterator
    begin() const RE_STD_NOEXCEPT
    {
        return inner_iterator(*m_parent);
    }

    /**
     * @brief Gives its end.
     *
     * @return what is reached there.
     */
    RE_STD_CONSTEXPR
    default_sentinel_t
    end() const RE_STD_NOEXCEPT
    {
        return default_sentinel_t();
    }

    /**
     * @brief Says how many elements are left of it.
     *
     * @return how many.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Held> >::type
    size() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Held> >::type>(
            m_parent->left());
    }

    /**
     * @brief Says about how many elements it has.
     *
     * @return about how many.
     */
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<View> >::type
    reserve_hint() const RE_STD_NOEXCEPT
    {
        return static_cast<
            typename make_unsigned<range_difference_t<View> >::type>(
            hint(integral_constant<
                     bool,
                     re_std::internal::is_sized_sentinel_for<
                         sentinel_t<View>,
                         iterator_t<View> >::value>()));
    }

private:
    /**
     * @brief Makes one of the view.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    part(
        chunk_view& _parent
    )
        : m_parent(re_std::addressof(_parent))
    {}

    /**
     * @brief Asks how many are left.
     *
     * @return how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    range_difference_t<View>
    hint(
        true_type
    ) const
    {
        return m_parent->left();
    }

    /**
     * @brief Gives as many as a part has.
     *
     * @return how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    range_difference_t<View>
    hint(
        false_type
    ) const
    {
        return m_parent->m_left;
    }

    chunk_view* m_parent;
};

// chunk_view::inner_iterator
//   class: goes from element to element of a part, once: not to be copied.
template<typename View,
         bool     IsForward>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class chunk_view<View, IsForward>::inner_iterator
    : public re_std::internal::category_member<
          false,
          re_std::internal::input_category>
{
    friend class part;

    friend chunk_view;

public:
    // iterator_concept, value_type, difference_type, reference, pointer
    //   type: it goes on once; the elements', and the distance's between two.
    typedef re_std::internal::std_input_tag iterator_concept;
    typedef range_value_t<View>      value_type;
    typedef range_difference_t<View> difference_type;
    typedef range_reference_t<View>  reference;
    typedef void                     pointer;

    // one that is copied would go on for both
    inner_iterator(const inner_iterator&) = delete;
    inner_iterator(inner_iterator&&)      = default;

    inner_iterator& operator=(const inner_iterator&) = delete;
    inner_iterator& operator=(inner_iterator&&)      = default;

    /**
     * @brief Gives the iterator of the view.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const iterator_t<View>&
    base() const&
    {
        return *m_parent->m_current;
    }

    /**
     * @brief Gives the element.
     *
     * @return what the view's iterator gives.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return **m_parent->m_current;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    inner_iterator&
    operator++()
    {
        ++*m_parent->m_current;

        if (*m_parent->m_current == ranges::end(m_parent->m_base))
        {
            m_parent->m_left = 0;
        }
        else
        {
            --m_parent->m_left;
        }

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
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if it is at the end of the part.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const inner_iterator& _a,
        const default_sentinel_t&
    )
    {
        return (_a.m_parent->m_left == 0);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if it is at the end of the part.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const default_sentinel_t& _a,
        const inner_iterator&     _b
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
        const inner_iterator&     _a,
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
        const inner_iterator&     _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says how many elements are left.
     *
     * @param[in] _b  the iterator.
     * @return how many.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const default_sentinel_t&,
        const inner_iterator& _b
    )
    {
        return _b.m_parent->left();
    }

    /**
     * @brief Says how many elements are left, as a number less than 0.
     *
     * @param[in] _a  the iterator.
     * @return how many, less than 0.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const inner_iterator& _a,
        const default_sentinel_t&
    )
    {
        return -_a.m_parent->left();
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
        const inner_iterator& _at
    ) noexcept(
        noexcept(ranges::iter_move(
            re_std::declval<const iterator_t<View>&>())))
    {
        return ranges::iter_move(*_at.m_parent->m_current);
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
        const inner_iterator& _a,
        const inner_iterator& _b
    ) noexcept(
        noexcept(ranges::iter_swap(
            re_std::declval<const Held&>(),
            re_std::declval<const Held&>())))
    {
        ranges::iter_swap(*_a.m_parent->m_current,
                          *_b.m_parent->m_current);

        return;
    }

private:
    /**
     * @brief Makes one of the view.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    inner_iterator(
        chunk_view& _parent
    ) RE_STD_NOEXCEPT
        : m_parent(re_std::addressof(_parent))
    {}

    chunk_view* m_parent;
};

// chunk_view<View, true>
//   class: the same of one that is gone through more than once: each part is a
// view.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class chunk_view<View, true>
    : public view_interface<chunk_view<View, true> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    template<bool IsConst>
    class iterator;

public:
    /**
     * @brief Makes one of a view and a number.
     *
     * @param[in] _base   the view.
     * @param[in] _count  how many elements a part has; more than 0.
     */
    RE_STD_CONSTEXPR explicit
    chunk_view(
        View                     _base,
        range_difference_t<View> _count
    )
        : m_base(re_std::move(_base)),
          m_count(_count)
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
     * @brief Gives an iterator to the first part.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_simple_view<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    begin()
    {
        return iterator<false>(*this, ranges::begin(m_base));
    }

    /**
     * @brief Gives an iterator to the first part, of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_forward_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    begin() const
    {
        return iterator<true>(*this, ranges::begin(m_base));
    }

    /**
     * @brief Gives the end, as an iterator that knows how much the last one
     *        lacks.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (re_std::internal::stepped_end_way<Base>::value == 2) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        return iterator<false>(
            *this,
            ranges::end(m_base),
            re_std::internal::lacked_by_last<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(ranges::size(m_base)),
                m_count));
    }

    /**
     * @brief Gives the end, as an iterator, where none goes back from it.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (re_std::internal::stepped_end_way<Base>::value == 1) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        return iterator<false>(*this, ranges::end(m_base));
    }

    /**
     * @brief Gives the end, where there is no iterator for it.
     *
     * @return what is reached there.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (re_std::internal::stepped_end_way<Base>::value == 0) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    default_sentinel_t
    end()
    {
        return default_sentinel_t();
    }

    /**
     * @brief Gives the end of a const one, as an iterator that knows how much
     *        the last one lacks.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Base>::value) &&
                   (re_std::internal::stepped_end_way<Base>::value == 2) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    end() const
    {
        return iterator<true>(
            *this,
            ranges::end(m_base),
            re_std::internal::lacked_by_last<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(ranges::size(m_base)),
                m_count));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where none goes back
     *        from it.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Base>::value) &&
                   (re_std::internal::stepped_end_way<Base>::value == 1) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    end() const
    {
        return iterator<true>(*this, ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one, where there is no iterator for it.
     *
     * @return what is reached there.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Base>::value) &&
                   (re_std::internal::stepped_end_way<Base>::value == 0) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    default_sentinel_t
    end() const
    {
        return default_sentinel_t();
    }

    /**
     * @brief Says how many there are.
     *
     * @return how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<Base> >::type
    size()
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(ranges::size(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says how many there are, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Base> >::type
    size() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(ranges::size(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says about how many there are.
     *
     * @return about how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<Base> >::type
    reserve_hint()
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(
                    ranges::reserve_hint(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says about how many there are, of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Base> >::type
    reserve_hint() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            re_std::internal::divided_up<range_difference_t<Base> >(
                static_cast<range_difference_t<Base> >(
                    ranges::reserve_hint(m_base)),
                static_cast<range_difference_t<Base> >(m_count)));
    }

private:
    View                     m_base;
    range_difference_t<View> m_count;
};

// chunk_view::iterator
//   class: goes from part to part: it has where one begins, and the end of all.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
template<bool IsConst>
class chunk_view<View, true>::iterator
    : public re_std::internal::category_member<
          true,
          re_std::internal::input_category>
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    // Parent
    //   type: the view, const or not.
    typedef re_std::internal::maybe_const<IsConst, chunk_view> Parent;

    template<bool>
    friend class iterator;

    friend chunk_view;

public:
    // iterator_concept
    //   type: how it goes: as the view's.
    typedef typename re_std::internal::traversal_tag<Base>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef typename re_std::internal::take_made<
        subrange<iterator_t<Base>, sentinel_t<Base> > >::type
        value_type;
    typedef range_difference_t<Base> difference_type;
    typedef typename re_std::internal::take_made<
        subrange<iterator_t<Base>, sentinel_t<Base> > >::type
        reference;
    typedef void pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() noexcept(
        ( (is_nothrow_default_constructible<
            iterator_t<Base> >::value) &&
          (is_nothrow_default_constructible<
            sentinel_t<Base> >::value) ))
        : m_current(),
          m_end(),
          m_count(0),
          m_lacks(0)
    {}

    /**
     * @brief Makes one of a const view of one of the view.
     *
     * @param[in] _other  the other one.
     */
    template<bool WasConst,
             typename enable_if<
                 ( (IsConst)                                &&
                   (!WasConst)                              &&
                   (is_convertible<iterator_t<View>,
                                iterator_t<Base> >::value)  &&
                   (is_convertible<sentinel_t<View>,
                                sentinel_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_current(re_std::move(_other.m_current)),
          m_end(re_std::move(_other.m_end)),
          m_count(_other.m_count),
          m_lacks(_other.m_lacks)
    {}

    /**
     * @brief Gives where the part begins.
     *
     * @return an iterator of the view.
     */
    RE_STD_CONSTEXPR
    iterator_t<Base>
    base() const
    {
        return m_current;
    }

    /**
     * @brief Gives the part.
     *
     * @return a view of its elements.
     */
    RE_STD_CONSTEXPR
    value_type
    operator*() const
    {
        return views::take(
            subrange<iterator_t<Base>, sentinel_t<Base> >(m_current, m_end),
            m_count);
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
        m_lacks = ranges::advance(m_current, m_count, m_end);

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
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_bidirectional_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        ranges::advance(m_current,
                        static_cast<difference_type>(m_lacks - m_count));
        m_lacks = 0;

        return *this;
    }

    /**
     * @brief Goes back to the part before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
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
     * @brief Goes on by some elements.
     *
     * @param[in] _count  how many; back, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator+=(
        difference_type _count
    )
    {
        if (_count > 0)
        {
            ranges::advance(m_current,
                            static_cast<difference_type>(m_count *
                                                         (_count - 1)));
            m_lacks = ranges::advance(m_current, m_count, m_end);
        }
        else if (_count < 0)
        {
            ranges::advance(m_current,
                            static_cast<difference_type>((m_count * _count) +
                                                         m_lacks));
            m_lacks = 0;
        }

        return *this;
    }

    /**
     * @brief Goes back by some elements.
     *
     * @param[in] _count  how many; on, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator-=(
        difference_type _count
    )
    {
        *this += -_count;

        return *this;
    }

    /**
     * @brief Gives an element by its distance.
     *
     * @param[in] _count  the distance.
     * @return what the iterator there gives.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    reference
    operator[](
        difference_type _count
    ) const
    {
        return *(*this + _count);
    }

    /**
     * @brief Gives an iterator some elements on.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    iterator
    operator+(
        iterator        _at,
        difference_type _count
    )
    {
        _at += _count;

        return _at;
    }

    /**
     * @brief Gives an iterator some elements on.
     *
     * @param[in] _count  how many elements.
     * @param[in] _at     the iterator.
     * @return that one.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    iterator
    operator+(
        difference_type _count,
        iterator        _at
    )
    {
        _at += _count;

        return _at;
    }

    /**
     * @brief Gives an iterator some elements earlier.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    iterator
    operator-(
        iterator        _at,
        difference_type _count
    )
    {
        _at -= _count;

        return _at;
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
        return static_cast<bool>(_a.m_current == _a.m_end);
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

    /**
     * @brief Says whether an iterator comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator<(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_current < _b.m_current);
    }

    /**
     * @brief Says whether an iterator comes after another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator>(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_b < _a);
    }

    /**
     * @brief Says whether an iterator does not come after another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does not.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator<=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_b < _a);
    }

    /**
     * @brief Says whether an iterator does not come before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does not.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator>=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_a < _b);
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two iterators.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return their order.
     */
    template<typename Held = Base,
             typename enable_if<
                 ( (re_std::internal::is_random_access_range<Held>::value) &&
                   (three_way_comparable<iterator_t<Held> >) ),
                 int>::type = 0>
    friend constexpr
    auto
    operator<=>(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_current <=> _b.m_current);
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says how far two iterators are apart.
     *
     * @param[in] _a  the one that is reached.
     * @param[in] _b  the one that is begun at.
     * @return how many elements.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     iterator_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const iterator& _b
    )
    {
        return static_cast<difference_type>(
            ((_a.m_current - _b.m_current) + _a.m_lacks - _b.m_lacks) /
            _a.m_count);
    }

    /**
     * @brief Says how many are left.
     *
     * @param[in] _b  the iterator.
     * @return how many.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const default_sentinel_t&,
        const iterator& _b
    )
    {
        return re_std::internal::divided_up<difference_type>(
            static_cast<difference_type>(_b.m_end - _b.m_current),
            _b.m_count);
    }

    /**
     * @brief Says how many are left, as a number less than 0.
     *
     * @param[in] _a  the iterator.
     * @return how many, less than 0.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const default_sentinel_t&
    )
    {
        return -(default_sentinel_t() - _a);
    }

private:
    /**
     * @brief Makes one of a view and where a part begins.
     *
     * @param[in] _parent   the view.
     * @param[in] _current  where.
     * @param[in] _lacks    how many elements the part before it lacks.
     */
    RE_STD_CONSTEXPR
    iterator(
        Parent&                  _parent,
        iterator_t<Base>         _current,
        range_difference_t<Base> _lacks = 0
    )
        : m_current(re_std::move(_current)),
          m_end(ranges::end(_parent.m_base)),
          m_count(_parent.m_count),
          m_lacks(_lacks)
    {}

    iterator_t<Base>         m_current;
    sentinel_t<Base>         m_end;
    range_difference_t<Base> m_count;
    range_difference_t<Base> m_lacks;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
chunk_view(
    Range&&,
    range_difference_t<Range>
) -> chunk_view<views::all_t<Range> >;

#endif

}  // ranges

using ranges::chunk_view;

// enable_borrowed_range<chunk_view<View, true> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::chunk_view<View, true> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // chunk_fn
    //   struct: views::chunk.
    struct chunk_fn
    {
        /**
         * @brief Makes a view of the parts of a range, of so many elements
         *        each.
         *
         * @param[in] _range  the range, forwarded.
         * @param[in] _count  how many elements a part has; more than 0.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_input_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::chunk_view<ranges::views::all_t<Range> >
        operator()(
            Range&&                           _range,
            ranges::range_difference_t<Range> _count
        ) const
        {
            return ranges::chunk_view<ranges::views::all_t<Range> >(
                ranges::views::all(re_std::forward<Range>(_range)),
                _count);
        }

        /**
         * @brief Keeps the number, for a range that comes after a |.
         *
         * @param[in] _count  how many elements a part has; more than 0.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<chunk_fn, Given>
        operator()(
            Given&& _count
        ) const
        {
            return adaptor_bound_to<chunk_fn, Given>(
                in_place,
                re_std::forward<Given>(_count));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // chunk
    //   object: makes a view of the parts of a range, of so many elements each.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::chunk_fn chunk{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CHUNK_VIEW_HPP
