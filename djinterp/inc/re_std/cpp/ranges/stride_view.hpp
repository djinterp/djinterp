/*******************************************************************************
* djinterp [re_std]                                              stride_view.hpp
*
* stride_view, and views::stride:
*   The first element of a range, and each that is so many after the one before:
* the even numbers of all (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::stride_view and
* re_std::views::stride, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/stride_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_STRIDE_VIEW_HPP
#define RE_STD_RANGES_STRIDE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"    // compares_equal, is_copyable
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/default_sentinel.hpp"  // default_sentinel_t
#include "../iterator/iter_move.hpp"         // ranges::iter_move
#include "../iterator/iter_swap.hpp"         // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"   // is_sentinel_for and its kin
#include "../iterator/range_operations.hpp"  // ranges::advance, next
#include "../optional/in_place.hpp"          // in_place, in_place_t
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/declval.hpp"            // declval
#include "../utility/forward.hpp"            // forward
#include "../utility/move.hpp"               // move
#include "./all.hpp"                         // views::all
#include "./divided_up.hpp"                  // divided_up, lacked_by_last
#include "./enable_borrowed_range.hpp"       // enable_borrowed_range
#include "./iterator_t.hpp"                  // iterator_t
#include "./range_adaptor_closure.hpp"       // range_adaptor_closure
#include "./range_checks.hpp"                // is_range and its kin
#include "./range_difference_t.hpp"          // range_difference_t
#include "./range_reference_t.hpp"           // range_reference_t
#include "./range_rvalue_reference_t.hpp"    // range_rvalue_reference_t
#include "./range_value_t.hpp"               // range_value_t
#include "./ranges_access.hpp"               // ranges::begin, end, size
#include "./sentinel_t.hpp"                  // sentinel_t
#include "./view_interface.hpp"              // view_interface
#include "./view_iterator_tags.hpp"          // the tags of a view's iterators

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace internal
{

    // stride_category
    //   trait: the category of an iterator that goes on by some elements at
    // once: as the Base's, random access at most.
    template<typename Base>
    struct stride_category
        : category_of<ranges::iterator_t<Base> >
    {};

}  // internal

namespace ranges
{

// stride_view
//   class: the first element of a View, and each that is so many after it.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class stride_view
    : public view_interface<stride_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_input_range<View>::value,
        "re_std::ranges::stride_view: the view is one that is read");

    template<bool IsConst>
    class iterator;

public:
    /**
     * @brief Makes one of a view and a number.
     *
     * @param[in] _base    the view.
     * @param[in] _stride  how many elements on the next one is; more than 0.
     */
    RE_STD_CONSTEXPR explicit
    stride_view(
        View                     _base,
        range_difference_t<View> _stride
    )
        : m_base(re_std::move(_base)),
          m_stride(_stride)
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
     * @brief Gives the number.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR
    range_difference_t<View>
    stride() const RE_STD_NOEXCEPT
    {
        return m_stride;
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
        return iterator<false>(*this, ranges::begin(m_base));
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
                m_stride));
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
                 ( (re_std::internal::is_range<Base>::value) &&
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
                m_stride));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where none goes back
     *        from it.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_range<Base>::value) &&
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
                 ( (re_std::internal::is_range<Base>::value) &&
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
                static_cast<range_difference_t<Base> >(m_stride)));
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
                static_cast<range_difference_t<Base> >(m_stride)));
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
                static_cast<range_difference_t<Base> >(m_stride)));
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
                static_cast<range_difference_t<Base> >(m_stride)));
    }

private:
    View                     m_base;
    range_difference_t<View> m_stride;
};

// stride_view::iterator
//   class: goes on by so many elements at once.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
template<bool IsConst>
class stride_view<View>::iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<
              re_std::internal::maybe_const<IsConst, View> >::value,
          re_std::internal::stride_category<
              re_std::internal::maybe_const<IsConst, View> >>
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    // Parent
    //   type: the view, const or not.
    typedef re_std::internal::maybe_const<IsConst, stride_view> Parent;

    template<bool>
    friend class iterator;

    friend stride_view;

public:
    // iterator_concept
    //   type: how it goes: as the view's.
    typedef typename re_std::internal::traversal_tag<Base>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef range_value_t<Base> value_type;
    typedef range_difference_t<Base> difference_type;
    typedef range_reference_t<Base> reference;
    typedef void pointer;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = iterator_t<Base>,
             typename Other = sentinel_t<Base>,
             typename enable_if<
                 ( (is_default_constructible<Held>::value) &&
                   (is_default_constructible<Other>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_current(),
          m_end(),
          m_stride(0),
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
          m_stride(_other.m_stride),
          m_lacks(_other.m_lacks)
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
     * @brief Goes to the element so many after this.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        m_lacks = ranges::advance(m_current, m_stride, m_end);

        return *this;
    }

    /**
     * @brief Goes to the element so many after this.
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
     * @brief Goes to the element so many after this, of a range
     *        that is read once.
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
     * @brief Goes back to the element so many before this.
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
                        static_cast<difference_type>(m_lacks - m_stride));
        m_lacks = 0;

        return *this;
    }

    /**
     * @brief Goes back to the element so many before this.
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
                            static_cast<difference_type>(m_stride *
                                                         (_count - 1)));
            m_lacks = ranges::advance(m_current, m_stride, m_end);
        }
        else if (_count < 0)
        {
            ranges::advance(m_current,
                            static_cast<difference_type>((m_stride * _count) +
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
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::compares_equal<
                     iterator_t<Held>,
                     iterator_t<Held> >::value,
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
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::compares_equal<
                     iterator_t<Held>,
                     iterator_t<Held> >::value,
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
        return apart(static_cast<difference_type>(_a.m_current - _b.m_current),
                     _a,
                     _b,
                     re_std::internal::is_forward_range<Base>());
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
            _b.m_stride);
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
     * @brief Makes one of a view and where it is in that.
     *
     * @param[in] _parent   the view.
     * @param[in] _current  where.
     * @param[in] _lacks    how many elements the last step lacks.
     */
    RE_STD_CONSTEXPR
    iterator(
        Parent&                  _parent,
        iterator_t<Base>         _current,
        range_difference_t<Base> _lacks = 0
    )
        : m_current(re_std::move(_current)),
          m_end(ranges::end(_parent.m_base)),
          m_stride(_parent.m_stride),
          m_lacks(_lacks)
    {}

    /**
     * @brief Says how many steps are between two, by what each lacks.
     *
     * @param[in] _between  how many elements are between them.
     * @param[in] _a        the one that is reached.
     * @param[in] _b        the one that is begun at.
     * @return how many.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    difference_type
    apart(
        difference_type _between,
        const iterator& _a,
        const iterator& _b,
        true_type
    )
    {
        return static_cast<difference_type>(
            (_between + _a.m_lacks - _b.m_lacks) / _a.m_stride);
    }

    /**
     * @brief The same of a range that is read once, where none knows what it
     *        lacks.
     *
     * @param[in] _between  how many elements are between them.
     * @param[in] _a        the one that is reached.
     * @return how many.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    difference_type
    apart(
        difference_type _between,
        const iterator& _a,
        const iterator&,
        false_type
    )
    {
        return ( (_between < 0)
                 ? static_cast<difference_type>(
                       -re_std::internal::divided_up<difference_type>(
                           static_cast<
                               difference_type>(-_between), _a.m_stride))
                 : re_std::internal::divided_up<difference_type>(
                       _between, _a.m_stride) );
    }

    iterator_t<Base>         m_current;
    sentinel_t<Base>         m_end;
    range_difference_t<Base> m_stride;
    range_difference_t<Base> m_lacks;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
stride_view(
    Range&&,
    range_difference_t<Range>
) -> stride_view<views::all_t<Range> >;

#endif

}  // ranges

using ranges::stride_view;

// enable_borrowed_range<stride_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::stride_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // stride_fn
    //   struct: views::stride.
    struct stride_fn
    {
        /**
         * @brief Makes a view of the first element of a range, and each that is
         *        so many after it.
         *
         * @param[in] _range   the range, forwarded.
         * @param[in] _stride  how many elements on the next one is; more than
         *                     0.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_input_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::stride_view<ranges::views::all_t<Range> >
        operator()(
            Range&&                           _range,
            ranges::range_difference_t<Range> _stride
        ) const
        {
            return ranges::stride_view<ranges::views::all_t<Range> >(
                ranges::views::all(re_std::forward<Range>(_range)),
                _stride);
        }

        /**
         * @brief Keeps the number, for a range that comes after a |.
         *
         * @param[in] _stride  how many elements on the next one is; more than
         *                     0.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<stride_fn, Given>
        operator()(
            Given&& _stride
        ) const
        {
            return adaptor_bound_to<stride_fn, Given>(
                in_place,
                re_std::forward<Given>(_stride));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // stride
    //   object: makes a view of the first element of a range, and each that is
    // so many after it.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::stride_fn stride{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_STRIDE_VIEW_HPP
