/*******************************************************************************
* djinterp [re_std]                                                iota_view.hpp
*
* iota_view, views::iota and views::indices:
*   The values from one on, up to a bound or without an end: integers,
* iterators, and whatever else ++ goes on from. views::indices(n) are the
* integers from 0 up to n (C++26).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::iota_view and re_std::views::iota,
* part of re_std's <ranges>; it needs C++11 or later:
*
*     for (int i : re_std::views::iota(0, 10)) { ... }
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
* path:      /inc/re_std/cpp/ranges/iota_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_IOTA_VIEW_HPP
#define RE_STD_RANGES_IOTA_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"     // compares_equal, is_copyable
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../iterator/unreachable_sentinel.hpp"  // unreachable_sentinel_t
#include "../type_traits/integers_by_size.hpp"  // signed_of_size
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./enable_borrowed_range.hpp"        // enable_borrowed_range
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace internal
{

    // wider_integer
    //   trait: a signed integer of more bits than an Integer, or of as many
    // where there is none of more.
    template<typename Integer>
    struct wider_integer
        : conditional<
              (sizeof(Integer) < sizeof(short)),
              short,
              typename conditional<
                  (sizeof(Integer) < sizeof(int)),
                  int,
                  typename conditional<
                      (sizeof(Integer) < sizeof(long)),
                      long,
                      typename conditional<
                          (sizeof(Integer) <= sizeof(long long)),
                          long long,
                          typename signed_of_size<
                              sizeof(Integer)>::type>::type>::type>::type>
    {};

    // iota_difference
    //   trait: the type of the distance between two values that are counted:
    // the iterator's own, for what is no integer; a wider one, for an integer.
    template<typename Value,
             bool     IsInteger = is_integral<Value>::value>
    struct iota_difference
    {
        // type
        //   type: that.
        typedef iter_difference_t<Value> type;
    };

    // iota_difference<Value, true>
    //   trait: that of an integer.
    template<typename Value>
    struct iota_difference<Value, true>
        : wider_integer<Value>
    {};

    // iota_goes_back
    //   trait: whether a value is stepped back from as an iterator is.
    template<typename Value,
             typename = void>
    struct iota_goes_back
        : false_type
    {};

    // iota_goes_back<Value, void_t<...>>
    //   trait: asks what the decrement gives.
    template<typename Value>
    struct iota_goes_back<
        Value,
        void_t<decltype(--re_std::declval<Value&>()),
               decltype(re_std::declval<Value&>()--)> >
        : conjunction<
              is_incrementable<Value>,
              is_same<decltype(--re_std::declval<Value&>()), Value&>,
              is_same<decltype(re_std::declval<Value&>()--), Value> >
    {};

    // iota_goes_far
    //   trait: whether a value is moved by a distance in one step.
    template<typename Value,
             typename = void>
    struct iota_goes_far
        : false_type
    {};

    // iota_goes_far<Value, void_t<...>>
    //   trait: asks what +=, -=, + and - give.
    template<typename Value>
    struct iota_goes_far<
        Value,
        void_t<decltype(re_std::declval<Value&>() +=
                            re_std::declval<const typename
                                iota_difference<Value>::type&>()),
               decltype(re_std::declval<Value&>() -=
                            re_std::declval<const typename
                                iota_difference<Value>::type&>()),
               decltype(Value(re_std::declval<const Value&>() +
                              re_std::declval<const typename
                                  iota_difference<Value>::type&>())),
               decltype(Value(re_std::declval<const Value&>() -
                              re_std::declval<const typename
                                  iota_difference<Value>::type&>())),
               decltype(re_std::declval<const Value&>() -
                        re_std::declval<const Value&>())> >
        : conjunction<
              iota_goes_back<Value>,
              is_totally_ordered<Value>,
              is_convertible<decltype(re_std::declval<const Value&>() -
                                      re_std::declval<const Value&>()),
                             typename iota_difference<Value>::type> >
    {};

    // iota_tells_size
    //   trait: whether how far it is from a value to a bound is there at once.
    template<typename Value,
             typename Bound>
    struct iota_tells_size
        : disjunction<
              conjunction<is_same<Value, Bound>, iota_goes_far<Value> >,
              conjunction<is_integral<Value>,
                          is_integral<Bound>,
                          negation<is_same<Bound, bool> > >,
              is_sized_sentinel_for<Bound, Value> >
    {};

    // iota_concept
    //   trait: how an iterator over values goes, as std's tag.
    template<typename Value>
    struct iota_concept
        : conditional<
              iota_goes_far<Value>::value,
              std_random_access_tag,
              typename conditional<
                  iota_goes_back<Value>::value,
                  std_bidirectional_tag,
                  typename conditional<is_incrementable<Value>::value,
                                       std_forward_tag,
                                       std_input_tag>::type>::type>
    {};

    /**
     * @brief Gives an integer that is not less than 0 by its unsigned type.
     *
     * @param[in] _number  the number.
     * @return the same.
     */
    template<typename Integer>
    RE_STD_CONSTEXPR_INLINE
    typename make_unsigned<Integer>::type
    as_unsigned(
        Integer _number
    ) RE_STD_NOEXCEPT
    {
        return static_cast<typename make_unsigned<Integer>::type>(_number);
    }

}  // internal

namespace ranges
{

// iota_view
//   class: the values from one on, each the one after the last, up to a Bound,
// or without an end.
template<typename Value,
         typename Bound = unreachable_sentinel_t>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_weakly_incrementable<
                   Value>::value)                               &&
              (re_std::internal::is_copyable<Value>::value)     &&
              (re_std::internal::is_semiregular<Bound>::value)  &&
              (re_std::internal::compares_equal<Value,
                                                Bound>::value))
#endif
class iota_view
    : public view_interface<iota_view<Value, Bound> >
{
    static_assert(
        ( (re_std::internal::is_weakly_incrementable<Value>::value)  &&
          (re_std::internal::is_copyable<Value>::value)              &&
          (re_std::internal::is_semiregular<Bound>::value) ),
        "re_std::ranges::iota_view: its values are what ++ goes on from, and "
        "its bound is what they are compared with");

    class iterator;
    class sentinel;

    // end_type
    //   type: what end() gives.
    typedef typename conditional<
        is_same<Value, Bound>::value,
        iterator,
        typename conditional<
            is_same<Bound, unreachable_sentinel_t>::value,
            unreachable_sentinel_t,
            sentinel>::type>::type end_type;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = Value,
             typename Other = Bound,
             typename enable_if<
                 ( (is_default_constructible<Held>::value) &&
                   (is_default_constructible<Other>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iota_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_value(),
          m_bound()
    {}

    /**
     * @brief Makes one without an end.
     *
     * @param[in] _value  the first value.
     */
    RE_STD_CONSTEXPR explicit
    iota_view(
        Value _value
    )
        : m_value(re_std::move(_value)),
          m_bound()
    {}

    /**
     * @brief Makes one of a value and a bound.
     *
     * @param[in] _value  the first value.
     * @param[in] _bound  the first that is not in it, or what is equal to that.
     */
    RE_STD_CONSTEXPR explicit
    iota_view(
        typename type_identity<Value>::type _value,
        typename type_identity<Bound>::type _bound
    )
        : m_value(re_std::move(_value)),
          m_bound(re_std::move(_bound))
    {}

    /**
     * @brief Makes one of two iterators, or of an iterator and the end, of
     *        another.
     *
     * @param[in] _first  the iterator.
     * @param[in] _last   the end.
     */
    RE_STD_CONSTEXPR explicit
    iota_view(
        const iterator& _first,
        const end_type& _last
    )
        : m_value(_first.m_value),
          m_bound(bound_of(_last))
    {}

    /**
     * @brief Gives an iterator to the first value.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    iterator
    begin() const
    {
        return iterator(m_value);
    }

    /**
     * @brief Gives the end, as an iterator, where the bound is of the type of
     *        the values.
     *
     * @return an iterator.
     */
    template<typename Held = Bound,
             typename enable_if<is_same<Held, Value>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator
    end() const
    {
        return iterator(m_bound);
    }

    /**
     * @brief Gives the end, where the bound is of another type.
     *
     * @return a sentinel.
     */
    template<typename Held = Bound,
             typename enable_if<
                 ( (!is_same<Held, Value>::value) &&
                   (!is_same<Held, unreachable_sentinel_t>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel
    end() const
    {
        return sentinel(m_bound);
    }

    /**
     * @brief Says that there is no end.
     *
     * @return what no iterator reaches.
     */
    template<typename Held = Bound,
             typename enable_if<
                 is_same<Held, unreachable_sentinel_t>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    unreachable_sentinel_t
    end() const
    {
        return unreachable_sentinel_t();
    }

    /**
     * @brief Says whether there is no value.
     *
     * @return true if there is none.
     */
    RE_STD_CONSTEXPR
    bool
    empty() const
    {
        return static_cast<bool>(m_value == m_bound);
    }

    /**
     * @brief Says how many values there are.
     *
     * @return how many.
     */
    template<typename Held = Bound,
             typename enable_if<
                 re_std::internal::iota_tells_size<Value, Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<
        typename common_type<
            typename re_std::internal::iota_difference<Value>::type,
            typename re_std::internal::iota_difference<
                Held>::type>::type>::type
    size() const
    {
        return static_cast<
            typename make_unsigned<
                typename common_type<
                    typename re_std::internal::iota_difference<Value>::type,
                    typename re_std::internal::iota_difference<
                        Held>::type>::type>::type>(
                size_by(integral_constant<
                            bool,
                            ( (is_integral<Value>::value) &&
                              (is_integral<Held>::value) )>()));
    }

private:
    /**
     * @brief Gives the bound that an iterator stands at.
     *
     * @param[in] _last  the iterator.
     * @return the bound.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    Bound
    bound_of(
        const iterator& _last
    )
    {
        return _last.m_value;
    }

    /**
     * @brief Gives the bound of an end.
     *
     * @param[in] _last  the end.
     * @return the bound.
     */
    static RE_STD_CONSTEXPR
    Bound
    bound_of(
        const sentinel& _last
    )
    {
        return _last.m_bound;
    }

    /**
     * @brief Gives the bound that is none.
     *
     * @return the bound.
     */
    template<typename Held = Bound,
             typename enable_if<
                 is_same<Held, unreachable_sentinel_t>::value,
                 int>::type = 0>
    static RE_STD_CONSTEXPR
    Bound
    bound_of(
        const unreachable_sentinel_t&
    )
    {
        return Bound();
    }

    /**
     * @brief Counts integers, of whichever sign, without going beyond their
     *        range.
     *
     * @return how many.
     */
    template<typename Held = Bound>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<
        typename common_type<Value, Held>::type>::type
    size_by(
        true_type
    ) const
    {
        typedef typename make_unsigned<
            typename common_type<Value, Held>::type>::type size_type;

        return ( (m_value < 0)
                 ? ( (m_bound < 0)
                     ? static_cast<size_type>(size_type(0) -
                                              static_cast<size_type>(m_value)) -
                       static_cast<size_type>(size_type(0) -
                                              static_cast<size_type>(m_bound))
                     : static_cast<size_type>(m_bound) +
                       static_cast<size_type>(size_type(0) -
                                              static_cast<size_type>(m_value)) )
                 : static_cast<size_type>(m_bound) -
                     static_cast<size_type>(m_value) );
    }

    /**
     * @brief Counts by the distance.
     *
     * @return how many.
     */
    template<typename Held = Bound>
    RE_STD_CONSTEXPR
    decltype(re_std::declval<const Held&>() -
             re_std::declval<const Value&>())
    size_by(
        false_type
    ) const
    {
        return (m_bound - m_value);
    }

    Value m_value;
    RE_STD_NO_UNIQUE_ADDRESS Bound m_bound;
};

// iota_view::iterator
//   class: an iterator over the values: it has the one that it gives.
template<typename Value,
         typename Bound>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_weakly_incrementable<
                   Value>::value)                               &&
              (re_std::internal::is_copyable<Value>::value)     &&
              (re_std::internal::is_semiregular<Bound>::value)  &&
              (re_std::internal::compares_equal<Value,
                                                Bound>::value))
#endif
class iota_view<Value, Bound>::iterator
    : public re_std::internal::category_member<
          ( (re_std::internal::is_incrementable<Value>::value) &&
            (is_integral<typename re_std::internal::iota_difference<
                 Value>::type>::value) ),
          re_std::internal::input_category>
{
    friend iota_view;

public:
    // iterator_concept
    //   type: how it goes; to C++17 it is an input iterator, for it gives a
    // value.
    typedef typename re_std::internal::iota_concept<Value>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the value's, and the distance's between two.
    typedef Value value_type;
    typedef typename re_std::internal::iota_difference<Value>::type
        difference_type;
    typedef Value reference;
    typedef void  pointer;

    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = Value,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_value()
    {}

    /**
     * @brief Gives the value.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR
    Value
    operator*() const noexcept(is_nothrow_copy_constructible<Value>::value)
    {
        return m_value;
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
        ++m_value;

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::is_incrementable<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 !re_std::internal::is_incrementable<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_back<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        --m_value;

        return *this;
    }

    /**
     * @brief Goes back to the element before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_back<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_far<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator+=(
        difference_type _count
    )
    {
        step(_count, is_counted_unsigned());

        return *this;
    }

    /**
     * @brief Goes back by some elements.
     *
     * @param[in] _count  how many; on, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_far<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator-=(
        difference_type _count
    )
    {
        step_back(_count, is_counted_unsigned());

        return *this;
    }

    /**
     * @brief Gives an element by its distance.
     *
     * @param[in] _count  the distance.
     * @return what the iterator there gives.
     */
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_far<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    Value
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_far<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_far<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_far<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::compares_equal<Held, Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const iterator& _b
    )
    {
        return static_cast<bool>(_a.m_value == _b.m_value);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether two iterators are not.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the opposite.
     */
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::compares_equal<Held, Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::is_totally_ordered<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator<(
        const iterator& _a,
        const iterator& _b
    )
    {
        return static_cast<bool>(_a.m_value < _b.m_value);
    }

    /**
     * @brief Says whether an iterator comes after another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::is_totally_ordered<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::is_totally_ordered<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::is_totally_ordered<Held>::value,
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
    template<typename Held = Value,
             typename enable_if<
                 ( (re_std::internal::is_totally_ordered<Held>::value) &&
                   (three_way_comparable<Held>) ),
                 int>::type = 0>
    friend constexpr
    auto
    operator<=>(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_value <=> _b.m_value);
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says how far two iterators are apart.
     *
     * @param[in] _a  the one that is reached.
     * @param[in] _b  the one that is begun at.
     * @return how many elements.
     */
    template<typename Held = Value,
             typename enable_if<
                 re_std::internal::iota_goes_far<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const iterator& _b
    )
    {
        return apart(_a.m_value,
                     _b.m_value,
                     integral_constant<int,
                         ( (!is_integral<Value>::value)
                           ? 0
                           : ( is_signed<Value>::value ? 1 : 2 ) )>());
    }

private:
    /**
     * @brief Makes one of a value.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR explicit
    iterator(
        Value _value
    )
        : m_value(re_std::move(_value))
    {}

    // is_counted_unsigned
    //   type: whether the value is an unsigned integer, which no negative
    // distance is added to.
    typedef integral_constant<bool,
        ( (is_integral<Value>::value) &&
          (!is_signed<Value>::value) )> is_counted_unsigned;

    /**
     * @brief Goes on by a distance.
     *
     * @param[in] _count  the distance.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    step(
        difference_type _count,
        false_type
    )
    {
        m_value += _count;

        return;
    }

    /**
     * @brief Goes on by a distance, of an unsigned integer.
     *
     * @param[in] _count  the distance.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    step(
        difference_type _count,
        true_type
    )
    {
        if (_count >= static_cast<difference_type>(0))
        {
            m_value = static_cast<Value>(m_value + static_cast<Value>(_count));
        }
        else
        {
            m_value = static_cast<Value>(m_value - static_cast<Value>(-_count));
        }

        return;
    }

    /**
     * @brief Goes back by a distance.
     *
     * @param[in] _count  the distance.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    step_back(
        difference_type _count,
        false_type
    )
    {
        m_value -= _count;

        return;
    }

    /**
     * @brief Goes back by a distance, of an unsigned integer.
     *
     * @param[in] _count  the distance.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    step_back(
        difference_type _count,
        true_type
    )
    {
        if (_count >= static_cast<difference_type>(0))
        {
            m_value = static_cast<Value>(m_value - static_cast<Value>(_count));
        }
        else
        {
            m_value = static_cast<Value>(m_value + static_cast<Value>(-_count));
        }

        return;
    }

    /**
     * @brief Says how far two values are apart.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the distance.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    difference_type
    apart(
        const Value& _a,
        const Value& _b,
        integral_constant<int, 0>
    )
    {
        return static_cast<difference_type>(_a - _b);
    }

    /**
     * @brief Says how far two signed integers are apart.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the distance.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    difference_type
    apart(
        const Value& _a,
        const Value& _b,
        integral_constant<int, 1>
    )
    {
        return static_cast<difference_type>(static_cast<difference_type>(_a) -
                                            static_cast<difference_type>(_b));
    }

    /**
     * @brief Says how far two unsigned integers are apart.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the distance.
     */
    template<typename = void>
    static RE_STD_CONSTEXPR
    difference_type
    apart(
        const Value& _a,
        const Value& _b,
        integral_constant<int, 2>
    )
    {
        return ( (_b > _a)
                 ? static_cast<difference_type>(
                       -static_cast<difference_type>(_b - _a))
                 : static_cast<difference_type>(_a - _b) );
    }

    Value m_value;
};

// iota_view::sentinel
//   class: the end, where the bound is of another type than the values.
template<typename Value,
         typename Bound>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_weakly_incrementable<
                   Value>::value)                               &&
              (re_std::internal::is_copyable<Value>::value)     &&
              (re_std::internal::is_semiregular<Bound>::value)  &&
              (re_std::internal::compares_equal<Value,
                                                Bound>::value))
#endif
class iota_view<Value, Bound>::sentinel
{
    friend iota_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = Bound,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_bound()
    {}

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
        const sentinel& _b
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
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel& _a,
        const iterator& _b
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
        const iterator& _a,
        const sentinel& _b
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
        const sentinel& _a,
        const iterator& _b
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
    template<typename Held = Bound,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<Held, Value>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    iter_difference_t<Value>
    operator-(
        const sentinel& _a,
        const iterator& _b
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
    template<typename Held = Bound,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<Held, Value>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    iter_difference_t<Value>
    operator-(
        const iterator& _a,
        const sentinel& _b
    )
    {
        return -(_b - _a);
    }

private:
    /**
     * @brief Makes one of a bound.
     *
     * @param[in] _bound  the bound.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        Bound _bound
    )
        : m_bound(re_std::move(_bound))
    {}

    /**
     * @brief Compares an iterator's value with the bound.
     *
     * @param[in] _at  the iterator.
     * @return true if they are equal.
     */
    RE_STD_CONSTEXPR
    bool
    is_at(
        const iterator& _at
    ) const
    {
        return static_cast<bool>(*_at == m_bound);
    }

    /**
     * @brief Says how far it is from an iterator's value to the bound.
     *
     * @param[in] _at  the iterator.
     * @return the distance.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    iter_difference_t<Value>
    from(
        const iterator& _at
    ) const
    {
        return (m_bound - *_at);
    }

    RE_STD_NO_UNIQUE_ADDRESS Bound m_bound;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Value,
         typename Bound,
         typename enable_if<
             ( (!is_integral<Value>::value)  ||
               (!is_integral<Bound>::value)  ||
               (is_signed<Value>::value == is_signed<Bound>::value) ),
             int>::type = 0>
iota_view(
    Value,
    Bound
) -> iota_view<Value, Bound>;

#endif

}  // ranges

using ranges::iota_view;

// enable_borrowed_range<iota_view<Value, Bound> >
//   trait: true: its iterators have all that they need.
template<typename Value,
         typename Bound>
struct enable_borrowed_range<ranges::iota_view<Value, Bound> >
    : true_type
{};

namespace internal
{

    // iota_made
    //   trait: the iota_view of a value, and of a value and a bound, where the
    // two can be compared; nothing where not.
    template<typename Value,
             typename Bound,
             bool     CanBe = ( (is_weakly_incrementable<Value>::value)  &&
                                (is_copyable<Value>::value)              &&
                                (is_semiregular<Bound>::value)           &&
                                (compares_equal<Value, Bound>::value)    &&
                                ( (!is_integral<Value>::value)  ||
                                  (!is_integral<Bound>::value)  ||
                                  (is_signed<Value>::value ==
                                   is_signed<Bound>::value) ) )>
    struct iota_made
    {};

    // iota_made<Value, Bound, true>
    //   trait: has it.
    template<typename Value,
             typename Bound>
    struct iota_made<Value, Bound, true>
    {
        // type
        //   type: the view.
        typedef ranges::iota_view<Value, Bound> type;
    };

    // iota_fn
    //   struct: views::iota.
    struct iota_fn
    {
        /**
         * @brief Makes a view of the values from one on.
         *
         * @param[in] _value  the first value, forwarded.
         * @return the view, which has no end.
         */
        template<typename Value>
        RE_STD_CONSTEXPR
        typename iota_made<typename decay<Value>::type,
                           unreachable_sentinel_t>::type
        operator()(
            Value&& _value
        ) const
        {
            return ranges::iota_view<typename decay<Value>::type>(
                re_std::forward<Value>(_value));
        }

        /**
         * @brief Makes a view of the values from one up to a bound.
         *
         * @param[in] _value  the first value, forwarded.
         * @param[in] _bound  what comes after the last, forwarded.
         * @return the view.
         */
        template<typename Value,
                 typename Bound>
        RE_STD_CONSTEXPR
        typename iota_made<typename decay<Value>::type,
                           typename decay<Bound>::type>::type
        operator()(
            Value&& _value,
            Bound&& _bound
        ) const
        {
            return ranges::iota_view<typename decay<Value>::type,
                                     typename decay<Bound>::type>(
                re_std::forward<Value>(_value),
                re_std::forward<Bound>(_bound));
        }
    };

    // indices_fn
    //   struct: views::indices.
    struct indices_fn
    {
        /**
         * @brief Makes a view of the integers from 0 up to a number.
         *
         * @param[in] _count  how many.
         * @return the view.
         */
        template<typename Integer,
                 typename enable_if<
                     ( (is_integral<Integer>::value) &&
                       (!is_same<Integer, bool>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::iota_view<Integer, Integer>
        operator()(
            Integer _count
        ) const
        {
            return ranges::iota_view<Integer, Integer>(static_cast<Integer>(0),
                                                       _count);
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // iota
    //   object: makes a view of the values from one on.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::iota_fn iota{};

    // indices
    //   object: makes a view of the integers from 0 up to a number.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::indices_fn indices{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_IOTA_VIEW_HPP
