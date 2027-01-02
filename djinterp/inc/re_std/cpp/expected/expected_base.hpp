/*******************************************************************************
* djinterp [re_std]                                            expected_base.hpp
*
* What re_std's expected is made of:
*   The storage of a variant of the value and the error, by the numbers 0 and 1,
* with the four special members that both have, trivial where both have them so:
* variant_storage.hpp, special_members.hpp.
*   An expected is never without either. So an assignment that puts the one in
* the other's place makes the new one first where moving it cannot throw, and
* otherwise moves the old one aside, and back if the new one's making throws.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <expected> instead.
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
* path:      /inc/re_std/cpp/expected/expected_base.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE STORAGE
    -----------
2.  WHICH MEMBERS THERE ARE
    -----------------------
3.  WHAT AN EXPECTED IS MADE FROM
    -----------------------------
4.  WHAT IS MADE BY A CALL
    ----------------------
*/

#ifndef RE_STD_EXPECTED_BASE_HPP
#define RE_STD_EXPECTED_BASE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/invoke.hpp"              // invoke
#include "../memory/addressof.hpp"               // addressof
#include "../optional/in_place.hpp"              // in_place_t
#include "../type_traits/converts_from_any.hpp"  // converts_from_any
#include "../type_traits/type_traits.hpp"        // conjunction, is_...
#include "../utility/forward.hpp"                // forward
#include "../utility/in_place_index.hpp"         // in_place_index_t
#include "../utility/made_by_call.hpp"           // made_by_call
#include "../utility/move.hpp"                   // move
#include "../utility/special_members.hpp"        // special_members
#include "../utility/swap.hpp"                   // internal::swap_at
#include "../variant/variant_storage.hpp"        // variant_storage
#include "./unexpect.hpp"                        // unexpect_t
#include "./unexpected.hpp"                      // unexpected


namespace re_std
{

template<typename Type,
         typename Error>
class expected;

namespace internal
{


//==============================================================================
// 1.  THE STORAGE
//==============================================================================

    // expected_nothing
    //   struct: what an expected<void, Error> holds where it holds no error.
    struct expected_nothing
    {};

    // expected_aside
    //   class: member Index of a storage, moved aside while the other one is
    // made in its place, and back again unless that one stands.
    template<typename    Storage,
             std::size_t Index,
             typename    Member>
    class expected_aside
    {
    public:
        /**
         * @brief Moves the member aside, and ends the one that is there.
         *
         * @param[in,out] _storage  the storage, which holds it.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        expected_aside(
            Storage& _storage
        )
            : m_storage(_storage),
              m_member(re_std::move(
                  variant_element<Index>::of(_storage.m_union))),
              m_goes_back(true)
        {
            m_storage.destroy();
        }

        expected_aside(
            const expected_aside&
        ) = delete;

        expected_aside&
        operator=(
            const expected_aside&
        ) = delete;

        /**
         * @brief Moves the member back, where nothing stands in its place.
         */
        RE_STD_CONSTEXPR_CPP20
        ~expected_aside()
        {
            if (m_goes_back)
            {
                m_storage.template construct<Index>(re_std::move(m_member));
            }
        }

        /**
         * @brief Says that the other one stands.
         *
         * @return the member that was moved aside, to be moved from.
         */
        RE_STD_CONSTEXPR_CPP20
        Member&&
        release() RE_STD_NOEXCEPT
        {
            m_goes_back = false;

            return re_std::move(m_member);
        }

    private:
        Storage& m_storage;
        Member   m_member;
        bool     m_goes_back;
    };

    // expected_storage
    //   class: the storage of a Value, member 0, or an Error, member 1.
    template<typename Value,
             typename Error>
    class expected_storage
        : public variant_storage<Value, Error>
    {
        // base
        //   type: the storage of a variant of the two.
        typedef variant_storage<Value, Error> base;

    public:
        using base::base;

        /**
         * @brief Has member Index, made of _args, in the place of member Was,
         *        which is still there if making it throws.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 std::size_t Was,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        put(
            Args&&... _args
        )
        {
            // made
            //   type: the type of what is made.
            typedef typename remove_cv<
                typename type_at<Index, Value, Error>::type>::type made;

            // way
            //   type: 0 where making it does not throw, 1 where moving it does
            // not, and 2 where both may.
            typedef integral_constant<
                int,
                ( (is_nothrow_constructible<made, Args...>::value)
                  ? 0
                  : ( (is_nothrow_move_constructible<made>::value)
                      ? 1
                      : 2 ) )> way;

            put_by<Index, Was>(way(), re_std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief Assigns a copy of _other's member.
         *
         * @param[in] _other  the other one.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign_copy(
            const expected_storage& _other
        )
        {
            if (_other.m_index == 0)
            {
                if (this->m_index == 0)
                {
                    variant_element<0>::of(this->m_union) =
                        variant_element<0>::of(_other.m_union);
                }
                else
                {
                    put<0, 1>(variant_element<0>::of(_other.m_union));
                }
            }
            else if (this->m_index == 0)
            {
                put<1, 0>(variant_element<1>::of(_other.m_union));
            }
            else
            {
                variant_element<1>::of(this->m_union) =
                    variant_element<1>::of(_other.m_union);
            }

            return;
        }

        /**
         * @brief Assigns _other's member by moving it.
         *
         * @param[in] _other  the other one, which keeps its own, moved from.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign_move(
            expected_storage&& _other
        )
        {
            if (_other.m_index == 0)
            {
                if (this->m_index == 0)
                {
                    variant_element<0>::of(this->m_union) =
                        re_std::move(variant_element<0>::of(_other.m_union));
                }
                else
                {
                    put<0, 1>(
                        re_std::move(variant_element<0>::of(_other.m_union)));
                }
            }
            else if (this->m_index == 0)
            {
                put<1, 0>(re_std::move(variant_element<1>::of(_other.m_union)));
            }
            else
            {
                variant_element<1>::of(this->m_union) =
                    re_std::move(variant_element<1>::of(_other.m_union));
            }

            return;
        }

        /**
         * @brief Exchanges the members of two.
         *
         * @param[in,out] _other  the other one.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap_with(
            expected_storage& _other
        )
        {
            // error_first
            //   type: whether the error is what is moved aside.
            typedef integral_constant<
                bool,
                is_nothrow_move_constructible<Error>::value> error_first;

            if (this->m_index != _other.m_index)
            {
                if (this->m_index == 0)
                {
                    exchange(error_first(), *this, _other);
                }
                else
                {
                    exchange(error_first(), _other, *this);
                }
            }
            else if (this->m_index == 0)
            {
                internal::swap_at(
                    re_std::addressof(variant_element<0>::of(this->m_union)),
                    re_std::addressof(variant_element<0>::of(_other.m_union)));
            }
            else
            {
                internal::swap_at(
                    re_std::addressof(variant_element<1>::of(this->m_union)),
                    re_std::addressof(variant_element<1>::of(_other.m_union)));
            }

            return;
        }

    private:
        /**
         * @brief The way where making the member does not throw: there at once.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 std::size_t,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        put_by(
            integral_constant<int, 0>,
            Args&&... _args
        )
        {
            this->destroy();
            this->template construct<Index>(re_std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief The way where moving it does not: made first, and moved there.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 std::size_t,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        put_by(
            integral_constant<int, 1>,
            Args&&... _args
        )
        {
            typename remove_cv<
                typename type_at<Index, Value, Error>::type>::type made(
                    re_std::forward<Args>(_args)...);

            this->destroy();
            this->template construct<Index>(re_std::move(made));

            return;
        }

        /**
         * @brief The way where both may: the old one is moved aside.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 std::size_t Was,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        put_by(
            integral_constant<int, 2>,
            Args&&... _args
        )
        {
            expected_aside<
                expected_storage,
                Was,
                typename remove_cv<
                    typename type_at<Was, Value, Error>::type>::type> aside(
                        *this);

            this->template construct<Index>(re_std::forward<Args>(_args)...);
            aside.release();

            return;
        }

        /**
         * @brief Exchanges a value and an error; the error, which can be moved
         *        without throwing, goes aside.
         *
         * @param[in,out] _with_value  the storage that holds the value.
         * @param[in,out] _with_error  the one that holds the error.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        exchange(
            integral_constant<bool, true>,
            expected_storage& _with_value,
            expected_storage& _with_error
        )
        {
            expected_aside<expected_storage, 1, Error> aside(_with_error);

            _with_error.template construct<0>(
                re_std::move(variant_element<0>::of(_with_value.m_union)));
            _with_value.destroy();
            _with_value.template construct<1>(aside.release());

            return;
        }

        /**
         * @brief The same where the value is what can be moved so.
         *
         * @param[in,out] _with_value  the storage that holds the value.
         * @param[in,out] _with_error  the one that holds the error.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        exchange(
            integral_constant<bool, false>,
            expected_storage& _with_value,
            expected_storage& _with_error
        )
        {
            expected_aside<
                expected_storage,
                0,
                typename remove_cv<Value>::type> aside(_with_value);

            _with_value.template construct<1>(
                re_std::move(variant_element<1>::of(_with_error.m_union)));
            _with_error.destroy();
            _with_error.template construct<0>(aside.release());

            return;
        }
    };


//==============================================================================
// 2.  WHICH MEMBERS THERE ARE
//==============================================================================

    // expected_base
    //   type: the storage with those of the four members that both types have.
    // An assignment asks besides that one of them can be moved without
    // throwing: without that there would be no way back.
    template<typename Value,
             typename Error>
    using expected_base = special_members<
        expected_storage<Value, Error>,
        member_way_of<
            variant_all<is_copy_constructible, Value, Error>::value,
            variant_all<is_trivially_copy_constructible,
                        Value,
                        Error>::value>::value,
        member_way_of<
            variant_all<is_move_constructible, Value, Error>::value,
            variant_all<is_trivially_move_constructible,
                        Value,
                        Error>::value>::value,
        member_way_of<
            ( (variant_all<is_copy_constructible, Value, Error>::value) &&
              (variant_all<is_copy_assignable, Value, Error>::value)    &&
              ( (is_nothrow_move_constructible<Value>::value) ||
                (is_nothrow_move_constructible<Error>::value) ) ),
            ( (variant_all<is_trivially_copy_constructible,
                           Value,
                           Error>::value) &&
              (variant_all<is_trivially_copy_assignable,
                           Value,
                           Error>::value) &&
              (variant_all<is_trivially_destructible,
                           Value,
                           Error>::value) )>::value,
        member_way_of<
            ( (variant_all<is_move_constructible, Value, Error>::value) &&
              (variant_all<is_move_assignable, Value, Error>::value)    &&
              ( (is_nothrow_move_constructible<Value>::value) ||
                (is_nothrow_move_constructible<Error>::value) ) ),
            ( (variant_all<is_trivially_move_constructible,
                           Value,
                           Error>::value) &&
              (variant_all<is_trivially_move_assignable,
                           Value,
                           Error>::value) &&
              (variant_all<is_trivially_destructible,
                           Value,
                           Error>::value) )>::value>;


//==============================================================================
// 3.  WHAT AN EXPECTED IS MADE FROM
//==============================================================================

    // is_expected
    //   trait: whether a type is an expected: not here.
    template<typename Type>
    struct is_expected
        : false_type
    {};

    // is_expected<expected<Type, Error>>
    //   trait: true.
    template<typename Type,
             typename Error>
    struct is_expected<expected<Type, Error> >
        : true_type
    {};

    // is_kept_in_expected
    //   trait: whether an expected may hold a Type as its value, or void as
    // none.
    template<typename Type>
    struct is_kept_in_expected
        : integral_constant<bool,
              ( (is_void<Type>::value) ||
                ( (is_object<Type>::value)                            &&
                  (!is_array<Type>::value)                            &&
                  (!is_same<typename remove_cv<Type>::type,
                            in_place_t>::value)                       &&
                  (!is_same<typename remove_cv<Type>::type,
                            unexpect_t>::value)                       &&
                  (!is_unexpected<
                       typename remove_cv<Type>::type>::value) ) )>
    {};

    // expected_takes
    //   trait: whether an expected<Type, Error> is made of a Given as its
    // value. The questions are asked in turn, and no further than to the first
    // that says no: Type may be a type whose constructors ask about this
    // expected.
    template<typename Type,
             typename Error,
             typename Given>
    struct expected_takes
        : conjunction<
              negation<is_same<typename remove_cvref<Given>::type,
                               in_place_t> >,
              negation<is_same<typename remove_cvref<Given>::type,
                               unexpect_t> >,
              negation<is_same<typename remove_cvref<Given>::type,
                               expected<Type, Error> > >,
              negation<is_unexpected<typename remove_cvref<Given>::type> >,
              disjunction<
                  negation<is_same<typename remove_cv<Type>::type, bool> >,
                  negation<is_expected<typename remove_cvref<Given>::type> > >,
              is_constructible<Type, Given> >
    {};

    // expected_is_assigned
    //   trait: whether an expected<Type, Error> is assigned a Given as its
    // value: where there is a way back if that throws.
    template<typename Type,
             typename Error,
             typename Given>
    struct expected_is_assigned
        : conjunction<
              negation<is_same<typename remove_cvref<Given>::type,
                               expected<Type, Error> > >,
              negation<is_unexpected<typename remove_cvref<Given>::type> >,
              is_constructible<Type, Given>,
              is_assignable<Type&, Given>,
              disjunction<
                  is_nothrow_constructible<Type, Given>,
                  is_nothrow_move_constructible<Type>,
                  is_nothrow_move_constructible<Error> > >
    {};

    // expected_is_assigned_error
    //   trait: the same of its error.
    template<typename Type,
             typename Error,
             typename Given>
    struct expected_is_assigned_error
        : conjunction<
              is_constructible<Error, Given>,
              is_assignable<Error&, Given>,
              disjunction<
                  is_nothrow_constructible<Error, Given>,
                  is_nothrow_move_constructible<Type>,
                  is_nothrow_move_constructible<Error> > >
    {};

    // unexpected_is_whole
    //   trait: whether an unexpected<Error> is made of a Whole expected, which
    // is then the error, and is not looked into.
    template<typename Error,
             typename Whole>
    struct unexpected_is_whole
        : disjunction<
              is_constructible<unexpected<Error>, Whole&>,
              is_constructible<unexpected<Error>, Whole>,
              is_constructible<unexpected<Error>, const Whole&>,
              is_constructible<unexpected<Error>, const Whole> >
    {};

    // expected_swaps
    //   trait: whether two expecteds are swapped, and, as `nothrow`, whether
    // without throwing.
    template<typename Type,
             typename Error>
    struct expected_swaps
        : conjunction<
              is_swappable<Type>,
              is_swappable<Error>,
              is_move_constructible<Type>,
              is_move_constructible<Error>,
              disjunction<
                  is_nothrow_move_constructible<Type>,
                  is_nothrow_move_constructible<Error> > >
    {
        static constexpr bool nothrow =
            ( (is_nothrow_move_constructible<Type>::value)  &&
              (is_nothrow_swappable<Type>::value)           &&
              (is_nothrow_move_constructible<Error>::value) &&
              (is_nothrow_swappable<Error>::value) );
    };

    // expected_has_error
    //   trait: whether a type is an expected of the error Error.
    template<typename Type,
             typename Error>
    struct expected_has_error
        : false_type
    {};

    // expected_has_error<expected<Type, Error>, Error>
    //   trait: true.
    template<typename Type,
             typename Error>
    struct expected_has_error<expected<Type, Error>, Error>
        : true_type
    {};

    // expected_has_value
    //   trait: whether a type is an expected of the value Value.
    template<typename Type,
             typename Value>
    struct expected_has_value
        : false_type
    {};

    // expected_has_value<expected<Value, Error>, Value>
    //   trait: true.
    template<typename Value,
             typename Error>
    struct expected_has_value<expected<Value, Error>, Value>
        : true_type
    {};

    // expected_looks_in
    //   trait: whether an expected<Type, Error> is made of what another, a
    // Whole, holds, which comes as a GivenValue or a GivenError.
    template<typename Type,
             typename Error,
             typename Whole,
             typename GivenValue,
             typename GivenError>
    struct expected_looks_in
        : conjunction<
              negation<is_same<expected<Type, Error>, Whole> >,
              is_constructible<Type, GivenValue>,
              is_constructible<Error, GivenError>,
              disjunction<
                  is_same<typename remove_cv<Type>::type, bool>,
                  negation<converts_from_any<Type, Whole> > >,
              negation<unexpected_is_whole<Error, Whole> > >
    {};

    // expected_void_looks_in
    //   trait: the same of an expected<void, Error>, which is made of an
    // expected of an Other that is void as well.
    template<typename Error,
             typename Other,
             typename Whole,
             typename GivenError>
    struct expected_void_looks_in
        : conjunction<
              negation<is_same<expected<void, Error>, Whole> >,
              is_void<Other>,
              is_constructible<Error, GivenError>,
              negation<unexpected_is_whole<Error, Whole> > >
    {};


//==============================================================================
// 4.  WHAT IS MADE BY A CALL
//==============================================================================

    // expected_transforms
    //   struct: makes the expected<Result, Error> of what a call gives.
    template<typename Result,
             typename Error>
    struct expected_transforms
    {
        /**
         * @brief Makes it: its value is what the call gives, not moved from
         *        C++17 on.
         *
         * @param[in] _function  what is called, forwarded.
         * @param[in] _values    what it is called with, forwarded: one or none.
         * @return the expected.
         */
        template<typename    Function,
                 typename... Values>
        static RE_STD_CONSTEXPR
        expected<Result, Error>
        of(
            Function&&  _function,
            Values&&... _values
        )
        {
            return expected<Result, Error>(
                made_by_call(),
                in_place_index_t<0>(),
                re_std::forward<Function>(_function),
                re_std::forward<Values>(_values)...);
        }
    };

    // expected_transforms<void, Error>
    //   struct: the same where the call gives nothing.
    template<typename Error>
    struct expected_transforms<void, Error>
    {
        /**
         * @brief Calls, and makes one that holds nothing.
         *
         * @param[in] _function  what is called, forwarded.
         * @param[in] _values    what it is called with, forwarded: one or none.
         * @return the expected.
         */
        template<typename    Function,
                 typename... Values>
        static RE_STD_CONSTEXPR
        expected<void, Error>
        of(
            Function&&  _function,
            Values&&... _values
        )
        {
            return ( static_cast<void>(re_std::invoke(
                         re_std::forward<Function>(_function),
                         re_std::forward<Values>(_values)...)),
                     expected<void, Error>() );
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_BASE_HPP
