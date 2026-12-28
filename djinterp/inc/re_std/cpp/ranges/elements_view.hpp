/*******************************************************************************
* djinterp [re_std]                                            elements_view.hpp
*
* elements_view, keys_view and values_view, and views::elements, keys and
* values:
*   One part of each element of a range of pairs or tuples, re_std's or std's:
* the keys of a map.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::elements_view and
* re_std::views::keys, part of re_std's <ranges>; it needs C++11 or later:
*
*     for (const re_std::string& name : phones | re_std::views::keys) { ... }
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
* path:      /inc/re_std/cpp/ranges/elements_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ELEMENTS_VIEW_HPP
#define RE_STD_RANGES_ELEMENTS_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../concepts/concept_traits.hpp"   // compares_equal, is_copyable
#include "../iterator/iterator_checks.hpp"  // is_sentinel_for and its kin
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
#include "./range_size_t.hpp"               // range_size_t
#include "./range_value_t.hpp"              // range_value_t
#include "./ranges_access.hpp"              // ranges::begin, end, size
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./tuple_parts.hpp"                // part_of, part_type
#include "./view_interface.hpp"             // view_interface
#include "./view_iterator_tags.hpp"         // the tags of a view's iterators

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace internal
{

    // part_given
    //   trait: how the part at Index of what is Given is given: as get gives
    // it, where that is a reference to an object that is there; by itself,
    // where it is a part of one that is made.
    template<typename    Given,
             std::size_t Index,
             bool        IsThere = is_reference<Given>::value>
    struct part_given
    {
        // type
        //   type: what get gives.
        typedef decltype(internal::part_of<Index>(re_std::declval<Given>()))
            type;
    };

    // part_given<Given, Index, false>
    //   trait: by itself.
    template<typename    Given,
             std::size_t Index>
    struct part_given<Given, Index, false>
    {
        // type
        //   type: the part's, neither const nor volatile.
        typedef typename remove_cv<
            typename part_type<Index, Given>::type>::type type;
    };

    // is_part_moved
    //   trait: whether the part at Index of a type can be moved.
    template<typename    Type,
             std::size_t Index>
    struct is_part_moved
        : is_move_constructible<typename part_type<Index, Type>::type>
    {};

    // has_elements
    //   trait: whether what a Range's iterators give, and the values of it,
    // have a part at Index, which is there or can be moved.
    template<typename    Range,
             std::size_t Index,
             bool        IsRead = is_input_range<Range>::value>
    struct has_elements
        : false_type
    {};

    // has_elements<Range, Index, true>
    //   trait: asks.
    template<typename    Range,
             std::size_t Index>
    struct has_elements<Range, Index, true>
        : conjunction<
              has_part<ranges::range_value_t<Range>, Index>,
              has_part<typename remove_reference<
                           ranges::range_reference_t<Range> >::type,
                       Index>,
              disjunction<
                  is_reference<ranges::range_reference_t<Range> >,
                  is_part_moved<ranges::range_reference_t<Range>, Index> > >
    {};

    // element_category
    //   trait: the category of an iterator that gives a part of what a Base's
    // gives: as that's, where it is a reference.
    template<typename    Base,
             std::size_t Index>
    struct element_category
        : category_or_input<
              ranges::iterator_t<Base>,
              typename part_given<ranges::range_reference_t<Base>,
                                  Index>::type>
    {};

}  // internal

namespace ranges
{

// elements_view
//   class: the parts at Index of the elements of a View: the keys of a map, at
// 0.
template<typename    View,
         std::size_t Index>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::has_elements<View, Index>::value))
#endif
class elements_view
    : public view_interface<elements_view<View, Index> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::has_elements<View, Index>::value,
        "re_std::ranges::elements_view: the elements are pairs or tuples that "
        "have a part there");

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
    elements_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    elements_view(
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
        return iterator<false>(ranges::end(m_base));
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
        return iterator<true>(ranges::end(m_base));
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

// elements_view::iterator
//   class: an iterator of the view.
template<typename    View,
         std::size_t Index>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::has_elements<View, Index>::value))
#endif
template<bool IsConst>
class elements_view<View, Index>::iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<
              re_std::internal::maybe_const<IsConst, View> >::value,
          re_std::internal::element_category<
              re_std::internal::maybe_const<IsConst, View>,
              Index>>
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class iterator;

    friend elements_view;

public:
    // iterator_concept
    //   type: how it goes: as the view's.
    typedef typename re_std::internal::traversal_tag<Base>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef typename remove_cvref<
        typename re_std::internal::part_type<
            Index,
            range_value_t<Base> >::type>::type
        value_type;
    typedef range_difference_t<Base> difference_type;
    typedef typename re_std::internal::part_given<
        range_reference_t<Base>,
        Index>::type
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
     * @brief Gives the part of the element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return static_cast<reference>(
            re_std::internal::part_of<Index>(*m_current));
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
        return _a.m_current - _b.m_current;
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

// elements_view::sentinel
//   class: the end of the view, where that is no iterator.
template<typename    View,
         std::size_t Index>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::has_elements<View, Index>::value))
#endif
template<bool IsConst>
class elements_view<View, Index>::sentinel
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class sentinel;

    friend elements_view;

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

// keys_view, values_view
//   type: the first parts, and the second.
template<typename View>
using keys_view = elements_view<View, 0>;

template<typename View>
using values_view = elements_view<View, 1>;

}  // ranges

using ranges::elements_view;
using ranges::keys_view;
using ranges::values_view;

// enable_borrowed_range<elements_view<View, Index> >
//   trait: as the view's own that it is made of.
template<typename    View,
         std::size_t Index>
struct enable_borrowed_range<ranges::elements_view<View, Index> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // elements_fn
    //   struct: views::elements, views::keys and views::values.
    template<std::size_t Index>
    struct elements_fn
        : ranges::range_adaptor_closure<elements_fn<Index> >
    {
        /**
         * @brief Makes a view of the parts at Index of the elements of a range.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (has_elements<ranges::views::all_t<Range>,
                                     Index>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::elements_view<ranges::views::all_t<Range>, Index>
        operator()(
            Range&& _range
        ) const
        {
            return ranges::elements_view<ranges::views::all_t<Range>, Index>(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // elements
    //   object: makes a view of the parts at Index of the elements of a range.
    template<std::size_t Index>
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::elements_fn<Index> elements{};

#else

    /**
     * @brief Gives what makes a view of the parts at Index of the elements of a
     *        range: an object from C++14 on, `elements<0>`, and a function
     *        here, `elements<0>()`.
     *
     * @return what makes it.
     */
    template<std::size_t Index>
    RE_STD_CONSTEXPR_INLINE
    re_std::internal::elements_fn<Index>
    elements()
    {
        return re_std::internal::elements_fn<Index>();
    }

    /**
     * @brief Calls what the function without arguments gives, as the object is
     *        called from C++14 on.
     *
     * @param[in] _first   what it is called with, forwarded.
     * @param[in] _others  what it is called with besides, forwarded.
     * @return what the call gives.
     */
    template<std::size_t Index,
             typename    First,
             typename... Others>
    RE_STD_CONSTEXPR
    auto
    elements(
        First&&     _first,
        Others&&... _others
    )
        -> decltype(re_std::internal::elements_fn<Index>()(
            re_std::forward<First>(_first),
            re_std::forward<Others>(_others)...))
    {
        return re_std::internal::elements_fn<Index>()(
            re_std::forward<First>(_first),
            re_std::forward<Others>(_others)...);
    }

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // keys
    //   object: makes a view of the first parts of the elements of a range.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::elements_fn<0> keys{};

    // values
    //   object: makes a view of the second parts of the elements of a range.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::elements_fn<1> values{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ELEMENTS_VIEW_HPP
