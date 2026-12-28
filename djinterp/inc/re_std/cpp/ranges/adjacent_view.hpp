/*******************************************************************************
* djinterp [re_std]                                            adjacent_view.hpp
*
* adjacent_view, and views::adjacent and pairwise:
*   Each so many elements of a range that are beside one another, as a tuple of
* them: 1 2, 2 3 and 3 4 of 1 2 3 4 (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::adjacent_view,
* re_std::views::adjacent and re_std::views::pairwise, part of re_std's
* <ranges>; it needs C++11 or later:
*
*     for (auto two : numbers | re_std::views::pairwise) { ... }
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
* path:      /inc/re_std/cpp/ranges/adjacent_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ADJACENT_VIEW_HPP
#define RE_STD_RANGES_ADJACENT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../array/array.hpp"                // array
#include "../array/array_get.hpp"            // get
#include "../array/array_tuple_size.hpp"     // tuple_size
#include "../concepts/concept_traits.hpp"    // compares_equal, is_copyable
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/iterator_checks.hpp"   // is_sentinel_for and its kin
#include "../iterator/range_operations.hpp"  // ranges::advance, next
#include "../tuple/tuple.hpp"                // tuple
#include "../tuple/tuple_common_reference.hpp"  // common_reference of two
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/forward.hpp"            // forward
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../utility/move.hpp"               // move
#include "./all.hpp"                         // views::all
#include "./empty_view.hpp"                  // empty_view
#include "./enable_borrowed_range.hpp"       // enable_borrowed_range
#include "./iterator_t.hpp"                  // iterator_t
#include "./many_ranges.hpp"                 // made_of_parts
#include "./range_adaptor_closure.hpp"       // range_adaptor_closure
#include "./range_checks.hpp"                // is_range and its kin
#include "./range_difference_t.hpp"          // range_difference_t
#include "./range_reference_t.hpp"           // range_reference_t
#include "./range_rvalue_reference_t.hpp"    // range_rvalue_reference_t
#include "./range_size_t.hpp"                // range_size_t
#include "./range_value_t.hpp"               // range_value_t
#include "./ranges_access.hpp"               // ranges::begin, end, size
#include "./sentinel_t.hpp"                  // sentinel_t
#include "./view_interface.hpp"              // view_interface
#include "./view_iterator_tags.hpp"          // the tags of a view's iterators
#include "./zip_view.hpp"                    // zip_access

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace internal
{

    // repeated_tuple
    //   trait: a tuple that has a Type as often as there are Numbers.
    template<typename Type,
             typename Numbers>
    struct repeated_tuple;

    // repeated_tuple<Type, index_sequence<Numbers...>>
    //   trait: made by a type that does not look at the number.
    template<typename       Type,
             std::size_t... Numbers>
    struct repeated_tuple<Type, index_sequence<Numbers...> >
    {
        // each
        //   type: the Type, whatever the number.
        template<std::size_t>
        struct each
        {
            // type
            //   type: that.
            typedef Type type;
        };

        // type
        //   type: the tuple.
        typedef tuple<typename each<Numbers>::type...> type;
    };

    // is_called_nothrow<Function, array<Iter, Count>>
    //   trait: asks of as many of one kind.
    template<typename    Function,
             typename    Iter,
             std::size_t Count>
    struct is_called_nothrow<Function, array<Iter, Count> >
        : is_called_nothrow<
              Function,
              typename repeated_tuple<Iter,
                                      make_index_sequence<Count> >::type>
    {};

}  // internal

namespace ranges
{

// adjacent_view
//   class: each Count elements of a View that are beside one another, as a
// tuple.
template<typename    View,
         std::size_t Count>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)           &&
              (re_std::internal::is_forward_range<View>::value)  &&
              (Count > 0))
#endif
class adjacent_view
    : public view_interface<adjacent_view<View, Count> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert( ( (Count > 0) &&
                     (re_std::internal::is_forward_range<View>::value) ),
        "re_std::ranges::adjacent_view: the view is gone through more than "
        "once, and one element at least is given");

    template<bool IsConst>
    class iterator;

    template<bool IsConst>
    class sentinel;

    // from_end
    //   struct: a tag: the iterators are those of the last elements.
    struct from_end
    {};

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    adjacent_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    adjacent_view(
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
     * @brief Gives an iterator to the first elements.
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
        return iterator<false>(ranges::begin(m_base), ranges::end(m_base));
    }

    /**
     * @brief Gives an iterator to the first elements, of a const one.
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
        return iterator<true>(ranges::begin(m_base), ranges::end(m_base));
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        return iterator<false>(from_end(),
                            ranges::begin(m_base),
                            ranges::end(m_base));
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (!re_std::internal::is_common_range<Base>::value) ),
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
                 ( (re_std::internal::is_range<Base>::value) &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    end() const
    {
        return iterator<true>(from_end(),
                            ranges::begin(m_base),
                            ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one, where the view has no iterator for
     *        it.
     *
     * @return a sentinel.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_range<Base>::value) &&
                   (!re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel<is_const<Base>::value>
    end() const
    {
        return sentinel<true>(ranges::end(m_base));
    }

    /**
     * @brief Says how many elements there are: less by Count - 1 than the view
     *        has.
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
        typedef range_size_t<Base> number;

        const number all = static_cast<number>(ranges::size(m_base));

        return ( ( (Count - 1) < static_cast<std::size_t>(all) )
                 ? static_cast<number>(all - static_cast<number>(Count - 1))
                 : static_cast<number>(0) );
    }

    /**
     * @brief Says how many elements there are: less by Count - 1 than the view
     *        has, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_size_t<Base>
    size() const
    {
        typedef range_size_t<Base> number;

        const number all = static_cast<number>(ranges::size(m_base));

        return ( ( (Count - 1) < static_cast<std::size_t>(all) )
                 ? static_cast<number>(all - static_cast<number>(Count - 1))
                 : static_cast<number>(0) );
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
        typedef typename re_std::internal::range_hint_t<Base> number;

        const number all = static_cast<number>(ranges::reserve_hint(m_base));

        return ( ( (Count - 1) < static_cast<std::size_t>(all) )
                 ? static_cast<number>(all - static_cast<number>(Count - 1))
                 : static_cast<number>(0) );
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
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::range_hint_t<Base>
    reserve_hint() const
    {
        typedef typename re_std::internal::range_hint_t<Base> number;

        const number all = static_cast<number>(ranges::reserve_hint(m_base));

        return ( ( (Count - 1) < static_cast<std::size_t>(all) )
                 ? static_cast<number>(all - static_cast<number>(Count - 1))
                 : static_cast<number>(0) );
    }

private:
    View m_base;
};

// adjacent_view::iterator
//   class: an iterator of the view.
template<typename    View,
         std::size_t Count>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)           &&
              (re_std::internal::is_forward_range<View>::value)  &&
              (Count > 0))
#endif
template<bool IsConst>
class adjacent_view<View, Count>::iterator
    : public re_std::internal::category_member<
          true,
          re_std::internal::input_category>
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    // numbers
    //   type: those of the elements.
    typedef make_index_sequence<Count> numbers;

    friend struct re_std::internal::zip_access;

    template<bool>
    friend class iterator;

    friend adjacent_view;

    template<bool>
    friend class sentinel;

public:
    // iterator_concept
    //   type: how it goes: as the view's.
    typedef typename re_std::internal::traversal_tag<Base>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef typename re_std::internal::repeated_tuple<
        range_value_t<Base>,
        numbers>::type
        value_type;
    typedef range_difference_t<Base> difference_type;
    typedef typename re_std::internal::repeated_tuple<
        range_reference_t<Base>,
        numbers>::type
        reference;
    typedef void pointer;

    // iterators
    //   type: those of the elements, one after the other.
    typedef array<iterator_t<Base>, Count> iterators;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() noexcept(
        is_nothrow_default_constructible<
            iterator_t<Base> >::value)
        : m_current()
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
    RE_STD_CONSTEXPR_CPP14
    iterator(
        iterator<WasConst> _other
    )
        : m_current()
    {
        for (std::size_t i = 0; i < Count; ++i)
        {
            m_current[i] = re_std::move(_other.m_current[i]);
        }
    }

    /**
     * @brief Gives the elements.
     *
     * @return a tuple of them.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return re_std::internal::made_of_parts<reference>(
            re_std::internal::gives_element(), m_current, numbers());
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
        for (std::size_t i = 0; i < Count; ++i)
        {
            ++m_current[i];
        }

        return *this;
    }

    /**
     * @brief Goes to the next element.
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
        for (std::size_t i = 0; i < Count; ++i)
        {
            --m_current[i];
        }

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
        for (std::size_t i = 0; i < Count; ++i)
        {
            m_current[i] += _count;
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
        for (std::size_t i = 0; i < Count; ++i)
        {
            m_current[i] -= _count;
        }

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
        return re_std::internal::made_of_parts<reference>(
            re_std::internal::gives_element_at<difference_type>{ _count },
            m_current,
            numbers());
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
        return static_cast<bool>(_a.last() == _b.last());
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
        return static_cast<bool>(_a.last() < _b.last());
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
        return (_a.last() <=> _b.last());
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
        return _a.last() - _b.last();
    }

    /**
     * @brief Gives the elements, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return a tuple of what the view's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    typename re_std::internal::repeated_tuple<
        range_rvalue_reference_t<Base>,
        numbers>::type
    iter_move(
        const iterator& _at
    ) noexcept(
        ( (re_std::internal::is_moved_nothrow<
               iterator_t<Base> >::value) &&
          (is_nothrow_move_constructible<
               range_rvalue_reference_t<Base> >::value) ))
    {
        typedef typename re_std::internal::repeated_tuple<
            range_rvalue_reference_t<Base>,
            numbers>::type given;

        return re_std::internal::made_of_parts<given>(
            re_std::internal::gives_to_move(),
            _at.m_current,
            numbers());
    }

    /**
     * @brief Exchanges what two iterators are at, one after the other.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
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
    ) noexcept(re_std::internal::is_swapped_nothrow<Held>::value)
    {
        for (std::size_t i = 0; i < Count; ++i)
        {
            ranges::iter_swap(_a.m_current[i], _b.m_current[i]);
        }

        return;
    }

private:
    /**
     * @brief Makes one of the first elements.
     *
     * @param[in] _first  the first of them.
     * @param[in] _last   the end of the view.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator(
        iterator_t<Base> _first,
        sentinel_t<Base> _last
    )
        : m_current()
    {
        m_current[0] = _first;

        for (std::size_t i = 1; i < Count; ++i)
        {
            ranges::advance(_first, 1, _last);
            m_current[i] = _first;
        }
    }

    /**
     * @brief Makes one of the last elements.
     *
     * @param[in] _first  the begin of the view.
     * @param[in] _last   the end of it.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator(
        from_end,
        iterator_t<Base> _first,
        iterator_t<Base> _last
    )
        : m_current()
    {
        to_end(re_std::move(_first),
               re_std::move(_last),
               re_std::internal::is_bidirectional_range<Base>());
    }

    /**
     * @brief Goes back from the end, for each but the last.
     *
     * @param[in] _first  the begin of the view.
     * @param[in] _last   the end of it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    to_end(
        iterator_t<Base> _first,
        iterator_t<Base> _last,
        true_type
    )
    {
        for (std::size_t i = Count; i > 0; --i)
        {
            m_current[i - 1] = _last;
            ranges::advance(_last, -1, _first);
        }

        return;
    }

    /**
     * @brief Has all at the end, where there is no way back.
     *
     * @param[in] _last  the end of the view.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    to_end(
        const iterator_t<Base>&,
        const iterator_t<Base>& _last,
        false_type
    )
    {
        for (std::size_t i = 0; i < Count; ++i)
        {
            m_current[i] = _last;
        }

        return;
    }

    /**
     * @brief Gives the iterator of the last element, by which two are compared.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const iterator_t<Base>&
    last() const RE_STD_NOEXCEPT
    {
        return m_current[Count - 1];
    }

    iterators m_current;
};

// adjacent_view::sentinel
//   class: the end of the view, where that is no iterator.
template<typename    View,
         std::size_t Count>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)           &&
              (re_std::internal::is_forward_range<View>::value)  &&
              (Count > 0))
#endif
template<bool IsConst>
class adjacent_view<View, Count>::sentinel
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class sentinel;

    friend adjacent_view;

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
        return _b.is_at(_a);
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
        return _a.from(_b);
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

    /**
     * @brief Says whether the last element of an iterator is at the end.
     *
     * @param[in] _at  the iterator.
     * @return true if it is.
     */
    template<bool OtherConst>
    RE_STD_CONSTEXPR
    bool
    is_at(
        const iterator<OtherConst>& _at
    ) const
    {
        return static_cast<bool>(_at.last() == m_end);
    }

    /**
     * @brief Says how far it is from there to the end.
     *
     * @param[in] _at  the iterator.
     * @return how many elements.
     */
    template<bool OtherConst>
    RE_STD_CONSTEXPR
    range_difference_t<
        re_std::internal::maybe_const<OtherConst, View> >
    from(
        const iterator<OtherConst>& _at
    ) const
    {
        return (m_end - _at.last());
    }

    sentinel_t<Base> m_end;
};

}  // ranges

using ranges::adjacent_view;

// enable_borrowed_range<adjacent_view<View, Count> >
//   trait: as the view's own that it is made of.
template<typename    View,
         std::size_t Count>
struct enable_borrowed_range<ranges::adjacent_view<View, Count> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // adjacent_fn
    //   struct: views::adjacent of Count elements.
    template<std::size_t Count>
    struct adjacent_fn
        : ranges::range_adaptor_closure<adjacent_fn<Count> >
    {
        /**
         * @brief Makes a view of each Count elements of a range that are beside
         *        one another.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_forward_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::adjacent_view<ranges::views::all_t<Range>, Count>
        operator()(
            Range&& _range
        ) const
        {
            return ranges::adjacent_view<ranges::views::all_t<Range>, Count>(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

    // adjacent_fn<0>
    //   struct: that of none.
    template<>
    struct adjacent_fn<0>
        : ranges::range_adaptor_closure<adjacent_fn<0> >
    {
        /**
         * @brief Makes a view of nothing.
         *
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_forward_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::empty_view<tuple<> >
        operator()(
            Range&&
        ) const
        {
            return ranges::empty_view<tuple<> >();
        }
    };

}  // internal

namespace ranges
{

namespace views
{

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // adjacent
    //   object: makes a view of each Count elements that are beside one
    // another.
    template<std::size_t Count>
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::adjacent_fn<Count> adjacent{};

#else

    /**
     * @brief Gives what makes a view of each Count elements that are beside one
     *        another: an object from C++14 on, `adjacent<2>`, and a function
     *        here, `adjacent<2>()`.
     *
     * @return what makes it.
     */
    template<std::size_t Count>
    RE_STD_CONSTEXPR_INLINE
    re_std::internal::adjacent_fn<Count>
    adjacent()
    {
        return re_std::internal::adjacent_fn<Count>();
    }

    /**
     * @brief Calls what the function without arguments gives, as the object is
     *        called from C++14 on.
     *
     * @param[in] _first   what it is called with, forwarded.
     * @param[in] _others  what it is called with besides, forwarded.
     * @return what the call gives.
     */
    template<std::size_t Count,
             typename    First,
             typename... Others>
    RE_STD_CONSTEXPR
    auto
    adjacent(
        First&&     _first,
        Others&&... _others
    )
        -> decltype(re_std::internal::adjacent_fn<Count>()(
            re_std::forward<First>(_first),
            re_std::forward<Others>(_others)...))
    {
        return re_std::internal::adjacent_fn<Count>()(
            re_std::forward<First>(_first),
            re_std::forward<Others>(_others)...);
    }

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // pairwise
    //   object: the same of two.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::adjacent_fn<2> pairwise{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ADJACENT_VIEW_HPP
