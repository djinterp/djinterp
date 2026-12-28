/*******************************************************************************
* djinterp [re_std]                                              concat_view.hpp
*
* concat_view, and views::concat:
*   The elements of some ranges, one range after the other. What they give is
* given as one type, which what each gives becomes (C++26).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::concat_view and
* re_std::views::concat, part of re_std's <ranges>; it needs C++11 or later:
*
*     for (int i : re_std::views::concat(first, second)) { ... }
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
* path:      /inc/re_std/cpp/ranges/concat_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CONCAT_VIEW_HPP
#define RE_STD_RANGES_CONCAT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../concepts/concept_traits.hpp"      // compares_equal, is_copyable
#include "../concepts/ranges_swap.hpp"         // ranges::swap
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/default_sentinel.hpp"    // default_sentinel_t
#include "../iterator/iter_difference_t.hpp"   // iter_difference_t
#include "../iterator/iter_move.hpp"           // ranges::iter_move
#include "../iterator/iter_swap.hpp"           // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"     // is_sentinel_for and its kin
#include "../iterator/std_iterator_tags.hpp"   // the tags that std knows
#include "../memory/addressof.hpp"             // addressof
#include "../tuple/tuple.hpp"                  // tuple
#include "../tuple/tuple_element.hpp"          // tuple_element
#include "../type_traits/type_traits.hpp"      // conditional, enable_if, is_...
#include "../utility/forward.hpp"              // forward
#include "../utility/in_place_index.hpp"       // in_place_index_t
#include "../utility/move.hpp"                 // move
#include "../variant/variant.hpp"              // variant
#include "../variant/variant_alternative.hpp"  // variant_alternative
#include "../variant/variant_compare.hpp"      // comparisons of two
#include "../variant/variant_get_if.hpp"       // get_if
#include "../variant/variant_three_way.hpp"    // <=> of two
#include "../variant/variant_visit.hpp"        // visit
#include "./all.hpp"                           // views::all
#include "./cartesian_product_view.hpp"        // step_tag
#include "./concatable.hpp"                    // is_concatable, concat_types
#include "./iterator_t.hpp"                    // iterator_t
#include "./many_ranges.hpp"                   // each_view
#include "./range_checks.hpp"                  // is_range and its kin
#include "./range_difference_t.hpp"            // range_difference_t
#include "./range_reference_t.hpp"             // range_reference_t
#include "./range_rvalue_reference_t.hpp"      // range_rvalue_reference_t
#include "./range_size_t.hpp"                  // range_size_t
#include "./range_value_t.hpp"                 // range_value_t
#include "./ranges_access.hpp"                 // ranges::begin, end, size
#include "./sentinel_t.hpp"                    // sentinel_t
#include "./view_interface.hpp"                // view_interface
#include "./view_iterator_tags.hpp"            // the tags of a view's iterators
#include "./zip_view.hpp"                      // are_zippable

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace internal
{

    // all_but_last
    //   trait: whether all of some answers but the last one are yes.
    template<bool... Are>
    struct all_but_last;

    // all_but_last<Is>
    //   trait: the last one is not looked at.
    template<bool Is>
    struct all_but_last<Is>
        : true_type
    {};

    // all_but_last<Is, Next, Are...>
    //   trait: asks of this one, and of those after it.
    template<bool    Is,
             bool    Next,
             bool... Are>
    struct all_but_last<Is, Next, Are...>
        : integral_constant<bool,
                            ( (Is) &&
                              (all_but_last<Next, Are...>::value) )>
    {};

    // all_but_first
    //   trait: the same, of all but the first one.
    template<bool    Is,
             bool... Are>
    struct all_but_first
        : conjunction<integral_constant<bool, Are>...>
    {};

    // is_const_concatable
    //   trait: whether const views of some are ranges, and are given as one.
    template<typename... Views>
    struct is_const_concatable
        : conditional<each_view<true, Views...>::are_input::value,
                      is_concatable<const Views...>,
                      false_type>::type
    {};

    // is_last_common
    //   trait: whether the last of some views has an iterator for its end, and
    // all are gone through more than once, so that two iterators are compared.
    template<bool        IsConst,
             typename... Views>
    struct is_last_common
        : conjunction<
              typename each_view<IsConst, Views...>::are_forward,
              is_common_range<maybe_const<
                  IsConst,
                  typename tuple_element<sizeof...(Views) - 1,
                                         tuple<Views...> >::type> > >
    {};

    // concat_way
    //   trait: how an iterator over some ranges one after the other goes, as a
    // number: 3 in steps of any size, 2 backwards as well, 1 more than once, 0
    // once.
    template<bool        IsConst,
             typename... Views>
    struct concat_way
        : integral_constant<
              int,
              ( ( (each_view<IsConst, Views...>::are_random_access::value) &&
                  (all_but_last<is_common_range<
                       maybe_const<IsConst, Views> >::value...>::value) )
                ? 3
                : ( ( (each_view<IsConst,
                                 Views...>::are_bidirectional::value) &&
                      (all_but_last<is_common_range<
                           maybe_const<IsConst, Views> >::value...>::value) )
                    ? 2
                    : ( each_view<IsConst, Views...>::are_forward::value
                        ? 1
                        : 0 ) ) )>
    {};

    // concat_category
    //   trait: the category of such an iterator: as all of the ranges' have,
    // where what it gives is a reference.
    template<bool        IsConst,
             typename... Views>
    struct concat_category
    {
    private:
        // whether the category of each is one, or better
        template<typename Tag>
        struct are
            : conjunction<
                  is_reference<typename concat_types<
                      void,
                      maybe_const<IsConst, Views>...>::reference>,
                  is_base_of<
                      Tag,
                      typename category_of<ranges::iterator_t<
                          maybe_const<IsConst, Views> > >::type>...>
        {};

        // the way that it goes
        typedef concat_way<IsConst, Views...> way;

    public:
        // type
        //   type: the tag.
        typedef typename step_tag<
            ( ( (are<std_random_access_tag>::value) &&
                (way::value == 3) )
              ? 3
              : ( ( (are<std_bidirectional_tag>::value) &&
                    (way::value >= 2) )
                  ? 2
                  : ( are<std_forward_tag>::value ? 1 : 0 ) ) )>::type type;
    };

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_ordered_three_way
    //   trait: whether two iterators are compared by <=>.
    template<typename Iter>
    struct is_ordered_three_way
        : integral_constant<bool, (three_way_comparable<Iter>)>
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_concat_apart
    //   trait: whether it is told how far it is from such an iterator to the
    // end.
    template<bool        IsConst,
             typename... Views>
    struct is_concat_apart
        : conjunction<
              is_sized_sentinel_for<
                  ranges::sentinel_t<maybe_const<IsConst, Views> >,
                  ranges::iterator_t<maybe_const<IsConst, Views> > >...,
              all_but_first<is_sized_range<
                  maybe_const<IsConst, Views> >::value...> >
    {};

    // gives_as
    //   struct: what an iterator gives, as a Result.
    template<typename Result>
    struct gives_as
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _at  the iterator.
         * @return what the iterator gives.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR
        Result
        operator()(
            const Iter& _at
        ) const
        {
            return *_at;
        }
    };

    // gives_to_move_as
    //   struct: what an iterator gives to be moved from, as a Result.
    template<typename Result>
    struct gives_to_move_as
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _at  the iterator.
         * @return what ranges::iter_move gives.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR
        Result
        operator()(
            const Iter& _at
        ) const
        {
            return ranges::iter_move(_at);
        }
    };

    // exchanges_any
    //   struct: exchanges what two iterators refer to, of the same type or not.
    struct exchanges_any
    {
        /**
         * @brief Exchanges it, of two of the same type.
         *
         * @param[in] _a  the one.
         * @param[in] _b  the other.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        void
        operator()(
            const Iter& _a,
            const Iter& _b
        ) const
        {
            ranges::iter_swap(_a, _b);

            return;
        }

        /**
         * @brief Exchanges it, of two of different types.
         *
         * @param[in] _a  the one.
         * @param[in] _b  the other.
         */
        template<typename One,
                 typename Other>
        RE_STD_CONSTEXPR_CPP14
        void
        operator()(
            const One&   _a,
            const Other& _b
        ) const
        {
            ranges::swap(*_a, *_b);

            return;
        }
    };

}  // internal

namespace ranges
{

// concat_view
//   class: the elements of some views, one view after the other.
template<typename... Views>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((sizeof...(Views) > 0)               &&
              (conjunction<re_std::internal::is_view<Views>...,
                           re_std::internal::is_input_range<
                               Views>...>::value)  &&
              (re_std::internal::is_concatable<Views...>::value))
#endif
class concat_view
    : public view_interface<concat_view<Views...> >
{
    static_assert(
        ( (sizeof...(Views) > 0)                              &&
          (conjunction<re_std::internal::is_view<Views>...,
                       re_std::internal::is_input_range<Views>...>::value) ),
        "re_std::ranges::concat_view: it is made of views, of one at least");
    static_assert(re_std::internal::is_concatable<Views...>::value,
        "re_std::ranges::concat_view: what the views give can be given as one "
        "type");

    template<bool IsConst>
    class iterator;

    // number, last
    //   trait: a number, by which one of the views is meant, and that of the
    // last.
    template<std::size_t Number>
    struct number
        : integral_constant<std::size_t, Number>
    {};

    typedef number<(sizeof...(Views) - 1)> last;

public:
    // the views are made of nothing where each can be
    concat_view() = default;

    /**
     * @brief Makes one of some views.
     *
     * @param[in] _views  the views.
     */
    RE_STD_CONSTEXPR explicit
    concat_view(
        Views... _views
    )
        : m_views(re_std::move(_views)...)
    {}

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (!re_std::internal::are_simple_views<Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (IsAsked) && (false) )>
    begin()
    {
        return iterator<false>(*this,
                              in_place_index_t<0>(),
                              ranges::begin(re_std::get<0>(m_views)));
    }

    /**
     * @brief Gives an iterator to the first element of a const one.
     *
     * @return the iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::is_const_concatable<Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<( (IsAsked) && (true) )>
    begin() const
    {
        return iterator<true>(*this,
                              in_place_index_t<0>(),
                              ranges::begin(re_std::get<0>(m_views)));
    }

    /**
     * @brief Gives the end, as an iterator, where the last view has one.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                                               &&
                   (!re_std::internal::are_simple_views<Views...>::value)  &&
                   (re_std::internal::is_last_common<false, Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (IsAsked) && (false) )>
    end()
    {
        return iterator<false>(*this,
                              in_place_index_t<last::value>(),
                              ranges::end(re_std::get<last::value>(m_views)));
    }

    /**
     * @brief Gives the end, where the last view has no iterator for it.
     *
     * @return what is reached there.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                                               &&
                   (!re_std::internal::are_simple_views<Views...>::value)  &&
                   (!re_std::internal::is_last_common<
                       false,
                       Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    default_sentinel_t
    end()
    {
        return default_sentinel_t();
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the last view
     *        has one.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                                                 &&
                   (re_std::internal::is_const_concatable<Views...>::value)  &&
                   (re_std::internal::is_last_common<true, Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<( (IsAsked) && (true) )>
    end() const
    {
        return iterator<true>(*this,
                              in_place_index_t<last::value>(),
                              ranges::end(re_std::get<last::value>(m_views)));
    }

    /**
     * @brief Gives the end of a const one, where the last view has no iterator
     *        for it.
     *
     * @return what is reached there.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                                                 &&
                   (re_std::internal::is_const_concatable<Views...>::value)  &&
                   (!re_std::internal::is_last_common<true, Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    default_sentinel_t
    end() const
    {
        return default_sentinel_t();
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return the sum of the sizes.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       false,
                       Views...>::are_sized::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<typename common_type<
        range_size_t<re_std::internal::maybe_const<
            ( (IsAsked) && (false) ),
            Views> >...>::type>::type
    size()
    {
        typedef typename make_unsigned<typename common_type<
            range_size_t<re_std::internal::maybe_const<
                false,
                Views> >...>::type>::type size_type;

        return size_from<size_type>(m_views, number<0>());
    }

    /**
     * @brief Says how many elements there are, of a const one.
     *
     * @return the sum of the sizes.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       true,
                       Views...>::are_sized::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<typename common_type<
        range_size_t<re_std::internal::maybe_const<
            ( (IsAsked) && (true) ),
            Views> >...>::type>::type
    size() const
    {
        typedef typename make_unsigned<typename common_type<
            range_size_t<re_std::internal::maybe_const<
                true,
                Views> >...>::type>::type size_type;

        return size_from<size_type>(m_views, number<0>());
    }

private:
    /**
     * @brief Adds the sizes, from a number on.
     *
     * @param[in] _views  the views.
     * @return the sum.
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
            static_cast<Count>(ranges::size(re_std::get<Number>(_views))) +
            size_from<Count>(_views, number<Number + 1>()));
    }

    /**
     * @brief Gives the sum of no sizes.
     *
     * @return 0.
     */
    template<typename Count,
             typename All>
    static RE_STD_CONSTEXPR
    Count
    size_from(
        All&,
        number<sizeof...(Views)>
    )
    {
        return static_cast<Count>(0);
    }

    tuple<Views...> m_views;
};

// concat_view::iterator
//   class: an iterator of the view.
template<typename... Views>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((sizeof...(Views) > 0)               &&
              (conjunction<re_std::internal::is_view<Views>...,
                           re_std::internal::is_input_range<
                               Views>...>::value)  &&
              (re_std::internal::is_concatable<Views...>::value))
#endif
template<bool IsConst>
class concat_view<Views...>::iterator
    : public re_std::internal::category_member<
          re_std::internal::each_view<
              IsConst, Views...>::are_forward::value,
          re_std::internal::concat_category<IsConst, Views...> >
{
    // Parent
    //   type: the view, const or not.
    typedef re_std::internal::maybe_const<IsConst, concat_view> Parent;

    // types
    //   type: what the elements of all are given as.
    typedef re_std::internal::concat_types<
        void,
        re_std::internal::maybe_const<IsConst, Views>...> types;

    template<bool>
    friend class iterator;

    friend concat_view;

public:
    // iterator_concept
    //   type: how it goes.
    typedef typename re_std::internal::step_tag<
        re_std::internal::concat_way<
            IsConst,
            Views...>::value>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef typename types::value_type value_type;
    typedef typename common_type<
        range_difference_t<
            re_std::internal::maybe_const<IsConst, Views> >...>::type
        difference_type;
    typedef typename types::reference reference;
    typedef void pointer;

    // place
    //   type: an iterator into one of the views.
    typedef variant<
        iterator_t<re_std::internal::maybe_const<IsConst, Views> >...> place;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = place,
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
                   (conjunction<is_convertible<
                       iterator_t<Views>,
                       iterator_t<re_std::internal::maybe_const<
                           IsConst,
                           Views> > >...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_parent(_other.m_parent),
          m_at(taken(_other.m_at, number<0>()))
    {}

    /**
     * @brief Gives the element.
     *
     * @return what the view's iterator gives.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return re_std::visit<reference>(
            re_std::internal::gives_as<reference>(), m_at);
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
        step_on(number<0>());

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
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
     * @brief Goes to the next element, of a range that is read once.
     */
    template<typename Held = Parent,
             typename enable_if<
                 !(re_std::internal::concat_way<
                      is_const<Held>::value,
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
     * @brief Goes back to the element before.
     *
     * @return *this.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
                      Views...>::value >= 2),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        step_back(number<0>());

        return *this;
    }

    /**
     * @brief Goes back to the element before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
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
     * @brief Goes on by some elements.
     *
     * @param[in] _count  how many; back, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
                      Views...>::value >= 3),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator+=(
        difference_type _count
    )
    {
        if (_count > 0)
        {
            go_on(_count, number<0>());
        }
        else if (_count < 0)
        {
            go_back(-_count, number<0>());
        }

        return *this;
    }

    /**
     * @brief Goes back by some elements.
     *
     * @param[in] _count  how many; on, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
                      Views...>::value >= 3),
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
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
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
     * @brief Gives an iterator some elements on.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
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
     * @brief Gives an iterator some elements on.
     *
     * @param[in] _count  how many elements.
     * @param[in] _at     the iterator.
     * @return that one.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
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
     * @brief Gives an iterator some elements earlier.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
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
                   (conjunction<re_std::internal::compares_equal<
                       iterator_t<
                           re_std::internal::maybe_const<IsConst, Views> >,
                       iterator_t<re_std::internal::maybe_const<
                           IsConst,
                           Views> > >...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_at == _b.m_at);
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
                   (conjunction<re_std::internal::compares_equal<
                       iterator_t<
                           re_std::internal::maybe_const<IsConst, Views> >,
                       iterator_t<re_std::internal::maybe_const<
                           IsConst,
                           Views> > >...>::value) ),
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
     * @return true if it is at the end of the last view.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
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
     * @return true if it is at the end of the last view.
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
                       Views...>::are_random_access::value) ),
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
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       IsConst,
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
                 ( (IsAsked)                                 &&
                   (re_std::internal::each_view<
                       IsConst,
                       Views...>::are_random_access::value)  &&
                   (conjunction<re_std::internal::is_ordered_three_way<
                       iterator_t<re_std::internal::maybe_const<
                           IsConst,
                           Views> > >...>::value) ),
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
    template<typename Held = Parent,
             typename enable_if<
                 (re_std::internal::concat_way<
                      is_const<Held>::value,
                      Views...>::value >= 3),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const iterator& _b
    )
    {
        return ( (_a.m_at.index() < _b.m_at.index())
                 ? static_cast<difference_type>(-_b.after(_a))
                 : _a.after(_b) );
    }

    /**
     * @brief Says how far it is from the end back to an iterator.
     *
     * @param[in] _a  the iterator.
     * @return how many elements, less than 0.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::is_concat_apart<
                       IsConst,
                       Views...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const default_sentinel_t&
    )
    {
        return static_cast<difference_type>(-_a.to_end(number<0>()));
    }

    /**
     * @brief Says how far it is from an iterator to the end.
     *
     * @param[in] _b  the iterator.
     * @return how many elements.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::is_concat_apart<
                       IsConst,
                       Views...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const default_sentinel_t&,
        const iterator& _b
    )
    {
        return _b.to_end(number<0>());
    }

    /**
     * @brief Gives the element, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return what the view's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    typename types::rvalue_reference
    iter_move(
        const iterator& _at
    ) noexcept(
        conjunction<
            re_std::internal::is_moved_nothrow<
                iterator_t<re_std::internal::maybe_const<IsConst, Views> > >...,
            is_nothrow_convertible<
                range_rvalue_reference_t<
                    re_std::internal::maybe_const<IsConst, Views> >,
                typename types::rvalue_reference>...>::value)
    {
        return re_std::visit<typename types::rvalue_reference>(
            re_std::internal::gives_to_move_as<
                typename types::rvalue_reference>(),
            _at.m_at);
    }

    /**
     * @brief Exchanges two elements.
     *
     * @param[in] _a  an iterator to the one.
     * @param[in] _b  an iterator to the other.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (conjunction<
                     is_swappable_with<typename types::reference,
                                       typename types::reference>,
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
    )
    {
        re_std::visit<void>(re_std::internal::exchanges_any(),
                            _a.m_at,
                            _b.m_at);

        return;
    }

private:
    /**
     * @brief Makes one of a view and an iterator into one of its views; goes
     *        on, where that is at its end.
     *
     * @param[in,out] _parent  the view.
     * @param[in]     _number  which of its views.
     * @param[in]     _at      the iterator.
     */
    template<std::size_t Number,
             typename    Iter>
    RE_STD_CONSTEXPR_CPP14
    iterator(
        Parent&                  _parent,
        in_place_index_t<Number> _number,
        Iter                     _at
    )
        : m_parent(re_std::addressof(_parent)),
          m_at(_number, re_std::move(_at))
    {
        satisfy(number<Number>());
    }

    /**
     * @brief Takes over where an iterator of the view is, for one of a const
     *        view.
     *
     * @param[in] _other  where that is.
     * @return the same.
     */
    template<typename    Other,
             std::size_t Number>
    static RE_STD_CONSTEXPR
    place
    taken(
        Other& _other,
        number<Number>
    )
    {
        return ( (_other.index() == Number)
                 ? place(in_place_index_t<Number>(),
                         re_std::move(*re_std::get_if<Number>(&_other)))
                 : taken(_other, number<Number + 1>()) );
    }

    /**
     * @brief The same of the last view.
     *
     * @param[in] _other  where that is.
     * @return the same.
     */
    template<typename Other>
    static RE_STD_CONSTEXPR
    place
    taken(
        Other& _other,
        last
    )
    {
        return place(in_place_index_t<last::value>(),
                     re_std::move(*re_std::get_if<last::value>(&_other)));
    }

    /**
     * @brief Goes into the next view that has an element, where this one is at
     *        its end.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    satisfy(
        number<Number>
    )
    {
        if (*re_std::get_if<Number>(&m_at) ==
            ranges::end(re_std::get<Number>(m_parent->m_views)))
        {
            m_at.template emplace<Number + 1>(
                ranges::begin(re_std::get<Number + 1>(m_parent->m_views)));
            satisfy(number<Number + 1>());
        }

        return;
    }

    /**
     * @brief Stays in the last view.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    satisfy(
        last
    )
    {
        return;
    }

    /**
     * @brief Goes on in the view that it is in.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    step_on(
        number<Number>
    )
    {
        if (m_at.index() == Number)
        {
            ++*re_std::get_if<Number>(&m_at);
            satisfy(number<Number>());
        }
        else
        {
            step_on(number<Number + 1>());
        }

        return;
    }

    /**
     * @brief The same, where it is in the last.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    step_on(
        last
    )
    {
        ++*re_std::get_if<last::value>(&m_at);

        return;
    }

    /**
     * @brief Goes back in the view that it is in, or to the end of the one
     *        before.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    step_back(
        number<Number>
    )
    {
        if (m_at.index() == Number)
        {
            step_back_in(number<Number>());
        }
        else
        {
            step_back(number<Number + 1>());
        }

        return;
    }

    /**
     * @brief The same, where it is in the last.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    step_back(
        last
    )
    {
        step_back_in(number<last::value>());

        return;
    }

    /**
     * @brief Goes back in one of the views, where it is not at its begin.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    step_back_in(
        number<Number>
    )
    {
        if (*re_std::get_if<Number>(&m_at) ==
            ranges::begin(re_std::get<Number>(m_parent->m_views)))
        {
            m_at.template emplace<Number - 1>(
                ranges::end(re_std::get<Number - 1>(m_parent->m_views)));
            step_back_in(number<Number - 1>());
        }
        else
        {
            --*re_std::get_if<Number>(&m_at);
        }

        return;
    }

    /**
     * @brief Goes back in the first view.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    step_back_in(
        number<0>
    )
    {
        --*re_std::get_if<0>(&m_at);

        return;
    }

    /**
     * @brief Goes on by some elements, into the views after this one as well.
     *
     * @param[in] _count  how many elements.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    go_on(
        difference_type _count,
        number<Number>
    )
    {
        if (m_at.index() == Number)
        {
            go_on_in(_count, number<Number>());
        }
        else
        {
            go_on(_count, number<Number + 1>());
        }

        return;
    }

    /**
     * @brief The same, where it is in the last.
     *
     * @param[in] _count  how many elements.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    go_on(
        difference_type _count,
        last
    )
    {
        *re_std::get_if<last::value>(&m_at) += static_cast<iter_difference_t<
            typename variant_alternative<last::value, place>::type> >(_count);

        return;
    }

    /**
     * @brief Goes on in one of the views, and in those after it by what is
     *        left.
     *
     * @param[in] _count  how many elements.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    go_on_in(
        difference_type _count,
        number<Number>
    )
    {
        const difference_type left = static_cast<difference_type>(
            ranges::end(re_std::get<Number>(m_parent->m_views)) -
                *re_std::get_if<Number>(&m_at));

        if (_count < left)
        {
            *re_std::get_if<Number>(&m_at) += static_cast<iter_difference_t<
                typename variant_alternative<Number, place>::type> >(_count);
        }
        else
        {
            m_at.template emplace<Number + 1>(
                ranges::begin(re_std::get<Number + 1>(m_parent->m_views)));
            go_on_in(static_cast<difference_type>(_count - left),
                     number<Number + 1>());
        }

        return;
    }

    /**
     * @brief Goes on in the last view.
     *
     * @param[in] _count  how many elements.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    go_on_in(
        difference_type _count,
        last
    )
    {
        *re_std::get_if<last::value>(&m_at) += static_cast<iter_difference_t<
            typename variant_alternative<last::value, place>::type> >(_count);

        return;
    }

    /**
     * @brief Goes back by some elements, into the views before this one as
     *        well.
     *
     * @param[in] _count  how many elements.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    go_back(
        difference_type _count,
        number<Number>
    )
    {
        if (m_at.index() == Number)
        {
            go_back_in(_count, number<Number>());
        }
        else
        {
            go_back(_count, number<Number + 1>());
        }

        return;
    }

    /**
     * @brief The same, where it is in the last.
     *
     * @param[in] _count  how many elements.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    go_back(
        difference_type _count,
        last
    )
    {
        go_back_in(_count, number<last::value>());

        return;
    }

    /**
     * @brief Goes back in one of the views, and in those before it by what is
     *        left.
     *
     * @param[in] _count  how many elements.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR_CPP14
    void
    go_back_in(
        difference_type _count,
        number<Number>
    )
    {
        const difference_type passed = static_cast<difference_type>(
            *re_std::get_if<Number>(&m_at) -
                ranges::begin(re_std::get<Number>(m_parent->m_views)));

        if (_count <= passed)
        {
            *re_std::get_if<Number>(&m_at) -= static_cast<iter_difference_t<
                typename variant_alternative<Number, place>::type> >(_count);
        }
        else
        {
            m_at.template emplace<Number - 1>(
                ranges::end(re_std::get<Number - 1>(m_parent->m_views)));
            go_back_in(static_cast<difference_type>(_count - passed),
                       number<Number - 1>());
        }

        return;
    }

    /**
     * @brief Goes back in the first view.
     *
     * @param[in] _count  how many elements.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    go_back_in(
        difference_type _count,
        number<0>
    )
    {
        *re_std::get_if<0>(&m_at) -= static_cast<iter_difference_t<
            typename variant_alternative<0, place>::type> >(_count);

        return;
    }

    /**
     * @brief Says how far this one is after another, that is in the same view
     *        or in one before.
     *
     * @param[in] _other  the other one.
     * @return how many elements.
     */
    RE_STD_CONSTEXPR
    difference_type
    after(
        const iterator& _other
    ) const
    {
        return static_cast<difference_type>(
            passed(number<0>()) - _other.passed(number<0>()));
    }

    /**
     * @brief Says how many elements come before it.
     *
     * @return how many.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR
    difference_type
    passed(
        number<Number>
    ) const
    {
        return ( (m_at.index() == Number)
                 ? static_cast<difference_type>(
                       *re_std::get_if<Number>(&m_at) -
                       ranges::begin(re_std::get<Number>(m_parent->m_views)))
                 : static_cast<difference_type>(
               passed(number<Number + 1>()) +
               static_cast<difference_type>(ranges::ssize(
                   re_std::get<Number>(m_parent->m_views)))) );
    }

    /**
     * @brief The same, where it is in the last.
     *
     * @return how many.
     */
    RE_STD_CONSTEXPR
    difference_type
    passed(
        last
    ) const
    {
        return static_cast<difference_type>(
            *re_std::get_if<last::value>(&m_at) -
                ranges::begin(re_std::get<last::value>(m_parent->m_views)));
    }

    /**
     * @brief Says how many elements are left.
     *
     * @return how many.
     */
    template<std::size_t Number>
    RE_STD_CONSTEXPR
    difference_type
    to_end(
        number<Number>
    ) const
    {
        return ( (m_at.index() == Number)
                 ? static_cast<difference_type>(
                       static_cast<difference_type>(
                           ranges::end(re_std::get<Number>(m_parent->m_views)) -
                               *re_std::get_if<Number>(&m_at)) +
                       sizes_from(number<Number + 1>()))
                 : to_end(number<Number + 1>()) );
    }

    /**
     * @brief The same, where it is in the last.
     *
     * @return how many.
     */
    RE_STD_CONSTEXPR
    difference_type
    to_end(
        last
    ) const
    {
        return static_cast<difference_type>(
            ranges::end(re_std::get<last::value>(m_parent->m_views)) -
                *re_std::get_if<last::value>(&m_at));
    }

    /**
     * @brief Adds the sizes of the views, from a number on.
     *
     * @return the sum.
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
                ranges::ssize(re_std::get<Number>(m_parent->m_views))) +
            sizes_from(number<Number + 1>()));
    }

    /**
     * @brief The same of no view.
     *
     * @return 0.
     */
    RE_STD_CONSTEXPR
    difference_type
    sizes_from(
        number<sizeof...(Views)>
    ) const
    {
        return static_cast<difference_type>(0);
    }

    /**
     * @brief Says whether it is at the end of the last view.
     *
     * @return true if it is.
     */
    RE_STD_CONSTEXPR
    bool
    is_at_end() const
    {
        return ( (m_at.index() == last::value) &&
                 (static_cast<bool>(
                      *re_std::get_if<last::value>(&m_at) ==
                      ranges::end(
                          re_std::get<last::value>(m_parent->m_views)))) );
    }

    Parent* m_parent;
    place   m_at;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename... Ranges>
concat_view(
    Ranges&&...
) -> concat_view<views::all_t<Ranges>...>;

#endif

}  // ranges

using ranges::concat_view;

namespace internal
{

    // are_concatenated
    //   trait: whether a view is made of each of some ranges, and their
    // elements are given as one type.
    template<bool        AreViews,
             typename... Ranges>
    struct are_concatenated
        : false_type
    {};

    // are_concatenated<true, Ranges...>
    //   trait: asks.
    template<typename... Ranges>
    struct are_concatenated<true, Ranges...>
        : is_concatable<ranges::views::all_t<Ranges>...>
    {};

    // concat_fn
    //   struct: views::concat.
    struct concat_fn
    {
        /**
         * @brief Makes a view of one range: that.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<are_zippable<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::views::all_t<Range>
        operator()(
            Range&& _range
        ) const
        {
            return ranges::views::all(re_std::forward<Range>(_range));
        }

        /**
         * @brief Makes a view of the elements of some ranges, one range after
         *        the other.
         *
         * @param[in] _range   the first range, forwarded.
         * @param[in] _next    the second.
         * @param[in] _others  the others.
         * @return the view.
         */
        template<typename    Range,
                 typename    Next,
                 typename... Others,
                 typename enable_if<
                     are_concatenated<
                         are_zippable<Range, Next, Others...>::value,
                         Range,
                         Next,
                         Others...>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::concat_view<ranges::views::all_t<Range>,
                            ranges::views::all_t<Next>,
                            ranges::views::all_t<Others>...>
        operator()(
            Range&&     _range,
            Next&&      _next,
            Others&&... _others
        ) const
        {
            return ranges::concat_view<ranges::views::all_t<Range>,
                                       ranges::views::all_t<Next>,
                                       ranges::views::all_t<Others>...>(
                ranges::views::all(re_std::forward<Range>(_range)),
                ranges::views::all(re_std::forward<Next>(_next)),
                ranges::views::all(re_std::forward<Others>(_others))...);
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // concat
    //   object: makes a view of the elements of some ranges, one range after
    // the other.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::concat_fn concat{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CONCAT_VIEW_HPP
