/*******************************************************************************
* djinterp [re_std]                                    range_adaptor_closure.hpp
*
* range_adaptor_closure, and the | of ranges:
*   range | closure calls the closure with the range, and closure | closure is a
* closure that calls the one and then the other. The views' own are closures,
* and so is an object of a program's class that derives from
* range_adaptor_closure of itself (C++23).
*   An adaptor that is given all but its range is a closure too: adaptor_bound.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::range_adaptor_closure, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/range_adaptor_closure.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_ADAPTOR_CLOSURE_HPP
#define RE_STD_RANGES_RANGE_ADAPTOR_CLOSURE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"        // invoke
#include "../optional/in_place.hpp"        // in_place_t
#include "../type_traits/type_traits.hpp"  // enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "../utility/forward.hpp"          // forward
#include "../utility/move.hpp"             // move
#include "./range_checks.hpp"              // is_range and its kin


namespace re_std
{

namespace ranges
{

// range_adaptor_closure
//   class: what an object derives from that is called with a range, and is to
// be written after one and a |.
template<typename Derived>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((is_class<Derived>::value) &&
              (is_same<Derived, remove_cv_t<Derived> >::value))
#endif
class range_adaptor_closure
{
    static_assert(is_class<Derived>::value,
        "re_std::ranges::range_adaptor_closure<Derived>: Derived is the class "
        "that derives from it, neither const nor volatile");
};

}  // ranges

namespace internal
{

    // is_closure
    //   trait: whether a type derives from a range_adaptor_closure of itself,
    // and is no range.
    template<typename Type>
    struct is_closure
    {
    private:
        // the call that says so; declared, never defined
        template<typename Derived>
        static Derived one(const ranges::range_adaptor_closure<Derived>*);

        template<typename Asked,
                 typename = decltype(one(
                     static_cast<const Asked*>(nullptr)))>
        static is_same<decltype(one(static_cast<const Asked*>(nullptr))),
                       Asked> test(int);

        template<typename>
        static false_type test(...);

    public:
        // value
        //   constant: whether it is.
        static constexpr bool value =
            ( (decltype(test<Type>(0))::value) &&
              (!is_range<Type>::value) );
    };

    // is_closure_given
    //   trait: the same of what is given, a reference or not.
    template<typename Given,
             bool     IsClass = is_class<
                          typename remove_cvref<Given>::type>::value>
    struct is_closure_given
        : false_type
    {};

    // is_closure_given<Given, true>
    //   trait: asks.
    template<typename Given>
    struct is_closure_given<Given, true>
        : integral_constant<bool,
              ( (is_closure<typename remove_cvref<Given>::type>::value) &&
                (is_constructible<typename decay<Given>::type,
                                  Given>::value) )>
    {};

    // closures_joined
    //   class: two of them, the one after the other.
    template<typename First,
             typename Second>
    class closures_joined
        : public ranges::range_adaptor_closure<closures_joined<First, Second> >
    {
    public:
        /**
         * @brief Makes one of the two.
         *
         * @param[in] _first   what is called first, forwarded.
         * @param[in] _second  what is called with what that gives, forwarded.
         */
        template<typename GivenFirst,
                 typename GivenSecond,
                 typename enable_if<
                     ( (is_constructible<First, GivenFirst>::value) &&
                       (is_constructible<Second, GivenSecond>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        closures_joined(
            GivenFirst&&  _first,
            GivenSecond&& _second
        )
            : m_first(re_std::forward<GivenFirst>(_first)),
              m_second(re_std::forward<GivenSecond>(_second))
        {}

        /**
         * @brief Calls the two with a range.
         *
         * @param[in] _range  the range, forwarded.
         * @return what the second gives.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto
        operator()(
            Range&& _range
        ) & noexcept(
            noexcept(re_std::invoke(
                re_std::declval<Second&>(),
                re_std::invoke(re_std::declval<First&>(),
                               re_std::forward<Range>(_range)))))
            -> decltype(re_std::invoke(
                   re_std::declval<Second&>(),
                   re_std::invoke(re_std::declval<First&>(),
                                  re_std::forward<Range>(_range))))
        {
            return re_std::invoke(
                m_second,
                re_std::invoke(m_first, re_std::forward<Range>(_range)));
        }

        /**
         * @brief Calls the two of a const one with a range.
         *
         * @param[in] _range  the range, forwarded.
         * @return what the second gives.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const& noexcept(
            noexcept(re_std::invoke(
                re_std::declval<const Second&>(),
                re_std::invoke(re_std::declval<const First&>(),
                               re_std::forward<Range>(_range)))))
            -> decltype(re_std::invoke(
                   re_std::declval<const Second&>(),
                   re_std::invoke(re_std::declval<const First&>(),
                                  re_std::forward<Range>(_range))))
        {
            return re_std::invoke(
                m_second,
                re_std::invoke(m_first, re_std::forward<Range>(_range)));
        }

        /**
         * @brief Calls the two of one that is not needed again.
         *
         * @param[in] _range  the range, forwarded.
         * @return what the second gives.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto
        operator()(
            Range&& _range
        ) && noexcept(
            noexcept(re_std::invoke(
                re_std::declval<Second>(),
                re_std::invoke(re_std::declval<First>(),
                               re_std::forward<Range>(_range)))))
            -> decltype(re_std::invoke(
                   re_std::declval<Second>(),
                   re_std::invoke(re_std::declval<First>(),
                                  re_std::forward<Range>(_range))))
        {
            return re_std::invoke(
                re_std::move(m_second),
                re_std::invoke(re_std::move(m_first),
                               re_std::forward<Range>(_range)));
        }

        /**
         * @brief The same of a const one.
         *
         * @param[in] _range  the range, forwarded.
         * @return what the second gives.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const&& noexcept(
            noexcept(re_std::invoke(
                re_std::declval<const Second>(),
                re_std::invoke(re_std::declval<const First>(),
                               re_std::forward<Range>(_range)))))
            -> decltype(re_std::invoke(
                   re_std::declval<const Second>(),
                   re_std::invoke(re_std::declval<const First>(),
                                  re_std::forward<Range>(_range))))
        {
            return re_std::invoke(
                re_std::move(m_second),
                re_std::invoke(re_std::move(m_first),
                               re_std::forward<Range>(_range)));
        }

    private:
        First  m_first;
        Second m_second;
    };

    // adaptor_bound
    //   class: an adaptor that has been given all but its range.
    template<typename Adaptor,
             typename Bound>
    class adaptor_bound
        : public ranges::range_adaptor_closure<adaptor_bound<Adaptor, Bound> >
    {
    public:
        /**
         * @brief Makes one of what the adaptor is given.
         *
         * @param[in] _bound  that, forwarded.
         */
        template<typename Given>
        RE_STD_CONSTEXPR explicit
        adaptor_bound(
            in_place_t,
            Given&& _bound
        ) noexcept(is_nothrow_constructible<Bound, Given>::value)
            : m_bound(re_std::forward<Given>(_bound))
        {}

        /**
         * @brief Calls the adaptor with a range and that.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto
        operator()(
            Range&& _range
        ) & noexcept(
            noexcept(Adaptor()(
                re_std::forward<Range>(_range),
                re_std::declval<Bound&>())))
            -> decltype(Adaptor()(re_std::forward<Range>(_range),
                                  re_std::declval<Bound&>()))
        {
            return Adaptor()(re_std::forward<Range>(_range),
                             m_bound);
        }

        /**
         * @brief The same of a const one.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const& noexcept(
            noexcept(Adaptor()(
                re_std::forward<Range>(_range),
                re_std::declval<const Bound&>())))
            -> decltype(Adaptor()(re_std::forward<Range>(_range),
                                  re_std::declval<const Bound&>()))
        {
            return Adaptor()(re_std::forward<Range>(_range),
                             m_bound);
        }

        /**
         * @brief The same of one that is not needed again, whose own is moved.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto
        operator()(
            Range&& _range
        ) && noexcept(
            noexcept(Adaptor()(
                re_std::forward<Range>(_range),
                re_std::declval<Bound>())))
            -> decltype(Adaptor()(re_std::forward<Range>(_range),
                                  re_std::declval<Bound>()))
        {
            return Adaptor()(re_std::forward<Range>(_range),
                             re_std::move(m_bound));
        }

        /**
         * @brief The same of a const one, as an rvalue.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const&& noexcept(
            noexcept(Adaptor()(
                re_std::forward<Range>(_range),
                re_std::declval<const Bound>())))
            -> decltype(Adaptor()(re_std::forward<Range>(_range),
                                  re_std::declval<const Bound>()))
        {
            return Adaptor()(re_std::forward<Range>(_range),
                             re_std::move(m_bound));
        }

    private:
        Bound m_bound;
    };

    // adaptor_bound_to
    //   type: the same, of what is given.
    template<typename Adaptor,
             typename Given>
    using adaptor_bound_to = adaptor_bound<Adaptor,
                                           typename decay<Given>::type>;

}  // internal

namespace ranges
{

/**
 * @brief Gives a range to what is written after it: range | closure.
 *
 * @param[in] _range    the range, forwarded.
 * @param[in] _closure  what is called with it, forwarded.
 * @return what that gives.
 */
template<typename Range,
         typename Closure,
         typename enable_if<
             ( (re_std::internal::is_range<Range>::value) &&
               (re_std::internal::is_closure_given<Closure>::value) ),
             int>::type = 0>
RE_STD_CONSTEXPR
auto
operator|(
    Range&&   _range,
    Closure&& _closure
) noexcept(
    noexcept(re_std::invoke(
        re_std::forward<Closure>(_closure),
        re_std::forward<Range>(_range))))
    -> decltype(re_std::invoke(re_std::forward<Closure>(_closure),
                               re_std::forward<Range>(_range)))
{
    return re_std::invoke(re_std::forward<Closure>(_closure),
                          re_std::forward<Range>(_range));
}

/**
 * @brief Makes one closure of two: first | second.
 *
 * @param[in] _first   what is called with a range, forwarded.
 * @param[in] _second  what is called with what that gives, forwarded.
 * @return the two as one.
 */
template<typename First,
         typename Second,
         typename enable_if<
             ( (re_std::internal::is_closure_given<First>::value) &&
               (re_std::internal::is_closure_given<Second>::value) ),
             int>::type = 0>
RE_STD_CONSTEXPR
re_std::internal::closures_joined<typename decay<First>::type,
                                  typename decay<Second>::type>
operator|(
    First&&  _first,
    Second&& _second
) noexcept(
    ( (is_nothrow_constructible<typename decay<First>::type,
                               First>::value) &&
      (is_nothrow_constructible<typename decay<Second>::type,
                               Second>::value) ))
{
    return re_std::internal::closures_joined<
        typename decay<First>::type,
        typename decay<Second>::type>(
            re_std::forward<First>(_first),
            re_std::forward<Second>(_second));
}

}  // ranges

using ranges::range_adaptor_closure;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_ADAPTOR_CLOSURE_HPP
