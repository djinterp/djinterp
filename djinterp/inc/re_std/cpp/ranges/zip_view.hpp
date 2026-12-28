/*******************************************************************************
* djinterp [re_std]                                                 zip_view.hpp
*
* zip_view, and views::zip:
*   The elements of some ranges at once, as tuples of what each gives, as far as
* the shortest goes (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::zip_view and re_std::views::zip,
* part of re_std's <ranges>; it needs C++11 or later:
*
*     for (auto one : re_std::views::zip(names, ages)) { ... }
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
* path:      /inc/re_std/cpp/ranges/zip_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ZIP_VIEW_HPP
#define RE_STD_RANGES_ZIP_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"   // compares_equal, is_copyable
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/iterator_checks.hpp"  // is_sentinel_for and its kin
#include "../tuple/tuple.hpp"               // tuple
#include "../tuple/tuple_common_reference.hpp"  // common_reference of two
#include "../tuple/tuple_compare.hpp"       // comparisons of two
#include "../tuple/tuple_compare_three_way.hpp"  // <=> of two
#include "../tuple/tuple_swap.hpp"          // swap of two
#include "../type_traits/type_traits.hpp"   // conditional, enable_if, is_...
#include "../utility/forward.hpp"           // forward
#include "../utility/make_integer_sequence.hpp"  // index_sequence_for
#include "../utility/move.hpp"              // move
#include "./all.hpp"                        // views::all
#include "./empty_view.hpp"                 // empty_view
#include "./enable_borrowed_range.hpp"      // enable_borrowed_range
#include "./iterator_t.hpp"                 // iterator_t
#include "./many_ranges.hpp"                // each_view, made_of_parts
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


namespace re_std
{

namespace internal
{

    // are_zipped_common
    //   trait: whether what steps through some ranges at once has an iterator
    // for its end: where it does not go backwards, or their sizes are known, or
    // there is one range.
    template<bool        IsConst,
             typename... Views>
    struct are_zipped_common
        : integral_constant<
              bool,
              ( ( (each_view<IsConst, Views...>::are_common::value) &&
                  ( (sizeof...(Views) == 1) ||
                    (!each_view<IsConst,
                                Views...>::are_bidirectional::value) ) ) ||
                ( (each_view<IsConst, Views...>::are_random_access::value) &&
                  (each_view<IsConst, Views...>::are_sized::value) ) )>
    {};

    // least_size
    //   struct: gives the least of some sizes.
    template<typename Size>
    struct least_size
    {
        /**
         * @brief Remembers a size, where it is less.
         *
         * @param[in] _range  the range that has it.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        void
        operator()(
            Range& _range
        )
        {
            const Size size = static_cast<Size>(ranges::size(_range));

            if ( (!m_is_set) ||
                 (size < m_size) )
            {
                m_size   = size;
                m_is_set = true;
            }

            return;
        }

        Size m_size;
        bool m_is_set;
    };

    // zip_access
    //   struct: gives the iterators that an iterator of a zip_view goes by, to
    // zip_transform_view.
    struct zip_access
    {
        /**
         * @brief Gives them.
         *
         * @param[in] _at  the iterator.
         * @return a tuple of them.
         */
        template<typename Iter>
        static RE_STD_CONSTEXPR
        const typename Iter::iterators&
        of(
            const Iter& _at
        ) RE_STD_NOEXCEPT
        {
            return _at.m_current;
        }
    };

}  // internal

namespace ranges
{

// zip_view
//   class: the elements of some Views at once, as tuples of what each gives, as
// far as the shortest goes.
template<typename... Views>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((sizeof...(Views) > 0) &&
              (conjunction<re_std::internal::is_view<Views>...,
                           re_std::internal::is_input_range<Views>...>::value))
#endif
class zip_view
    : public view_interface<zip_view<Views...> >
{
    static_assert(
        ( (sizeof...(Views) > 0)                              &&
          (conjunction<re_std::internal::is_view<Views>...,
                       re_std::internal::is_input_range<Views>...>::value) ),
        "re_std::ranges::zip_view: it is made of views, of one at least");

    template<bool IsConst>
    class iterator;

    template<bool IsConst>
    class sentinel;

public:
    // the views are made of nothing where each can be
    zip_view() = default;

    /**
     * @brief Makes one of some views.
     *
     * @param[in] _views  the views.
     */
    RE_STD_CONSTEXPR explicit
    zip_view(
        Views... _views
    )
        : m_views(re_std::move(_views)...)
    {}

    /**
     * @brief Gives an iterator to the first elements.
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
        typedef typename iterator<false>::iterators all;

        return iterator<false>(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_begin(), m_views));
    }

    /**
     * @brief Gives an iterator to the first elements of a const one.
     *
     * @return the iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (re_std::internal::each_view<
                       true,
                       Views...>::are_ranges::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<( (IsAsked) && (true) )>
    begin() const
    {
        typedef typename iterator<true>::iterators all;

        return iterator<true>(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_begin(), m_views));
    }

    /**
     * @brief Gives the end, as an iterator, where the ranges go on in steps of
     *        any size.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                                               &&
                   (!re_std::internal::are_simple_views<Views...>::value)  &&
                   (re_std::internal::are_zipped_common<
                       false,
                       Views...>::value)                                   &&
                   (re_std::internal::each_view<
                       false,
                       Views...>::are_random_access::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (IsAsked) && (false) )>
    end()
    {
        return (begin() + static_cast<
                               iter_difference_t<iterator<false> > >(size()));
    }

    /**
     * @brief Gives the end, as an iterator, where each range has one.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                                               &&
                   (!re_std::internal::are_simple_views<Views...>::value)  &&
                   (re_std::internal::are_zipped_common<
                       false,
                       Views...>::value)                                   &&
                   (!re_std::internal::each_view<
                       false,
                       Views...>::are_random_access::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (IsAsked) && (false) )>
    end()
    {
        typedef typename iterator<false>::iterators all;

        return iterator<false>(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_end(), m_views));
    }

    /**
     * @brief Gives the end, where there is no iterator for it.
     *
     * @return a sentinel.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                                               &&
                   (!re_std::internal::are_simple_views<Views...>::value)  &&
                   (!re_std::internal::are_zipped_common<
                       false,
                       Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel<( (IsAsked) && (false) )>
    end()
    {
        typedef typename sentinel<false>::ends all;

        return sentinel<false>(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_end(), m_views));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the ranges go
     *        on in steps of any size.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                          &&
                   (re_std::internal::each_view<
                       true,
                       Views...>::are_ranges::value)  &&
                   (re_std::internal::are_zipped_common<
                       true,
                       Views...>::value)              &&
                   (re_std::internal::each_view<
                       true,
                       Views...>::are_random_access::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<( (IsAsked) && (true) )>
    end() const
    {
        return (begin() + static_cast<
                               iter_difference_t<iterator<true> > >(size()));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where each range has
     *        one.
     *
     * @return an iterator.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                          &&
                   (re_std::internal::each_view<
                       true,
                       Views...>::are_ranges::value)  &&
                   (re_std::internal::are_zipped_common<
                       true,
                       Views...>::value)              &&
                   (!re_std::internal::each_view<
                       true,
                       Views...>::are_random_access::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<( (IsAsked) && (true) )>
    end() const
    {
        typedef typename iterator<true>::iterators all;

        return iterator<true>(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_end(), m_views));
    }

    /**
     * @brief Gives the end of a const one, where there is no iterator for it.
     *
     * @return a sentinel.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked)                          &&
                   (re_std::internal::each_view<
                       true,
                       Views...>::are_ranges::value)  &&
                   (!re_std::internal::are_zipped_common<
                       true,
                       Views...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel<( (IsAsked) && (true) )>
    end() const
    {
        typedef typename sentinel<true>::ends all;

        return sentinel<true>(re_std::internal::made_of_parts<all>(
            re_std::internal::gives_end(), m_views));
    }

    /**
     * @brief Says how many elements there are: as many as the shortest has.
     *
     * @return how many.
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
                Views> >...>::type>::type number;

        re_std::internal::least_size<number> least = { 0, false };

        re_std::internal::with_each_part(least, m_views);

        return least.m_size;
    }

    /**
     * @brief Says how many elements there are, of a const one: as many as the
     *        shortest has.
     *
     * @return how many.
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
                Views> >...>::type>::type number;

        re_std::internal::least_size<number> least = { 0, false };

        re_std::internal::with_each_part(least, m_views);

        return least.m_size;
    }

private:
    tuple<Views...> m_views;
};

// zip_view::iterator
//   class: an iterator of the view: the iterators of all.
template<typename... Views>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((sizeof...(Views) > 0) &&
              (conjunction<re_std::internal::is_view<Views>...,
                           re_std::internal::is_input_range<Views>...>::value))
#endif
template<bool IsConst>
class zip_view<Views...>::iterator
    : public re_std::internal::category_member<
          re_std::internal::each_view<
              IsConst, Views...>::are_forward::value,
          re_std::internal::input_category>
{
    // checks
    //   type: what all of the views are.
    typedef re_std::internal::each_view<IsConst, Views...> checks;

    friend struct re_std::internal::zip_access;

    template<bool>
    friend class iterator;

    friend zip_view;

    template<bool>
    friend class sentinel;

public:
    // iterator_concept
    //   type: how it goes: as all of the views do.
    typedef typename re_std::internal::parts_tag<
        IsConst,
        Views...>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef tuple<
        range_value_t<re_std::internal::maybe_const<IsConst, Views> >...>
        value_type;
    typedef typename common_type<
        range_difference_t<
            re_std::internal::maybe_const<IsConst, Views> >...>::type
        difference_type;
    typedef tuple<
        range_reference_t<re_std::internal::maybe_const<IsConst, Views> >...>
        reference;
    typedef void pointer;

    // iterators
    //   type: those that it goes by.
    typedef tuple<iterator_t<
        re_std::internal::maybe_const<IsConst, Views> >...> iterators;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = iterators,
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
        : m_current(re_std::move(_other.m_current))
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
     * @brief Goes to the next elements.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        re_std::internal::with_each_part(re_std::internal::goes_on(),
                                         m_current);

        return *this;
    }

    /**
     * @brief Goes to the next elements.
     *
     * @return one that is where this one was.
     */
    template<typename Held = checks,
             typename enable_if<Held::are_forward::value,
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
    template<typename Held = checks,
             typename enable_if<!Held::are_forward::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_bidirectional::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        re_std::internal::with_each_part(re_std::internal::goes_back(),
                                         m_current);

        return *this;
    }

    /**
     * @brief Goes back to the element before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = checks,
             typename enable_if<Held::are_bidirectional::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator+=(
        difference_type _count
    )
    {
        re_std::internal::goes_by<difference_type, false> step = { _count };

        re_std::internal::with_each_part(step, m_current);

        return *this;
    }

    /**
     * @brief Goes back by some elements.
     *
     * @param[in] _count  how many; on, where it is less than 0.
     * @return *this.
     */
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator-=(
        difference_type _count
    )
    {
        re_std::internal::goes_by<difference_type, true> step = { _count };

        re_std::internal::with_each_part(step, m_current);

        return *this;
    }

    /**
     * @brief Gives an element by its distance.
     *
     * @param[in] _count  the distance.
     * @return what the iterator there gives.
     */
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    reference
    operator[](
        difference_type _count
    ) const
    {
        return re_std::internal::made_of_parts<reference>(
            re_std::internal::gives_element_at<difference_type>{ _count },
            m_current);
    }

    /**
     * @brief Gives an iterator some elements on.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
        return is_same_as(_a, _b, typename checks::are_bidirectional());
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
     * @brief Says whether an iterator comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
    template<typename Held = checks,
             typename enable_if<Held::are_random_access::value,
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
     * @brief Says how far two iterators are apart: by the two that are the
     *        least.
     *
     * @param[in] _a  the one that is reached.
     * @param[in] _b  the one that is begun at.
     * @return how many elements.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (conjunction<re_std::internal::is_sized_sentinel_for<
                       iterator_t<
                           re_std::internal::maybe_const<IsConst, Views> >,
                       iterator_t<re_std::internal::maybe_const<
                           IsConst,
                           Views> > >...>::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    difference_type
    operator-(
        const iterator& _a,
        const iterator& _b
    )
    {
        return re_std::internal::least_apart<difference_type>(
            _a.m_current,
            _b.m_current,
            index_sequence_for<Views...>());
    }

    /**
     * @brief Gives the elements, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return a tuple of what each iterator's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    tuple<range_rvalue_reference_t<
        re_std::internal::maybe_const<IsConst, Views> >...>
    iter_move(
        const iterator& _at
    ) noexcept(
        conjunction<
            re_std::internal::is_moved_nothrow<
                iterator_t<re_std::internal::maybe_const<IsConst, Views> > >...,
            is_nothrow_move_constructible<
                range_rvalue_reference_t<re_std::internal::maybe_const<
                    IsConst,
                    Views> > >...>::value)
    {
        typedef tuple<range_rvalue_reference_t<
            re_std::internal::maybe_const<IsConst, Views> >...> given;

        return re_std::internal::made_of_parts<given>(
            re_std::internal::gives_to_move(), _at.m_current);
    }

    /**
     * @brief Exchanges what two iterators are at, range by range.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     */
    template<bool IsAsked = true,
             typename enable_if<
                 ( (IsAsked) &&
                   (conjunction<re_std::internal::is_indirectly_swappable<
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
        conjunction<re_std::internal::is_swapped_nothrow<
                       iterator_t<re_std::internal::maybe_const<
                           IsConst,
                           Views> > >...>::value)
    {
        re_std::internal::with_each_two(re_std::internal::exchanges(),
                                        _a.m_current,
                                        _b.m_current,
                                        index_sequence_for<Views...>());

        return;
    }

private:
    /**
     * @brief Makes one of the iterators of the views.
     *
     * @param[in] _current  a tuple of them.
     */
    RE_STD_CONSTEXPR explicit
    iterator(
        iterators _current
    )
        : m_current(re_std::move(_current))
    {}

    /**
     * @brief Compares all: where one goes backwards too, the ends of two may be
     *        apart.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if all are equal.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    bool
    is_same_as(
        const iterator& _a,
        const iterator& _b,
        true_type
    )
    {
        return static_cast<bool>(_a.m_current == _b.m_current);
    }

    /**
     * @brief Compares each: the end is where one of the ranges ends.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if one is equal.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    bool
    is_same_as(
        const iterator& _a,
        const iterator& _b,
        false_type
    )
    {
        return re_std::internal::any_parts_equal(_a.m_current, _b.m_current);
    }

    iterators m_current;
};

// zip_view::sentinel
//   class: the end, where that is no iterator: the ends of all.
template<typename... Views>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((sizeof...(Views) > 0) &&
              (conjunction<re_std::internal::is_view<Views>...,
                           re_std::internal::is_input_range<Views>...>::value))
#endif
template<bool IsConst>
class zip_view<Views...>::sentinel
{
    template<bool>
    friend class sentinel;

    friend zip_view;

public:
    // ends
    //   type: the ends of the views.
    typedef tuple<
        sentinel_t<re_std::internal::maybe_const<IsConst, Views> >...> ends;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = ends,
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
                   (conjunction<is_convertible<
                       sentinel_t<Views>,
                       sentinel_t<re_std::internal::maybe_const<
                           IsConst,
                           Views> > >...>::value) ),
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
     * @return true if one of the ranges ends there.
     */
    template<bool OtherConst,
             typename enable_if<
                 conjunction<re_std::internal::is_sentinel_for<
                     sentinel_t<re_std::internal::maybe_const<IsConst, Views> >,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         Views> > >...>::value,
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
     * @return true if one of the ranges ends there.
     */
    template<bool OtherConst,
             typename enable_if<
                 conjunction<re_std::internal::is_sentinel_for<
                     sentinel_t<re_std::internal::maybe_const<IsConst, Views> >,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         Views> > >...>::value,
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
                 conjunction<re_std::internal::is_sentinel_for<
                     sentinel_t<re_std::internal::maybe_const<IsConst, Views> >,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         Views> > >...>::value,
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
                 conjunction<re_std::internal::is_sentinel_for<
                     sentinel_t<re_std::internal::maybe_const<IsConst, Views> >,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         Views> > >...>::value,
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
                 conjunction<re_std::internal::is_sized_sentinel_for<
                     sentinel_t<re_std::internal::maybe_const<IsConst, Views> >,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         Views> > >...>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    typename common_type<
        range_difference_t<
            re_std::internal::maybe_const<OtherConst, Views> >...>::type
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
                 conjunction<re_std::internal::is_sized_sentinel_for<
                     sentinel_t<re_std::internal::maybe_const<IsConst, Views> >,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         Views> > >...>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    typename common_type<
        range_difference_t<
            re_std::internal::maybe_const<OtherConst, Views> >...>::type
    operator-(
        const iterator<OtherConst>& _a,
        const sentinel&             _b
    )
    {
        return -(_b - _a);
    }

private:
    /**
     * @brief Makes one of the ends of the views.
     *
     * @param[in] _end  a tuple of them.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        ends _end
    )
        : m_end(re_std::move(_end))
    {}

    /**
     * @brief Says whether an iterator is where one of the ranges ends.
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
        return re_std::internal::any_parts_equal(_at.m_current, m_end);
    }

    /**
     * @brief Says how far it is from an iterator to where the first of the
     *        ranges ends.
     *
     * @param[in] _at  the iterator.
     * @return how many elements.
     */
    template<bool OtherConst>
    RE_STD_CONSTEXPR_CPP14
    typename iterator<OtherConst>::difference_type
    from(
        const iterator<OtherConst>& _at
    ) const
    {
        return re_std::internal::least_apart<
            typename iterator<OtherConst>::difference_type>(
            m_end,
            _at.m_current,
            index_sequence_for<Views...>());
    }

    ends m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename... Ranges>
zip_view(
    Ranges&&...
) -> zip_view<views::all_t<Ranges>...>;

#endif

}  // ranges

using ranges::zip_view;

// enable_borrowed_range<zip_view<Views...> >
//   trait: where all of the views say so.
template<typename... Views>
struct enable_borrowed_range<ranges::zip_view<Views...> >
    : conjunction<internal::is_borrowing<Views>...>
{};

namespace internal
{

    // are_zippable
    //   trait: whether a view is made of each of some ranges, and they are
    // read.
    template<typename... Ranges>
    struct are_zippable
        : conjunction<is_viewable_range<Ranges>...,
                      is_input_range<Ranges>...>
    {};

    // zip_fn
    //   struct: views::zip.
    struct zip_fn
    {
        /**
         * @brief Makes a view of nothing: of no ranges.
         *
         * @return the view.
         */
        RE_STD_CONSTEXPR
        ranges::empty_view<tuple<> >
        operator()() const RE_STD_NOEXCEPT
        {
            return ranges::empty_view<tuple<> >();
        }

        /**
         * @brief Makes a view of the elements of some ranges at once.
         *
         * @param[in] _range   the first range, forwarded.
         * @param[in] _others  the others.
         * @return the view.
         */
        template<typename    Range,
                 typename... Others,
                 typename enable_if<are_zippable<Range, Others...>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::zip_view<ranges::views::all_t<Range>,
                         ranges::views::all_t<Others>...>
        operator()(
            Range&&     _range,
            Others&&... _others
        ) const
        {
            return ranges::zip_view<ranges::views::all_t<Range>,
                                    ranges::views::all_t<Others>...>(
                ranges::views::all(re_std::forward<Range>(_range)),
                ranges::views::all(re_std::forward<Others>(_others))...);
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // zip
    //   object: makes a view of the elements of some ranges at once.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::zip_fn zip{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ZIP_VIEW_HPP
