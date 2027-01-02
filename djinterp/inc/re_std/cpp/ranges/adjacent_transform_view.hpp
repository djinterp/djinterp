/*******************************************************************************
* djinterp [re_std]                                  adjacent_transform_view.hpp
*
* adjacent_transform_view, and views::adjacent_transform and pairwise_transform:
*   What a function gives of each so many elements of a range that are beside
* one another: the differences of the numbers of a list (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::adjacent_transform_view,
* re_std::views::adjacent_transform and re_std::views::pairwise_transform, part
* of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/adjacent_transform_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ADJACENT_TRANSFORM_VIEW_HPP
#define RE_STD_RANGES_ADJACENT_TRANSFORM_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../array/array_get.hpp"           // get
#include "../concepts/concept_traits.hpp"   // compares_equal, is_copyable
#include "../iterator/iterator_checks.hpp"  // is_sentinel_for and its kin
#include "../memory/addressof.hpp"          // addressof
#include "../optional/in_place.hpp"         // in_place, in_place_t
#include "../type_traits/type_traits.hpp"   // conditional, enable_if, is_...
#include "../utility/forward.hpp"           // forward
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../utility/move.hpp"              // move
#include "./adjacent_view.hpp"              // adjacent_view
#include "./all.hpp"                        // views::all
#include "./empty_view.hpp"                 // empty_view
#include "./iterator_t.hpp"                 // iterator_t
#include "./many_ranges.hpp"                // called_result
#include "./movable_box.hpp"                // movable_box
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure
#include "./range_checks.hpp"               // is_range and its kin
#include "./range_difference_t.hpp"         // range_difference_t
#include "./range_reference_t.hpp"          // range_reference_t
#include "./range_size_t.hpp"               // range_size_t
#include "./ranges_access.hpp"              // ranges::begin, end, size
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./view_interface.hpp"             // view_interface
#include "./view_iterator_tags.hpp"         // the tags of a view's iterators
#include "./zip_transform_view.hpp"         // called_alone

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace ranges
{

// adjacent_transform_view
//   class: what a Function gives that is called with each Count elements of a
// View that are beside one another.
template<typename    View,
         typename    Function,
         std::size_t Count>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)           &&
              (re_std::internal::is_forward_range<View>::value)  &&
              (is_object<Function>::value)                       &&
              (is_move_constructible<Function>::value)           &&
              (Count > 0)                                        &&
              (re_std::internal::is_called_on<
                   Function,
                   adjacent_view<View, Count> >::value))
#endif
class adjacent_transform_view
    : public view_interface<adjacent_transform_view<View, Function, Count> >
{
    static_assert(
        ( (is_object<Function>::value) &&
          (is_move_constructible<Function>::value) ),
        "re_std::ranges::adjacent_transform_view: its function is an object "
        "that can be moved");

    template<bool IsConst>
    class iterator;

    template<bool IsConst>
    class sentinel;

    // inner_view
    //   type: the view of the elements that the function is called with.
    typedef adjacent_view<View, Count> inner_view;

public:
    // the view and the function are made of nothing where each can be
    adjacent_transform_view() = default;

    /**
     * @brief Makes one of a view and a function.
     *
     * @param[in] _base      the view.
     * @param[in] _function  what is called with the elements.
     */
    RE_STD_CONSTEXPR explicit
    adjacent_transform_view(
        View     _base,
        Function _function
    )
        : m_function(re_std::move(_function)),
          m_inner(re_std::move(_base))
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
        return m_inner.base();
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
        return re_std::move(m_inner).base();
    }

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    template<bool IsAsked = true>
    RE_STD_CONSTEXPR_CPP14
    iterator<false>
    begin()
    {
        return iterator<false>(*this, m_inner.begin());
    }

    /**
     * @brief Gives an iterator to the first element, of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const inner_view,
             typename enable_if<
                 re_std::internal::is_called_on<const Function, Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    begin() const
    {
        return iterator<true>(*this, m_inner.begin());
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one.
     *
     * @return an iterator.
     */
    template<typename Base = inner_view,
             typename enable_if<
                 re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        return iterator<false>(*this, m_inner.end());
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return a sentinel.
     */
    template<typename Base = inner_view,
             typename enable_if<
                 !re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel<is_const<Base>::value>
    end()
    {
        return sentinel<false>(m_inner.end());
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the view has
     *        one.
     *
     * @return an iterator.
     */
    template<typename Base = const inner_view,
             typename enable_if<
                 ( (re_std::internal::is_called_on<
                     const Function,
                     Base>::value) &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    end() const
    {
        return iterator<true>(*this, m_inner.end());
    }

    /**
     * @brief Gives the end of a const one, where the view has no iterator for
     *        it.
     *
     * @return a sentinel.
     */
    template<typename Base = const inner_view,
             typename enable_if<
                 ( (re_std::internal::is_called_on<
                     const Function,
                     Base>::value) &&
                   (!re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel<is_const<Base>::value>
    end() const
    {
        return sentinel<true>(m_inner.end());
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return how many.
     */
    template<typename Base = inner_view,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_size_t<Base>
    size()
    {
        return m_inner.size();
    }

    /**
     * @brief Says how many elements there are, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const inner_view,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    range_size_t<Base>
    size() const
    {
        return m_inner.size();
    }

    /**
     * @brief Says about how many elements there are.
     *
     * @return about how many.
     */
    template<typename Base = inner_view,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::range_hint_t<Base>
    reserve_hint()
    {
        return ranges::reserve_hint(m_inner);
    }

    /**
     * @brief Says about how many elements there are, of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const inner_view,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::range_hint_t<Base>
    reserve_hint() const
    {
        return ranges::reserve_hint(m_inner);
    }

private:
    RE_STD_NO_UNIQUE_ADDRESS re_std::internal::movable_box<Function> m_function;
    inner_view                              m_inner;
};

// adjacent_transform_view::iterator
//   class: an iterator of the view.
template<typename    View,
         typename    Function,
         std::size_t Count>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)           &&
              (re_std::internal::is_forward_range<View>::value)  &&
              (is_object<Function>::value)                       &&
              (is_move_constructible<Function>::value)           &&
              (Count > 0)                                        &&
              (re_std::internal::is_called_on<
                   Function,
                   adjacent_view<View, Count> >::value))
#endif
template<bool IsConst>
class adjacent_transform_view<View, Function, Count>::iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<
              re_std::internal::maybe_const<
                  IsConst,
                  adjacent_view<View, Count>> >::value,
          re_std::internal::called_category<
              typename re_std::internal::called_result<
                  re_std::internal::maybe_const<IsConst, Function>&,
                  typename re_std::internal::repeated_tuple<
                      range_reference_t<
                          re_std::internal::maybe_const<IsConst, View> >,
                      make_index_sequence<Count> >::type>::type,
              iterator_t<re_std::internal::maybe_const<IsConst, View> > >>
{
    // Parent, Base, Called
    //   type: the view, the view of what the function is called with, and the
    // function, const or not.
    typedef re_std::internal::maybe_const<IsConst,
                                          adjacent_transform_view> Parent;
    typedef re_std::internal::maybe_const<IsConst,
                                          inner_view>              Base;
    typedef re_std::internal::maybe_const<IsConst,
                                          Function>                Called;

    // numbers
    //   type: those of the iterators that it goes by.
    typedef make_index_sequence<Count> numbers;

    template<bool>
    friend class iterator;

    friend adjacent_transform_view;

    template<bool>
    friend class sentinel;

public:
    // iterator_concept
    //   type: how it goes: as the views' do.
    typedef typename iterator_t<Base>::iterator_concept iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef typename remove_cvref<
        typename re_std::internal::called_result<
            Called&,
            range_reference_t<Base> >::type>::type
        value_type;
    typedef range_difference_t<Base> difference_type;
    typedef typename re_std::internal::called_result<
        Called&,
        range_reference_t<Base> >::type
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
        : m_parent(nullptr),
          m_at()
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
                   (is_convertible<iterator_t<inner_view>,
                                iterator_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_parent(_other.m_parent),
          m_at(re_std::move(_other.m_at))
    {}

    /**
     * @brief Calls the function with the elements.
     *
     * @return what it gives.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const noexcept(
        re_std::internal::is_called_nothrow<
            Called&,
            typename iterator_t<Base>::iterators>::value)
    {
        return re_std::internal::called_with_elements<reference>(
            *m_parent->m_function,
            re_std::internal::zip_access::of(m_at),
            numbers());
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
        ++m_at;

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
        --m_at;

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
        m_at += _count;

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
        m_at -= _count;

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
        return re_std::internal::called_with_elements_at<reference>(
            *m_parent->m_function,
            re_std::internal::zip_access::of(m_at),
            _count,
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
        return static_cast<bool>(_a.m_at == _b.m_at);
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
        return (_a.m_at < _b.m_at);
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
        return (_a.m_at <=> _b.m_at);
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
        return _a.m_at - _b.m_at;
    }

private:
    /**
     * @brief Makes one of a view and where it is in the elements.
     *
     * @param[in] _parent  the view.
     * @param[in] _at      where.
     */
    RE_STD_CONSTEXPR
    iterator(
        Parent&          _parent,
        iterator_t<Base> _at
    )
        : m_parent(re_std::addressof(_parent)),
          m_at(re_std::move(_at))
    {}

    Parent*          m_parent;
    iterator_t<Base> m_at;
};

// adjacent_transform_view::sentinel
//   class: the end of the view, where that is no iterator.
template<typename    View,
         typename    Function,
         std::size_t Count>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)           &&
              (re_std::internal::is_forward_range<View>::value)  &&
              (is_object<Function>::value)                       &&
              (is_move_constructible<Function>::value)           &&
              (Count > 0)                                        &&
              (re_std::internal::is_called_on<
                   Function,
                   adjacent_view<View, Count> >::value))
#endif
template<bool IsConst>
class adjacent_transform_view<View, Function, Count>::sentinel
{
    // Base
    //   type: the view of what the function is called with, const or not.
    typedef re_std::internal::maybe_const<IsConst, inner_view> Base;

    template<bool>
    friend class sentinel;

    friend adjacent_transform_view;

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
                   (is_convertible<sentinel_t<inner_view>,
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
                         inner_view> > >::value,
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
                         inner_view> > >::value,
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
                         inner_view> > >::value,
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
                         inner_view> > >::value,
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
                         inner_view> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<
        re_std::internal::maybe_const<OtherConst, inner_view> >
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
                         inner_view> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<
        re_std::internal::maybe_const<OtherConst, inner_view> >
    operator-(
        const iterator<OtherConst>& _a,
        const sentinel&             _b
    )
    {
        return -(_b - _a);
    }

private:
    /**
     * @brief Makes one of the end of the elements.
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
     * @brief Says whether an iterator is at the end.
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
        return static_cast<bool>(_at.m_at == m_end);
    }

    /**
     * @brief Says how far it is from an iterator to the end.
     *
     * @param[in] _at  the iterator.
     * @return how many elements.
     */
    template<bool OtherConst>
    RE_STD_CONSTEXPR
    range_difference_t<
        re_std::internal::maybe_const<OtherConst, inner_view> >
    from(
        const iterator<OtherConst>& _at
    ) const
    {
        return (m_end - _at.m_at);
    }

    sentinel_t<Base> m_end;
};

}  // ranges

using ranges::adjacent_transform_view;

namespace internal
{

    // adjacent_transform_fn
    //   struct: views::adjacent_transform of Count elements.
    template<std::size_t Count>
    struct adjacent_transform_fn
    {
        /**
         * @brief Makes a view of what a function gives of each Count elements
         *        that are beside one another.
         *
         * @param[in] _range     the range, forwarded.
         * @param[in] _function  what is called with the elements, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename Function,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_called_on<typename decay<Function>::type,
                                     ranges::adjacent_view<ranges::views::all_t<
                                         Range>,
                                                           Count> >::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::adjacent_transform_view<
            ranges::views::all_t<Range>,
            typename decay<Function>::type,
            Count>
        operator()(
            Range&&    _range,
            Function&& _function
        ) const
        {
            return ranges::adjacent_transform_view<
                ranges::views::all_t<Range>,
                typename decay<Function>::type,
                Count>(
                ranges::views::all(re_std::forward<Range>(_range)),
                re_std::forward<Function>(_function));
        }

        /**
         * @brief Keeps the function, for a range that comes after a |.
         *
         * @param[in] _function  what is called with the elements, forwarded.
         * @return the closure.
         */
        template<typename Function,
                 typename enable_if<
                     is_constructible<typename decay<Function>::type,
                                      Function>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<adjacent_transform_fn, Function>
        operator()(
            Function&& _function
        ) const
        {
            return adaptor_bound_to<adjacent_transform_fn, Function>(
                in_place,
                re_std::forward<Function>(_function));
        }
    };

    // adjacent_transform_fn<0>
    //   struct: that of none: views::zip_transform of no range.
    template<>
    struct adjacent_transform_fn<0>
    {
        /**
         * @brief Makes a view of nothing.
         *
         * @return the view.
         */
        template<typename Range,
                 typename Function,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_forward_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::empty_view<
            typename called_alone<typename decay<Function>::type>::type>
        operator()(
            Range&&,
            Function&&
        ) const
        {
            return ranges::empty_view<
                typename called_alone<typename decay<Function>::type>::type>();
        }

        /**
         * @brief Keeps the function, for a range that comes after a |.
         *
         * @param[in] _function  what is called with nothing, forwarded.
         * @return the closure.
         */
        template<typename Function,
                 typename enable_if<
                     is_constructible<typename decay<Function>::type,
                                      Function>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<adjacent_transform_fn, Function>
        operator()(
            Function&& _function
        ) const
        {
            return adaptor_bound_to<adjacent_transform_fn, Function>(
                in_place,
                re_std::forward<Function>(_function));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // adjacent_transform
    //   object: makes a view of what a function gives of each Count elements
    // that are beside one another.
    template<std::size_t Count>
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::adjacent_transform_fn<
        Count> adjacent_transform{};

#else

    /**
     * @brief Gives what makes a view of each Count elements that are beside one
     *        another: an object from C++14 on, `adjacent_transform<2>`, and a
     *        function here, `adjacent_transform<2>()`.
     *
     * @return what makes it.
     */
    template<std::size_t Count>
    RE_STD_CONSTEXPR_INLINE
    re_std::internal::adjacent_transform_fn<Count>
    adjacent_transform()
    {
        return re_std::internal::adjacent_transform_fn<Count>();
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
    adjacent_transform(
        First&&     _first,
        Others&&... _others
    )
        -> decltype(re_std::internal::adjacent_transform_fn<Count>()(
            re_std::forward<First>(_first),
            re_std::forward<Others>(_others)...))
    {
        return re_std::internal::adjacent_transform_fn<Count>()(
            re_std::forward<First>(_first),
            re_std::forward<Others>(_others)...);
    }

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // pairwise_transform
    //   object: the same of two.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::adjacent_transform_fn<
        2> pairwise_transform{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ADJACENT_TRANSFORM_VIEW_HPP
