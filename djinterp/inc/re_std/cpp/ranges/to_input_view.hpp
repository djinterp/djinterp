/*******************************************************************************
* djinterp [re_std]                                            to_input_view.hpp
*
* to_input_view, and views::to_input:
*   A range as one that is read once and has no iterator for its end: views that
* are made of it remember nothing that is only needed to go through it again
* (C++26).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::to_input_view and
* re_std::views::to_input, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/to_input_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_TO_INPUT_VIEW_HPP
#define RE_STD_RANGES_TO_INPUT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./all.hpp"                          // views::all
#include "./enable_borrowed_range.hpp"        // enable_borrowed_range
#include "./iterator_t.hpp"                   // iterator_t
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

// to_input_view
//   class: the elements of a View as those of one that is read once.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class to_input_view
    : public view_interface<to_input_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_input_range<View>::value,
        "re_std::ranges::to_input_view: the view is one that is read");

    template<bool IsConst>
    class iterator;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    to_input_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    to_input_view(
        View _base
    )
        : m_base(re_std::move(_base))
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
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_simple_view<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    begin()
    {
        return iterator<false>(ranges::begin(m_base));
    }

    /**
     * @brief Gives an iterator to the first element, of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    begin() const
    {
        return iterator<true>(ranges::begin(m_base));
    }

    /**
     * @brief Gives the end: that of the view.
     *
     * @return it.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_simple_view<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel_t<Base>
    end()
    {
        return ranges::end(m_base);
    }

    /**
     * @brief Gives the end: that of the view, of a const one.
     *
     * @return it.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel_t<Base>
    end() const
    {
        return ranges::end(m_base);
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
    View m_base;
};

// to_input_view::iterator
//   class: goes on once: not to be copied.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
template<bool IsConst>
class to_input_view<View>::iterator
    : public re_std::internal::category_member<
          false,
          re_std::internal::input_category>
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class iterator;

    friend to_input_view;

public:
    // iterator_concept, value_type, difference_type, reference, pointer
    //   type: it goes on once; the elements', and the distance's between two.
    typedef re_std::internal::std_input_tag iterator_concept;
    typedef range_value_t<Base>      value_type;
    typedef range_difference_t<Base> difference_type;
    typedef range_reference_t<Base>  reference;
    typedef void                     pointer;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = iterator_t<Base>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_current()
    {}

    // one that is copied would go on for both
    iterator(const iterator&) = delete;
    iterator(iterator&&)      = default;

    iterator& operator=(const iterator&) = delete;
    iterator& operator=(iterator&&)      = default;

    /**
     * @brief Makes one of a const view of one of the view.
     *
     * @param[in] _other  the other one.
     */
    template<bool WasConst,
             typename enable_if<
                 ( (IsConst)    &&
                   (!WasConst)  &&
                   (is_convertible<iterator_t<View>,
                                iterator_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_current(re_std::move(_other.m_current))
    {}

    /**
     * @brief Gives the iterator of the view.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const iterator_t<Base>&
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
    iterator_t<Base>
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
    reference
    operator*() const
    {
        return *m_current;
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
     * @return true if it is.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator&         _a,
        const sentinel_t<Base>& _b
    )
    {
        return static_cast<bool>(_a.m_current == _b);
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
        const sentinel_t<Base>& _a,
        const iterator&         _b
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
        const iterator&         _a,
        const sentinel_t<Base>& _b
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
        const sentinel_t<Base>& _a,
        const iterator&         _b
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
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const sentinel_t<Base>& _a,
        const iterator&         _b
    )
    {
        return (_a - _b.m_current);
    }

    /**
     * @brief Says how far it is from the end back to an iterator.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return how many elements, less than 0.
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
        const iterator&         _a,
        const sentinel_t<Base>& _b
    )
    {
        return -(_b - _a);
    }

    /**
     * @brief Gives the element, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return what the view's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    range_rvalue_reference_t<Base>
    iter_move(
        const iterator& _at
    ) noexcept(
        noexcept(ranges::iter_move(
            re_std::declval<const iterator_t<Base>&>())))
    {
        return ranges::iter_move(_at.m_current);
    }

    /**
     * @brief Exchanges two elements.
     *
     * @param[in] _a  an iterator to the one.
     * @param[in] _b  an iterator to the other.
     */
    template<typename Held = iterator_t<Base>,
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
     * @brief Makes one of where it is in the view.
     *
     * @param[in] _current  where.
     */
    RE_STD_CONSTEXPR explicit
    iterator(
        iterator_t<Base> _current
    )
        : m_current(re_std::move(_current))
    {}

    iterator_t<Base> m_current;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
to_input_view(
    Range&&
) -> to_input_view<views::all_t<Range>>;

#endif

}  // ranges

using ranges::to_input_view;

// enable_borrowed_range<to_input_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::to_input_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // to_input_made
    //   trait: what views::to_input makes of a Range: a view of it, where that
    // is read once and has no iterator for its end; a to_input_view, where not.
    template<typename Range,
             bool     IsSo = ( (!is_common_range<Range>::value) &&
                               (!is_forward_range<Range>::value) )>
    struct to_input_made
        : type_identity<ranges::to_input_view<ranges::views::all_t<Range> > >
    {};

    // to_input_made<Range, true>
    //   trait: a view of it.
    template<typename Range>
    struct to_input_made<Range, true>
        : type_identity<ranges::views::all_t<Range> >
    {};

    // to_input_fn
    //   struct: views::to_input.
    struct to_input_fn
        : ranges::range_adaptor_closure<to_input_fn>
    {
        /**
         * @brief Makes a view of a range as of one that is read once.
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
        typename to_input_made<Range>::type
        operator()(
            Range&& _range
        ) const
        {
            return typename to_input_made<Range>::type(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // to_input
    //   object: makes a view of a range as of one that is read once.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::to_input_fn to_input{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_TO_INPUT_VIEW_HPP
