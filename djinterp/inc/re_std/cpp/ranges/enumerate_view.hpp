/*******************************************************************************
* djinterp [re_std]                                           enumerate_view.hpp
*
* enumerate_view, and views::enumerate:
*   The elements of a range, each with its number, from 0 on, as a tuple of the
* two (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::enumerate_view and
* re_std::views::enumerate, part of re_std's <ranges>; it needs C++11 or later:
*
*     for (auto one : re_std::views::enumerate(words)) { ... }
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
* path:      /inc/re_std/cpp/ranges/enumerate_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ENUMERATE_VIEW_HPP
#define RE_STD_RANGES_ENUMERATE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_move.hpp"        // ranges::iter_move
#include "../iterator/iterator_checks.hpp"  // is_sentinel_for and its kin
#include "../tuple/tuple.hpp"               // tuple
#include "../tuple/tuple_common_reference.hpp"  // common_reference of two
#include "../type_traits/type_traits.hpp"   // conditional, enable_if, is_...
#include "../utility/declval.hpp"           // declval
#include "../utility/forward.hpp"           // forward
#include "../utility/move.hpp"              // move
#include "./all.hpp"                        // views::all
#include "./enable_borrowed_range.hpp"      // enable_borrowed_range
#include "./iterator_t.hpp"                 // iterator_t
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure
#include "./range_checks.hpp"               // is_range and its kin
#include "./range_difference_t.hpp"         // range_difference_t
#include "./range_reference_t.hpp"          // range_reference_t
#include "./range_rvalue_reference_t.hpp"   // range_rvalue_reference_t
#include "./range_size_t.hpp"               // range_size_t
#include "./range_value_t.hpp"              // range_value_t
#include "./ranges_access.hpp"              // ranges::begin, end, size
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./view_interface.hpp"             // view_interface
#include "./view_iterator_tags.hpp"         // the tags of a view's iterators

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/strong_ordering.hpp"  // strong_ordering
#endif


namespace re_std
{

namespace internal
{

    // gives_movable
    //   trait: whether what a Range's iterators give, and what they give to be
    // moved from, can be moved.
    template<typename Range,
             bool     IsRead = is_input_range<Range>::value>
    struct gives_movable
        : false_type
    {};

    // gives_movable<Range, true>
    //   trait: asks.
    template<typename Range>
    struct gives_movable<Range, true>
        : conjunction<
              is_move_constructible<ranges::range_reference_t<Range> >,
              is_move_constructible<
                  ranges::range_rvalue_reference_t<Range> > >
    {};

    // ends_with_number
    //   trait: whether a range has an iterator for its end, and tells its size.
    template<typename Range>
    struct ends_with_number
        : conjunction<is_forward_range<Range>,
                      is_common_range<Range>,
                      is_sized_range<Range> >
    {};

}  // internal

namespace ranges
{

// enumerate_view
//   class: the elements of a View, each with its number, as a tuple of the two.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::gives_movable<View>::value))
#endif
class enumerate_view
    : public view_interface<enumerate_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::gives_movable<View>::value,
        "re_std::ranges::enumerate_view: the view gives what can be moved");

    template<bool IsConst>
    class iterator;

    template<bool IsConst>
    class sentinel;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    enumerate_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    enumerate_view(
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
     * @brief Gives an iterator to the first element, and 0.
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
        return iterator<false>(ranges::begin(m_base), 0);
    }

    /**
     * @brief Gives an iterator to the first element, and 0, of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::gives_movable<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    begin() const
    {
        return iterator<true>(ranges::begin(m_base), 0);
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one and tells
     *        its size.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (re_std::internal::ends_with_number<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        return iterator<false>(
            ranges::end(m_base),
            static_cast<range_difference_t<Base> >(ranges::size(m_base)));
    }

    /**
     * @brief Gives the end, where there is none for it.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (!re_std::internal::ends_with_number<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel<is_const<Base>::value>
    end()
    {
        return sentinel<false>(ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the view has
     *        one.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::gives_movable<Base>::value) &&
                   (re_std::internal::ends_with_number<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    end() const
    {
        return iterator<true>(
            ranges::end(m_base),
            static_cast<range_difference_t<Base> >(ranges::size(m_base)));
    }

    /**
     * @brief Gives the end of a const one, where the view has no iterator for
     *        it.
     *
     * @return a sentinel.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::gives_movable<Base>::value) &&
                   (!re_std::internal::ends_with_number<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel<is_const<Base>::value>
    end() const
    {
        return sentinel<true>(ranges::end(m_base));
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

// enumerate_view::iterator
//   class: an iterator of the view.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::gives_movable<View>::value))
#endif
template<bool IsConst>
class enumerate_view<View>::iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<
              re_std::internal::maybe_const<IsConst, View> >::value,
          re_std::internal::input_category>
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class iterator;

    friend enumerate_view;

public:
    // iterator_concept
    //   type: how it goes: as the view's.
    typedef typename re_std::internal::traversal_tag<Base>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef tuple<range_difference_t<Base>,
                  range_value_t<Base> >
        value_type;
    typedef range_difference_t<Base> difference_type;
    typedef tuple<range_difference_t<Base>,
                  range_reference_t<Base> >
        reference;
    typedef void pointer;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = iterator_t<Base>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_current(),
          m_number(0)
    {}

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
        : m_current(re_std::move(_other.m_current)),
          m_number(_other.m_number)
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
     * @brief Gives the number.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR
    difference_type
    index() const RE_STD_NOEXCEPT
    {
        return m_number;
    }

    /**
     * @brief Gives the number and the element.
     *
     * @return a tuple of both.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return reference(m_number, *m_current);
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
        ++m_number;

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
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
    template<typename Held = Base,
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
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_bidirectional_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        --m_current;
        --m_number;

        return *this;
    }

    /**
     * @brief Goes back to the element before.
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
        m_current += _count;
        m_number  += _count;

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
        m_current -= _count;
        m_number  -= _count;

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
        return reference(m_number + _count,
                         m_current[_count]);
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
    ) RE_STD_NOEXCEPT
    {
        return (_a.m_number == _b.m_number);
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

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two iterators, by their numbers.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return their order.
     */
    friend constexpr
    strong_ordering
    operator<=>(
        const iterator& _a,
        const iterator& _b
    ) RE_STD_NOEXCEPT
    {
        return (_a.m_number <=> _b.m_number);
    }

#else

    /**
     * @brief Says whether an iterator comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator<(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_number < _b.m_number);
    }

    /**
     * @brief Says whether an iterator comes after another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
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
    friend RE_STD_CONSTEXPR
    bool
    operator>=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_a < _b);
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says how far two iterators are apart.
     *
     * @param[in] _a  the one that is reached.
     * @param[in] _b  the one that is begun at.
     * @return how many elements.
     */
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const iterator& _b
    ) RE_STD_NOEXCEPT
    {
        return _a.m_number - _b.m_number;
    }

    /**
     * @brief Gives the number and the element, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return a tuple of both, the element as the view's own iter_move gives
     *         it.
     */
    friend RE_STD_CONSTEXPR
    tuple<range_difference_t<Base>, range_rvalue_reference_t<Base> >
    iter_move(
        const iterator& _at
    ) noexcept(
        ( (noexcept(ranges::iter_move(
              re_std::declval<const iterator_t<Base>&>()))) &&
          (is_nothrow_move_constructible<
               range_rvalue_reference_t<Base> >::value) ))
    {
        return tuple<range_difference_t<Base>,
                     range_rvalue_reference_t<Base> >(
            _at.m_number,
            ranges::iter_move(_at.m_current));
    }

private:
    /**
     * @brief Makes one of where it is in the view, and the number of that.
     *
     * @param[in] _current  where.
     * @param[in] _number   the number.
     */
    RE_STD_CONSTEXPR explicit
    iterator(
        iterator_t<Base> _current,
        difference_type  _number
    )
        : m_current(re_std::move(_current)),
          m_number(_number)
    {}

    iterator_t<Base> m_current;
    difference_type  m_number;
};

// enumerate_view::sentinel
//   class: the end of the view, where that is no iterator.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::gives_movable<View>::value))
#endif
template<bool IsConst>
class enumerate_view<View>::sentinel
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class sentinel;

    friend enumerate_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = sentinel_t<Base>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_end()
    {}

    /**
     * @brief Makes one of a const view of one of the view.
     *
     * @param[in] _other  the other one.
     */
    template<bool WasConst,
             typename enable_if<
                 ( (IsConst)    &&
                   (!WasConst)  &&
                   (is_convertible<sentinel_t<View>,
                                sentinel_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel(
        sentinel<WasConst> _other
    )
        : m_end(re_std::move(_other.m_end))
    {}

    /**
     * @brief Gives the view's end.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR
    sentinel_t<Base>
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator<OtherConst>& _a,
        const sentinel&             _b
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel&             _a,
        const iterator<OtherConst>& _b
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator<OtherConst>& _a,
        const sentinel&             _b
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const sentinel&             _a,
        const iterator<OtherConst>& _b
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<
        re_std::internal::maybe_const<OtherConst, View> >
    operator-(
        const sentinel&             _a,
        const iterator<OtherConst>& _b
    )
    {
        return _a.m_end - _b.base();
    }

    /**
     * @brief Says how far it is from the end back to an iterator.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return how many elements, less than 0.
     */
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<
        re_std::internal::maybe_const<OtherConst, View> >
    operator-(
        const iterator<OtherConst>& _a,
        const sentinel&             _b
    )
    {
        return -(_b - _a);
    }

private:
    /**
     * @brief Makes one of the view's end.
     *
     * @param[in] _end  that.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        sentinel_t<Base> _end
    )
        : m_end(re_std::move(_end))
    {}

    sentinel_t<Base> m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
enumerate_view(
    Range&&
) -> enumerate_view<views::all_t<Range>>;

#endif

}  // ranges

using ranges::enumerate_view;

// enable_borrowed_range<enumerate_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::enumerate_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // enumerate_fn
    //   struct: views::enumerate.
    struct enumerate_fn
        : ranges::range_adaptor_closure<enumerate_fn>
    {
        /**
         * @brief Makes a view of the elements of a range, each with its number.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (gives_movable<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::enumerate_view<ranges::views::all_t<Range> >
        operator()(
            Range&& _range
        ) const
        {
            return ranges::enumerate_view<ranges::views::all_t<Range> >(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // enumerate
    //   object: makes a view of the elements of a range, each with its number.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::enumerate_fn enumerate{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ENUMERATE_VIEW_HPP
