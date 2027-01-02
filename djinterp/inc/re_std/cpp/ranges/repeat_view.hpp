/*******************************************************************************
* djinterp [re_std]                                              repeat_view.hpp
*
* repeat_view, and views::repeat:
*   One value, which is in the view, as often as is said, or without an end
* (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::repeat_view and
* re_std::views::repeat, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/repeat_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_REPEAT_VIEW_HPP
#define RE_STD_RANGES_REPEAT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // ptrdiff_t
// re_std
#include "../iterator/std_iterator_tags.hpp"   // the tags that std knows
#include "../iterator/unreachable_sentinel.hpp"  // unreachable_sentinel_t
#include "../memory/addressof.hpp"             // addressof
#include "../tuple/make_from_tuple.hpp"        // make_from_tuple
#include "../tuple/tuple.hpp"                  // tuple
#include "../type_traits/type_traits.hpp"      // conditional, enable_if, is_...
#include "../utility/forward.hpp"              // forward
#include "../utility/move.hpp"                 // move
#include "../utility/piecewise_construct.hpp"  // piecewise_construct_t
#include "./iota_view.hpp"                     // wider_integer
#include "./movable_box.hpp"                   // movable_box
#include "./view_interface.hpp"                // view_interface


namespace re_std
{

namespace internal
{

    template<typename Range,
             typename Kept>
    struct shorter;  // in range_shortened.hpp

    // repeated_difference
    //   trait: the type of the distance between two iterators of a repeat_view:
    // the bound's, where that is signed; a wider one, where not; ptrdiff_t
    // where there is no bound.
    template<typename Bound,
             bool     IsSigned = is_signed<Bound>::value>
    struct repeated_difference
        : wider_integer<Bound>
    {};

    // repeated_difference<Bound, true>
    //   trait: the bound's.
    template<typename Bound>
    struct repeated_difference<Bound, true>
        : type_identity<Bound>
    {};

    // repeated_difference<unreachable_sentinel_t, false>
    //   trait: ptrdiff_t.
    template<>
    struct repeated_difference<unreachable_sentinel_t, false>
        : type_identity<std::ptrdiff_t>
    {};

    // is_repeat_bound
    //   trait: whether a type is a number of times, or says that there is none.
    template<typename Bound>
    struct is_repeat_bound
        : integral_constant<bool,
              ( (is_same<Bound, unreachable_sentinel_t>::value) ||
                ( (is_integral<Bound>::value) &&
                  (!is_same<Bound, bool>::value) ) )>
    {};

}  // internal

namespace ranges
{

// repeat_view
//   class: one value, as often as a Bound says, or without an end.
template<typename Type,
         typename Bound = unreachable_sentinel_t>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((is_object<Type>::value)                    &&
              (is_same<Type, remove_cv_t<Type> >::value)  &&
              (is_move_constructible<Type>::value)        &&
              (re_std::internal::is_repeat_bound<Bound>::value))
#endif
class repeat_view
    : public view_interface<repeat_view<Type, Bound> >
{
    static_assert(
        ( (is_object<Type>::value)                          &&
          (is_same<Type,
                   typename remove_cv<Type>::type>::value)  &&
          (is_move_constructible<Type>::value)              &&
          (re_std::internal::is_repeat_bound<Bound>::value) ),
        "re_std::ranges::repeat_view: its value is an object that can be "
        "moved, neither const nor volatile, and its bound an integer");

    class iterator;

    // is_endless
    //   type: whether there is no bound.
    typedef is_same<Bound, unreachable_sentinel_t> is_endless;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = Type,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    repeat_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_value(),
          m_bound()
    {}

    /**
     * @brief Makes one of a copy of a value, and how often.
     *
     * @param[in] _value  the value.
     * @param[in] _bound  how often; without an end where it is left out.
     */
    template<typename Held = Type,
             typename enable_if<is_copy_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR explicit
    repeat_view(
        const Type& _value,
        Bound       _bound = Bound()
    )
        : m_value(_value),
          m_bound(_bound)
    {}

    /**
     * @brief Makes one of a value, by moving it, and how often.
     *
     * @param[in] _value  the value.
     * @param[in] _bound  how often; without an end where it is left out.
     */
    RE_STD_CONSTEXPR explicit
    repeat_view(
        Type&& _value,
        Bound  _bound = Bound()
    )
        : m_value(re_std::move(_value)),
          m_bound(_bound)
    {}

    /**
     * @brief Makes one of what the value and the bound are made of.
     *
     * @param[in] _value_args  a tuple of what the value is made of.
     * @param[in] _bound_args  a tuple of what the bound is made of.
     */
    template<typename... Args,
             typename... BoundArgs,
             typename enable_if<
                 ( (is_constructible<Type, Args...>::value) &&
                   (is_constructible<Bound, BoundArgs...>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    repeat_view(
        piecewise_construct_t,
        tuple<Args...>      _value_args,
        tuple<BoundArgs...> _bound_args = tuple<>()
    )
        : m_value(re_std::make_from_tuple<Type>(re_std::move(_value_args))),
          m_bound(re_std::make_from_tuple<Bound>(re_std::move(_bound_args)))
    {}

    /**
     * @brief Gives an iterator to the value, the first time.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    iterator
    begin() const
    {
        return iterator(re_std::addressof(*m_value));
    }

    /**
     * @brief Gives the end.
     *
     * @return an iterator.
     */
    template<typename Held = Bound,
             typename enable_if<
                 !is_same<Held, unreachable_sentinel_t>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator
    end() const
    {
        return iterator(re_std::addressof(*m_value), m_bound);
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
    end() const RE_STD_NOEXCEPT
    {
        return unreachable_sentinel_t();
    }

    /**
     * @brief Says how often the value is there.
     *
     * @return how often.
     */
    template<typename Held = Bound,
             typename enable_if<
                 !is_same<Held, unreachable_sentinel_t>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<Held>::type
    size() const
    {
        return static_cast<typename make_unsigned<Held>::type>(m_bound);
    }

private:
    template<typename Range,
             typename Kept>
    friend struct re_std::internal::shorter;

    RE_STD_NO_UNIQUE_ADDRESS re_std::internal::movable_box<Type> m_value;
    RE_STD_NO_UNIQUE_ADDRESS Bound m_bound;
};

// repeat_view::iterator
//   class: an iterator: a pointer to the value, and how often it was given.
template<typename Type,
         typename Bound>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((is_object<Type>::value)                    &&
              (is_same<Type, remove_cv_t<Type> >::value)  &&
              (is_move_constructible<Type>::value)        &&
              (re_std::internal::is_repeat_bound<Bound>::value))
#endif
class repeat_view<Type, Bound>::iterator
{
    friend repeat_view;

    // index
    //   type: a number of times.
    typedef typename conditional<
        is_same<Bound, unreachable_sentinel_t>::value,
        std::ptrdiff_t,
        Bound>::type index;

public:
    // iterator_concept, iterator_category
    //   type: how it goes.
    typedef re_std::internal::std_random_access_tag iterator_concept;
    typedef re_std::internal::std_random_access_tag iterator_category;

    // value_type, difference_type, reference, pointer
    //   type: the value's, and the distance's between two.
    typedef Type value_type;
    typedef typename re_std::internal::repeated_difference<Bound>::type
        difference_type;
    typedef const Type& reference;
    typedef void        pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() RE_STD_NOEXCEPT
        : m_value(nullptr),
          m_index(0)
    {}

    /**
     * @brief Gives the value.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&
    operator*() const RE_STD_NOEXCEPT
    {
        return *m_value;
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
        ++m_index;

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
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        --m_index;

        return *this;
    }

    /**
     * @brief Goes back to the element before.
     *
     * @return one that is where this one was.
     */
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
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator+=(
        difference_type _count
    )
    {
        m_index = static_cast<index>(m_index + _count);

        return *this;
    }

    /**
     * @brief Goes back by some elements.
     *
     * @param[in] _count  how many; on, where it is less than 0.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator-=(
        difference_type _count
    )
    {
        m_index = static_cast<index>(m_index - _count);

        return *this;
    }

    /**
     * @brief Gives an element by its distance.
     *
     * @return what the iterator there gives.
     */
    RE_STD_CONSTEXPR
    reference
    operator[](
        difference_type
    ) const RE_STD_NOEXCEPT
    {
        return *m_value;
    }

    /**
     * @brief Gives an iterator some elements on.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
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
        return (_a.m_index == _b.m_index);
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
    friend RE_STD_CONSTEXPR
    bool
    operator<(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_index < _b.m_index);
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

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two iterators.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return their order.
     */
    friend constexpr
    auto
    operator<=>(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_index <=> _b.m_index);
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
    )
    {
        return static_cast<difference_type>(
            static_cast<difference_type>(_a.m_index) -
            static_cast<difference_type>(_b.m_index));
    }

private:
    /**
     * @brief Makes one of a pointer to the value, and how often it was given.
     *
     * @param[in] _value  the pointer.
     * @param[in] _index  how often.
     */
    RE_STD_CONSTEXPR explicit
    iterator(
        const Type* _value,
        index       _index = index()
    ) RE_STD_NOEXCEPT
        : m_value(_value),
          m_index(_index)
    {}

    const Type* m_value;
    index       m_index;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Type>
repeat_view(
    Type
) -> repeat_view<Type>;

template<typename Type,
         typename Bound>
repeat_view(
    Type,
    Bound
) -> repeat_view<Type, Bound>;

#endif

}  // ranges

using ranges::repeat_view;

namespace internal
{

    // repeat_fn
    //   struct: views::repeat.
    struct repeat_fn
    {
        /**
         * @brief Makes a view of a value without an end.
         *
         * @param[in] _value  the value, forwarded.
         * @return the view.
         */
        template<typename Type,
                 typename enable_if<
                     ( (is_object<typename decay<Type>::type>::value) &&
                       (is_constructible<typename decay<Type>::type,
                                         Type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::repeat_view<typename decay<Type>::type>
        operator()(
            Type&& _value
        ) const
        {
            return ranges::repeat_view<typename decay<Type>::type>(
                re_std::forward<Type>(_value));
        }

        /**
         * @brief Makes a view of a value so many times.
         *
         * @param[in] _value  the value, forwarded.
         * @param[in] _bound  how often.
         * @return the view.
         */
        template<typename Type,
                 typename Bound,
                 typename enable_if<
                     ( (is_object<typename decay<Type>::type>::value)  &&
                       (is_constructible<typename decay<Type>::type,
                                         Type>::value)                 &&
                       (is_repeat_bound<typename decay<Bound>::type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::repeat_view<typename decay<Type>::type,
                            typename decay<Bound>::type>
        operator()(
            Type&&  _value,
            Bound&& _bound
        ) const
        {
            return ranges::repeat_view<typename decay<Type>::type,
                                       typename decay<Bound>::type>(
                re_std::forward<Type>(_value),
                re_std::forward<Bound>(_bound));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // repeat
    //   object: makes a view of one value, again and again.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::repeat_fn repeat{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_REPEAT_VIEW_HPP
