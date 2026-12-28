/*******************************************************************************
* djinterp [re_std]                                   cartesian_product_view.hpp
*
* cartesian_product_view, and views::cartesian_product:
*   Each combination of an element of each of some ranges, as a tuple; those of
* the last range change first, as the innermost of loops in one another does
* (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::cartesian_product_view and
* re_std::views::cartesian_product, part of re_std's <ranges>; it needs C++11 or
* later:
*
*     for (auto at : re_std::views::cartesian_product(rows, columns)) { ... }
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
* path:      /inc/re_std/cpp/ranges/cartesian_product_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CARTESIAN_PRODUCT_VIEW_HPP
#define RE_STD_RANGES_CARTESIAN_PRODUCT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t, ptrdiff_t
// re_std
#include "../concepts/concept_traits.hpp"     // compares_equal, is_copyable
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/default_sentinel.hpp"   // default_sentinel_t
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../optional/in_place.hpp"           // in_place, in_place_t
#include "../tuple/tuple.hpp"                 // tuple
#include "../tuple/tuple_common_reference.hpp"  // common_reference of two
#include "../tuple/tuple_compare.hpp"         // comparisons of two
#include "../tuple/tuple_compare_three_way.hpp"  // <=> of two
#include "../tuple/tuple_element.hpp"         // tuple_element
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/forward.hpp"             // forward
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../utility/move.hpp"                // move
#include "./all.hpp"                          // views::all
#include "./iterator_t.hpp"                   // iterator_t
#include "./join_view.hpp"                    // way_tag
#include "./many_ranges.hpp"                  // each_view, made_of_parts
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./range_reference_t.hpp"            // range_reference_t
#include "./range_rvalue_reference_t.hpp"     // range_rvalue_reference_t
#include "./range_size_t.hpp"                 // range_size_t
#include "./range_value_t.hpp"                // range_value_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./single_view.hpp"                  // single_view
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators


namespace re_std
{

namespace internal
{

    // ends_somewhere
    //   trait: whether an iterator for the end of a Range is had at once: it
    // has one, or goes there in one step.
    template<typename Range>
    struct ends_somewhere
        : disjunction<is_common_range<Range>,
                      conjunction<is_sized_range<Range>,
                                  is_random_access_range<Range> > >
    {};

    /**
     * @brief Gives an iterator for the end of a range that has one.
     *
     * @param[in] _range  the range.
     * @return the iterator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR
    ranges::iterator_t<Range>
    end_of_range(
        Range& _range,
        true_type
    )
    {
        return ranges::end(_range);
    }

    /**
     * @brief Goes to the end of a range by its size.
     *
     * @param[in] _range  the range.
     * @return the iterator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR
    ranges::iterator_t<Range>
    end_of_range(
        Range& _range,
        false_type
    )
    {
        return (ranges::begin(_range) + ranges::ssize(_range));
    }

    // product_way
    //   trait: how an iterator over the product of some ranges goes, as a
    // number: 3 in steps of any size, 2 backwards as well, 1 more than once, 0
    // once.
    template<bool        IsConst,
             typename    First,
             typename... Views>
    struct product_way
        : integral_constant<
              int,
              ( ( (each_view<IsConst,
                             First,
                             Views...>::are_random_access::value) &&
                  (each_view<IsConst, Views...>::are_sized::value) )
                ? 3
                : ( ( (each_view<IsConst,
                                 First,
                                 Views...>::are_bidirectional::value) &&
                      (conjunction<ends_somewhere<
                           maybe_const<IsConst, Views> >...>::value) )
                    ? 2
                    : ( is_forward_range<
                            maybe_const<IsConst, First> >::value ? 1 : 0 ) ) )>
    {};

    // step_tag
    //   trait: std's tag for such a number.
    template<int Way>
    struct step_tag
        : conditional<(Way == 3),
                      type_identity<std_random_access_tag>,
                      way_tag<Way> >::type
    {};

    // is_product_apart
    //   trait: whether it is told how far an iterator over the product is from
    // another, or from the end, of the FirstEnd type: by the sizes of all but
    // the first.
    template<bool        IsConst,
             typename    FirstEnd,
             typename    First,
             typename... Views>
    struct is_product_apart
        : conjunction<
              is_sized_sentinel_for<
                  FirstEnd,
                  ranges::iterator_t<maybe_const<IsConst, First> > >,
              is_sized_range<maybe_const<IsConst, Views> >...,
              is_sized_sentinel_for<
                  ranges::iterator_t<maybe_const<IsConst, Views> >,
                  ranges::iterator_t<maybe_const<IsConst, Views> > >...>
    {};

}  // internal

namespace ranges
{

// cartesian_product_view
//   class: each combination of an element of each of some views, as a tuple:
// the elements of the last change first.
template<typename    First,
         typename... Views>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((conjunction<re_std::internal::is_view<First>,
                           re_std::internal::is_view<Views>...>::value)  &&
              (re_std::internal::is_input_range<First>::value)           &&
              (conjunction<
                  re_std::internal::is_forward_range<Views>...>::value))
#endif
class cartesian_product_view
    : public view_interface<cartesian_product_view<First, Views...> >
{
    static_assert(
        ( (conjunction<re_std::internal::is_view<First>,
                       re_std::internal::is_view<Views>...>::value)  &&
          (re_std::internal::is_input_range<First>::value)           &&
          (conjunction<
               re_std::internal::is_forward_range<Views>...>::value) ),
        "re_std::ranges::cartesian_product_view: it is made of views, all but "
        "the first gone through more than once");

    template<bool IsConst>
    class iterator;

    // number
    //   trait: a number, by which one of the views is meant.
    template<std::size_t Number>
    struct number
        : integral_constant<std::size_t, Number>
    {};

public:
    // the views are made of nothing where each can be
    cartesian_product_view() = default;

    /**
     * @brief Makes one of some views.
     *
     * @param[in] _first  the first, whose elements change last.
     * @param[in] _views  the others.
     */
    RE_STD_CONSTEXPR explicit
    cartesian_product_view(
        First    _first,
        Views... _views
    )
        : m_views(re_std::move(_first),
                  re_std::move(_views)...)
    {}

    /**
     * @brief Gives an iterator to the first combination.
     *
     * @return the iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (!re_std::internal::are_simple_views<
                       First,
                       Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (IsAsked) && (false) )>
    begin()
    {
        typedef typename iterator<false>::iterators all;

        return iterator<false>(*this,
                              re_std::internal::made_of_parts<all>(
                                  re_std::internal::gives_begin(), m_views));
    }

    /**
     * @brief Gives an iterator to the first combination of a const one.
     *
     * @return the iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       true,
                       First,
                       Views...>::are_ranges::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<( (IsAsked) && (true) )>
    begin() const
    {
        typedef typename iterator<true>::iterators all;

        return iterator<true>(*this,
                              re_std::internal::made_of_parts<all>(
                                  re_std::internal::gives_begin(), m_views));
    }

    /**
     * @brief Gives the end, as an iterator, where the first view has one: of
     *        nothing, where another view is empty.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)              &&
                   (!re_std::internal::are_simple_views<
                       First,
                       Views...>::value)  &&
                   (re_std::internal::ends_somewhere<
                       re_std::internal::maybe_const<false, First> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (IsAsked) && (false) )>
    end()
    {
        typedef typename iterator<false>::iterators all;

        all to(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_begin(), m_views));

        if (!is_any_empty(m_views, number<1>()))
        {
            re_std::get<0>(to) = re_std::internal::end_of_range(
                re_std::get<0>(m_views),
                re_std::internal::is_common_range<
                    re_std::internal::maybe_const<false, First> >());
        }

        return iterator<false>(*this, re_std::move(to));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the first view
     *        has one: of nothing, where another view is empty.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                          &&
                   (re_std::internal::each_view<
                       true,
                       First,
                       Views...>::are_ranges::value)  &&
                   (re_std::internal::ends_somewhere<
                       re_std::internal::maybe_const<true, First> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (IsAsked) && (true) )>
    end() const
    {
        typedef typename iterator<true>::iterators all;

        all to(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_begin(), m_views));

        if (!is_any_empty(m_views, number<1>()))
        {
            re_std::get<0>(to) = re_std::internal::end_of_range(
                re_std::get<0>(m_views),
                re_std::internal::is_common_range<
                    re_std::internal::maybe_const<true, First> >());
        }

        return iterator<true>(*this, re_std::move(to));
    }

    /**
     * @brief Gives the end, where the first view has no iterator for it.
     *
     * @return what is reached there.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (!( ( (!re_std::internal::are_simple_views<
                       First,
                       Views...>::value) &&
                      (re_std::internal::ends_somewhere<First>::value) ) ||
                    ( (re_std::internal::each_view<
                        true,
                        First,
                        Views...>::are_ranges::value) &&
                      (re_std::internal::ends_somewhere<
                          const First>::value) ) )) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    default_sentinel_t
    end() const RE_STD_NOEXCEPT
    {
        return default_sentinel_t();
    }

    /**
     * @brief Says how many combinations there are.
     *
     * @return the product of the sizes.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       false,
                       First,
                       Views...>::are_sized::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<typename common_type<
        std::size_t,
        range_size_t<
            re_std::internal::maybe_const<( (IsAsked) && (false) ), First> >,
        range_size_t<re_std::internal::maybe_const<
            ( (IsAsked) && (false) ),
            Views> >...>::type>::type
    size()
    {
        typedef typename make_unsigned<typename common_type<
            std::size_t,
            range_size_t<re_std::internal::maybe_const<false, First> >,
            range_size_t<re_std::internal::maybe_const<
                false,
                Views> >...>::type>::type size_type;

        return size_from<size_type>(m_views, number<0>());
    }

    /**
     * @brief Says how many combinations there are, of a const one.
     *
     * @return the product of the sizes.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       true,
                       First,
                       Views...>::are_sized::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<typename common_type<
        std::size_t,
        range_size_t<
            re_std::internal::maybe_const<( (IsAsked) && (true) ), First> >,
        range_size_t<re_std::internal::maybe_const<
            ( (IsAsked) && (true) ),
            Views> >...>::type>::type
    size() const
    {
        typedef typename make_unsigned<typename common_type<
            std::size_t,
            range_size_t<re_std::internal::maybe_const<true, First> >,
            range_size_t<re_std::internal::maybe_const<
                true,
                Views> >...>::type>::type size_type;

        return size_from<size_type>(m_views, number<0>());
    }

private:
    // last
    //   type: the number after the last.
    typedef number<(sizeof...(Views) + 1)> last;

    /**
     * @brief Says whether one of the views is empty, from a number on.
     *
     * @param[in] _views  the views.
     * @return true if one is.
     */
    template<typename    All,
             std::size_t Number>
    static RE_STD_CONSTEXPR
    bool
    is_any_empty(
        All& _views,
        number<Number>
    )
    {
        return ( (ranges::empty(re_std::get<Number>(_views))) ||
                 (is_any_empty(_views, number<Number + 1>())) );
    }

    /**
     * @brief Says that none is left.
     *
     * @return false.
     */
    template<typename All>
    static RE_STD_CONSTEXPR
    bool
    is_any_empty(
        All&,
        last
    )
    {
        return false;
    }

    /**
     * @brief Multiplies the sizes, from a number on.
     *
     * @param[in] _views  the views.
     * @return the product.
     */
    template<typename    Count,
             typename    All,
             std::size_t Number>
    static RE_STD_CONSTEXPR
    Count
    size_from(
        All& _views,
        number<Number>
    )
    {
        return static_cast<Count>(
            static_cast<Count>(ranges::size(re_std::get<Number>(_views))) *
            size_from<Count>(_views, number<Number + 1>()));
    }

    /**
     * @brief Gives the product of no sizes.
     *
     * @return 1.
     */
    template<typename Count,
             typename All>
    static RE_STD_CONSTEXPR
    Count
    size_from(
        All&,
        last
    )
    {
        return static_cast<Count>(1);
    }

    tuple<First, Views...> m_views;
};

// cartesian_product_view::iterator
//   class: an iterator of the view.
template<typename    First,
         typename... Views>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((conjunction<re_std::internal::is_view<First>,
                           re_std::internal::is_view<Views>...>::value)  &&
              (re_std::internal::is_input_range<First>::value)           &&
              (conjunction<
                  re_std::internal::is_forward_range<Views>...>::value))
#endif
template<bool IsConst>
class cartesian_product_view<First, Views...>::iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<
              re_std::internal::maybe_const<IsConst, First> >::value,
          re_std::internal::input_category>
{
    // Parent
    //   type: the view, const or not.
    typedef re_std::internal::maybe_const<IsConst,
                                          cartesian_product_view> Parent;

    template<bool>
    friend class iterator;

    friend cartesian_product_view;

public:
    // iterator_concept
    //   type: how it goes.
    typedef typename re_std::internal::step_tag<
        re_std::internal::product_way<
            IsConst,
            First,
            Views...>::value>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef tuple<
        range_value_t<re_std::internal::maybe_const<IsConst, First> >,
        range_value_t<re_std::internal::maybe_const<IsConst, Views> >...>
        value_type;
    typedef typename common_type<
        std::ptrdiff_t,
        range_difference_t<re_std::internal::maybe_const<IsConst, First> >,
        range_difference_t<
            re_std::internal::maybe_const<IsConst, Views> >...>::type
        difference_type;
    typedef tuple<
        range_reference_t<re_std::internal::maybe_const<IsConst, First> >,
        range_reference_t<re_std::internal::maybe_const<IsConst, Views> >...>
        reference;
    typedef void pointer;

    // iterators
    //   type: those that it goes by.
    typedef tuple<
        iterator_t<re_std::internal::maybe_const<IsConst, First> >,
        iterator_t<
            re_std::internal::maybe_const<IsConst, Views> >...> iterators;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = iterators,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_parent(nullptr),
          m_current()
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
                   (is_convertible<typename iterator<false>::iterators,
                                iterators>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_parent(_other.m_parent),
          m_current(re_std::move(_other.m_current))
    {}

    /**
     * @brief Gives the elements.
     *
     * @return a tuple of what each iterator gives.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return re_std::internal::made_of_parts<reference>(
            re_std::internal::gives_element(), m_current);
    }

    /**
     * @brief Goes to the next combination.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        step_on(number<sizeof...(Views)>());

        return *this;
    }

    /**
     * @brief Goes to the next combination.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 1),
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
     * @brief Goes to the next combination, of a range that is read once.
     */
    template<typename Held = Parent,
             typename enable_if<
                 !(re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 1),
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
     * @brief Goes back to the combination before.
     *
     * @return *this.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 2),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        step_back(number<sizeof...(Views)>());

        return *this;
    }

    /**
     * @brief Goes back to the combination before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 2),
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
     * @brief Goes on by some combinations.
     *
     * @param[in] _count  how many; back, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 3),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator+=(
        difference_type _count
    )
    {
        step_by(_count, number<sizeof...(Views)>());

        return *this;
    }

    /**
     * @brief Goes back by some combinations.
     *
     * @param[in] _count  how many; on, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 3),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator-=(
        difference_type _count
    )
    {
        step_by(-_count, number<sizeof...(Views)>());

        return *this;
    }

    /**
     * @brief Gives a combination by its distance.
     *
     * @param[in] _count  the distance.
     * @return what the iterator there gives.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 3),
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
     * @brief Gives an iterator some combinations on.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 3),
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
     * @brief Gives an iterator some combinations on.
     *
     * @param[in] _count  how many elements.
     * @param[in] _at     the iterator.
     * @return that one.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 3),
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
     * @brief Gives an iterator some combinations earlier.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::product_way<
                      is_const<Held>::value,
                      First,
                      Views...>::value >= 3),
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::compares_equal<
                     iterator_t<re_std::internal::maybe_const<IsConst, First> >,
                     iterator_t<re_std::internal::maybe_const<
                         IsConst,
                         First> > >::value) ),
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::compares_equal<
                     iterator_t<re_std::internal::maybe_const<IsConst, First> >,
                     iterator_t<re_std::internal::maybe_const<
                         IsConst,
                         First> > >::value) ),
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
     * @return true if one of the views ends there.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const default_sentinel_t&
    )
    {
        return _a.is_any_at_end(number<0>());
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if one of the views ends there.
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       IsConst,
                       First,
                       Views...>::are_random_access::value) ),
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       IsConst,
                       First,
                       Views...>::are_random_access::value) ),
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       IsConst,
                       First,
                       Views...>::are_random_access::value) ),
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       IsConst,
                       First,
                       Views...>::are_random_access::value) ),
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       IsConst,
                       First,
                       Views...>::are_random_access::value) ),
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
     * @return how many combinations.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::is_product_apart<
                     IsConst,
                     iterator_t<re_std::internal::maybe_const<IsConst, First> >,
                     First,
                     Views...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const iterator& _b
    )
    {
        return _a.apart(_b.m_current, number<sizeof...(Views)>());
    }

    /**
     * @brief Says how far it is from the end back to an iterator.
     *
     * @param[in] _a  the iterator.
     * @return how many combinations, less than 0.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::is_product_apart<
                     IsConst,
                     sentinel_t<re_std::internal::maybe_const<IsConst, First> >,
                     First,
                     Views...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const default_sentinel_t&
    )
    {
        return _a.apart_from_end();
    }

    /**
     * @brief Says how far it is from an iterator to the end.
     *
     * @param[in] _b  the iterator.
     * @return how many combinations.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::is_product_apart<
                     IsConst,
                     sentinel_t<re_std::internal::maybe_const<IsConst, First> >,
                     First,
                     Views...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const default_sentinel_t&,
        const iterator& _b
    )
    {
        return -_b.apart_from_end();
    }

    /**
     * @brief Gives the elements, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return a tuple of what each iterator's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    tuple<
        range_rvalue_reference_t<
            re_std::internal::maybe_const<IsConst, First> >,
        range_rvalue_reference_t<
            re_std::internal::maybe_const<IsConst, Views> >...>
    iter_move(
        const iterator& _at
    ) noexcept(
        conjunction<
            re_std::internal::is_moved_nothrow<
                iterator_t<re_std::internal::maybe_const<IsConst, First> > >,
            re_std::internal::is_moved_nothrow<
                iterator_t<re_std::internal::maybe_const<IsConst, Views> > >...,
            is_nothrow_move_constructible<
                range_rvalue_reference_t<
                    re_std::internal::maybe_const<IsConst, First> > >,
            is_nothrow_move_constructible<
                range_rvalue_reference_t<re_std::internal::maybe_const<
                    IsConst,
                    Views> > >...>::value)
    {
        typedef tuple<
            range_rvalue_reference_t<
                re_std::internal::maybe_const<IsConst, First> >,
            range_rvalue_reference_t<
                re_std::internal::maybe_const<IsConst, Views> >...> given;

        return re_std::internal::made_of_parts<given>(
            re_std::internal::gives_to_move(), _at.m_current);
    }

    /**
     * @brief Exchanges what two iterators are at, view by view.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (conjunction<
                     re_std::internal::is_indirectly_swappable<
                         iterator_t<
                             re_std::internal::maybe_const<IsConst, First> > >,
                     re_std::internal::is_indirectly_swappable<
                         iterator_t<re_std::internal::maybe_const<
                             IsConst,
                             Views> > >...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const iterator& _a,
        const iterator& _b
    ) noexcept(
        conjunction<
            re_std::internal::is_swapped_nothrow<
                iterator_t<re_std::internal::maybe_const<IsConst, First> > >,
            re_std::internal::is_swapped_nothrow<
                iterator_t<re_std::internal::maybe_const<
                    IsConst,
                    Views> > >...>::value)
    {
        re_std::internal::with_each_two(
            re_std::internal::exchanges(),
            _a.m_current,
            _b.m_current,
            make_index_sequence<sizeof...(Views) + 1>());

        return;
    }

private:
    /**
     * @brief Makes one of a view and the iterators of its views.
     *
     * @param[in,out] _parent   the view.
     * @param[in]     _current  a tuple of them.
     */
    RE_STD_CONSTEXPR
    iterator(
        Parent&   _parent,
        iterators _current
    )
        : m_parent(re_std::addressof(_parent)),
          m_current(re_std::move(_current))
    {}

    /**
     * @brief Goes on in one of the views, and in the one before it where that
     *        ends.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    step_on(
        number<Number>
    )
    {
        ++re_std::get<Number>(m_current);

        if (re_std::get<Number>(m_current) ==
            ranges::end(re_std::get<Number>(m_parent->m_views)))
        {
            re_std::get<Number>(m_current) = ranges::begin(
                re_std::get<Number>(m_parent->m_views));
            step_on(number<Number - 1>());
        }

        return;
    }

    /**
     * @brief Goes on in the first view.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    step_on(
        number<0>
    )
    {
        ++re_std::get<0>(m_current);

        return;
    }

    /**
     * @brief Goes back in one of the views, and in the one before it where that
     *        begins.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    step_back(
        number<Number>
    )
    {
        if (re_std::get<Number>(m_current) ==
            ranges::begin(re_std::get<Number>(m_parent->m_views)))
        {
            re_std::get<Number>(m_current) = end_of(
                re_std::get<Number>(m_parent->m_views));
            step_back(number<Number - 1>());
        }

        --re_std::get<Number>(m_current);

        return;
    }

    /**
     * @brief Goes back in the first view.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    step_back(
        number<0>
    )
    {
        --re_std::get<0>(m_current);

        return;
    }

    /**
     * @brief Gives an iterator for the end of a view.
     *
     * @param[in] _range  the view.
     * @return the iterator.
     */
    template<typename Range>
    static RE_STD_CONSTEXPR
    iterator_t<Range>
    end_of(
        Range& _range
    )
    {
        return re_std::internal::end_of_range(
            _range, re_std::internal::is_common_range<Range>());
    }

    /**
     * @brief Goes on by some combinations: by what is left of them in one of
     *        the views, and by the rest in those before it.
     *
     * @param[in] _count  how many; back, where it is less than 0.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    step_by(
        difference_type _count,
        number<Number>
    )
    {
        if (_count == 0)
        {
            return;
        }

        const difference_type size =
            static_cast<difference_type>(
                ranges::ssize(re_std::get<Number>(m_parent->m_views)));
        const difference_type to =
            static_cast<difference_type>(re_std::get<Number>(m_current) -
                                         ranges::begin(re_std::get<Number>(
                                             m_parent->m_views))) +
                                             _count;
        difference_type       left = static_cast<difference_type>(to % size);
        difference_type       rest = static_cast<difference_type>(to / size);

        if (left < 0)
        {
            left += size;
            --rest;
        }

        step_by(rest, number<Number - 1>());
        re_std::get<Number>(m_current) = ranges::begin(
            re_std::get<Number>(m_parent->m_views)) +
            static_cast<iter_difference_t<
                typename tuple_element<Number, iterators>::type> >(left);

        return;
    }

    /**
     * @brief Goes on by some elements of the first view.
     *
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    step_by(
        difference_type _count,
        number<0>
    )
    {
        re_std::get<0>(m_current) += static_cast<iter_difference_t<
            typename tuple_element<0, iterators>::type> >(_count);

        return;
    }

    /**
     * @brief Says how far this one is from some iterators, up to one of the
     *        views: by what that is for those before it, times its size.
     *
     * @param[in] _others  the iterators.
     * @return how many combinations.
     */
    template<typename    All,
             std::size_t Number>
    RE_STD_CONSTEXPR
    difference_type
    apart(
        const All& _others,
        number<Number>
    ) const
    {
        return static_cast<difference_type>(
            (apart(_others, number<Number - 1>()) *
             static_cast<difference_type>(
                 ranges::ssize(re_std::get<Number>(m_parent->m_views)))) +
            static_cast<difference_type>(re_std::get<Number>(m_current) -
                                         re_std::get<Number>(_others)));
    }

    /**
     * @brief The same for the first view.
     *
     * @param[in] _others  the iterators.
     * @return how many elements.
     */
    template<typename All>
    RE_STD_CONSTEXPR
    difference_type
    apart(
        const All& _others,
        number<0>
    ) const
    {
        return static_cast<difference_type>(re_std::get<0>(m_current) -
                                            re_std::get<0>(_others));
    }

    /**
     * @brief Says how far this one is from the end: there the first view ends,
     *        and the others begin.
     *
     * @return how many combinations, less than 0.
     */
    RE_STD_CONSTEXPR
    difference_type
    apart_from_end() const
    {
        return static_cast<difference_type>(
            apart_from_begins(number<sizeof...(Views)>()) -
            (static_cast<difference_type>(
                 ranges::end(re_std::get<0>(m_parent->m_views)) -
                 re_std::get<0>(m_current)) *
             sizes_from(number<1>())));
    }

    /**
     * @brief Says how far it is into the combinations of all views but the
     *        first, up to one of them.
     *
     * @return how many.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR
    difference_type
    apart_from_begins(
        number<Number>
    ) const
    {
        return static_cast<difference_type>(
            (apart_from_begins(number<Number - 1>()) *
             static_cast<difference_type>(
                 ranges::ssize(re_std::get<Number>(m_parent->m_views)))) +
            static_cast<difference_type>(re_std::get<Number>(m_current) -
                                         ranges::begin(re_std::get<Number>(
                                             m_parent->m_views))));
    }

    /**
     * @brief The same for none.
     *
     * @return 0.
     */
    RE_STD_CONSTEXPR
    difference_type
    apart_from_begins(
        number<0>
    ) const
    {
        return static_cast<difference_type>(0);
    }

    /**
     * @brief Multiplies the sizes of the views, from a number on.
     *
     * @return the product.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR
    difference_type
    sizes_from(
        number<Number>
    ) const
    {
        return static_cast<difference_type>(
            static_cast<difference_type>(
                ranges::ssize(re_std::get<Number>(m_parent->m_views))) *
            sizes_from(number<Number + 1>()));
    }

    /**
     * @brief The same of no view.
     *
     * @return 1.
     */
    RE_STD_CONSTEXPR
    difference_type
    sizes_from(
        number<sizeof...(Views) + 1>
    ) const
    {
        return static_cast<difference_type>(1);
    }

    /**
     * @brief Says whether one of the views ends here, from a number on.
     *
     * @return true if one does.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR
    bool
    is_any_at_end(
        number<Number>
    ) const
    {
        return ( (static_cast<bool>(re_std::get<Number>(m_current) ==
                                    ranges::end(re_std::get<Number>(
                                        m_parent->m_views)))) ||
                 (is_any_at_end(number<Number + 1>())) );
    }

    /**
     * @brief Says that no view is left.
     *
     * @return false.
     */
    RE_STD_CONSTEXPR
    bool
    is_any_at_end(
        number<sizeof...(Views) + 1>
    ) const
    {
        return false;
    }

    Parent*   m_parent;
    iterators m_current;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename... Ranges>
cartesian_product_view(
    Ranges&&...
) -> cartesian_product_view<views::all_t<Ranges>...>;

#endif

}  // ranges

using ranges::cartesian_product_view;

namespace internal
{

    // are_multiplied
    //   trait: whether a view is made of each of some ranges, and all but the
    // First are gone through more than once.
    template<typename    First,
             typename... Others>
    struct are_multiplied
        : conjunction<is_viewable_range<First>,
                      is_input_range<First>,
                      is_viewable_range<Others>...,
                      is_forward_range<Others>...>
    {};

    // cartesian_product_fn
    //   struct: views::cartesian_product.
    struct cartesian_product_fn
    {
        /**
         * @brief Makes a view of the one combination of no elements.
         *
         * @return the view.
         */
        RE_STD_CONSTEXPR
        ranges::single_view<tuple<> >
        operator()() const
        {
            return ranges::single_view<tuple<> >(in_place);
        }

        /**
         * @brief Makes a view of each combination of an element of each of some
         *        ranges.
         *
         * @param[in] _first   the first range, forwarded.
         * @param[in] _others  the others.
         * @return the view.
         */
        template<typename    First,
                 typename... Others,
                 typename enable_if<are_multiplied<First, Others...>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::cartesian_product_view<ranges::views::all_t<First>,
                                       ranges::views::all_t<Others>...>
        operator()(
            First&&     _first,
            Others&&... _others
        ) const
        {
            return ranges::cartesian_product_view<
                ranges::views::all_t<First>,
                ranges::views::all_t<Others>...>(
                ranges::views::all(re_std::forward<First>(_first)),
                ranges::views::all(re_std::forward<Others>(_others))...);
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // cartesian_product
    //   object: makes a view of each combination of an element of each of some
    // ranges.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::cartesian_product_fn cartesian_product{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CARTESIAN_PRODUCT_VIEW_HPP
