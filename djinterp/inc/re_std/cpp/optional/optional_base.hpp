/*******************************************************************************
* djinterp [re_std]                                            optional_base.hpp
*
* What optional<T> keeps, and how it is copied, moved, assigned and destroyed:
*   A union of the value and a byte, so that a T without a default constructor
* costs nothing while there is none, and a flag that says which of the two it
* is. Nothing here asks whether there is a value where the standard says that
* there has to be one; optional.hpp says where that is.
*
*   TRIVIAL WHERE T IS.
*   The destructor is trivial where T's is, and each of the four members that
* copy and assign where all that it would use of T is: a flag that has to be
* asked stands in the way of nothing that the compiler can do in one step. The
* layers of utility/special_members.hpp have the other forms.
*
*   A CONSTANT EXPRESSION from C++20 on, all of it: construct_at begins a
* value's life there, where placement new could not.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <optional> instead.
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
* path:      /inc/re_std/cpp/optional/optional_base.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE UNION AND THE FLAG
    ----------------------
2.  WHAT IS DONE WITH THEM
    ----------------------
3.  WHICH MEMBERS THERE ARE
    -----------------------
*/

#ifndef RE_STD_OPTIONAL_BASE_HPP
#define RE_STD_OPTIONAL_BASE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"        // invoke
#include "../memory/addressof.hpp"         // addressof
#include "../memory/construct_at.hpp"      // construct_at
#include "../type_traits/type_traits.hpp"  // is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/made_by_call.hpp"     // made_by_call
#include "../utility/move.hpp"             // move
#include "../utility/special_members.hpp"  // special_members
#include "./in_place.hpp"                  // in_place_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE UNION AND THE FLAG
//==============================================================================

    // optional_room
    //   class: room for a Type, and whether one is there; here of a Type whose
    // destructor is trivial, as this class's then is.
    template<typename Type,
             bool     IsTrivial = is_trivially_destructible<Type>::value>
    class optional_room
    {
    public:
        /**
         * @brief Makes room, with nothing in it.
         */
        RE_STD_CONSTEXPR
        optional_room() RE_STD_NOEXCEPT
            : m_nothing(),
              m_engaged(false)
        {}

        /**
         * @brief Makes a value of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR explicit
        optional_room(
            in_place_t,
            Args&&... _args
        )
            : m_value(re_std::forward<Args>(_args)...),
              m_engaged(true)
        {}

        /**
         * @brief Makes a value of what _function gives of _value, without
         *        moving it from C++17 on.
         *
         * @param[in] _function  what is called.
         * @param[in] _value     what it is called with.
         */
        template<typename Function,
                 typename Value>
        RE_STD_CONSTEXPR
        optional_room(
            made_by_call,
            Function&& _function,
            Value&&    _value
        )
            : m_value(re_std::invoke(re_std::forward<Function>(_function),
                                     re_std::forward<Value>(_value))),
              m_engaged(true)
        {}

        union
        {
            char m_nothing;
            Type m_value;
        };

        bool m_engaged;
    };

    // optional_room<Type, false>
    //   class: the same of any other Type: the destructor ends the value.
    template<typename Type>
    class optional_room<Type, false>
    {
    public:
        /**
         * @brief Makes room, with nothing in it.
         */
        RE_STD_CONSTEXPR
        optional_room() RE_STD_NOEXCEPT
            : m_nothing(),
              m_engaged(false)
        {}

        /**
         * @brief Makes a value of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR explicit
        optional_room(
            in_place_t,
            Args&&... _args
        )
            : m_value(re_std::forward<Args>(_args)...),
              m_engaged(true)
        {}

        /**
         * @brief Makes a value of what _function gives of _value, without
         *        moving it from C++17 on.
         *
         * @param[in] _function  what is called.
         * @param[in] _value     what it is called with.
         */
        template<typename Function,
                 typename Value>
        RE_STD_CONSTEXPR
        optional_room(
            made_by_call,
            Function&& _function,
            Value&&    _value
        )
            : m_value(re_std::invoke(re_std::forward<Function>(_function),
                                     re_std::forward<Value>(_value))),
              m_engaged(true)
        {}

        optional_room(
            const optional_room&
        ) = default;

        optional_room(
            optional_room&&
        ) = default;

        optional_room&
        operator=(
            const optional_room&
        ) = default;

        optional_room&
        operator=(
            optional_room&&
        ) = default;

        /**
         * @brief Ends the value, if there is one.
         */
        RE_STD_CONSTEXPR_CPP20
        ~optional_room()
        {
            if (m_engaged)
            {
                m_value.~Type();
            }
        }

        union
        {
            char m_nothing;
            Type m_value;
        };

        bool m_engaged;
    };


//==============================================================================
// 2.  WHAT IS DONE WITH THEM
//==============================================================================

    // optional_storage
    //   class: the room, and what makes and ends a value in it.
    template<typename Type>
    class optional_storage
        : public optional_room<Type>
    {
    public:
        using optional_room<Type>::optional_room;

        // copies_nothrow ... assigns_move_nothrow
        //   constant: whether each of the four never throws.
        static constexpr bool copies_nothrow =
            is_nothrow_copy_constructible<Type>::value;
        static constexpr bool moves_nothrow =
            is_nothrow_move_constructible<Type>::value;
        static constexpr bool assigns_copy_nothrow =
            ( (is_nothrow_copy_constructible<Type>::value) &&
              (is_nothrow_copy_assignable<Type>::value) );
        static constexpr bool assigns_move_nothrow =
            ( (is_nothrow_move_constructible<Type>::value) &&
              (is_nothrow_move_assignable<Type>::value) );

        /**
         * @brief Begins a value made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         * @pre   There is none.
         * @post  There is one.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        construct(
            Args&&... _args
        )
        {
            re_std::construct_at(re_std::addressof(this->m_value),
                                 re_std::forward<Args>(_args)...);
            this->m_engaged = true;

            return;
        }

        /**
         * @brief Ends the value, if there is one.
         *
         * @post  There is none.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        destroy() RE_STD_NOEXCEPT
        {
            if (this->m_engaged)
            {
                this->m_engaged = false;
                this->m_value.~Type();

            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                // a union that is copied in a constant expression has to have
                // a member that is alive
                if (re_std::is_constant_evaluated())
                {
                    re_std::construct_at(re_std::addressof(this->m_nothing));
                }
            #endif
            }

            return;
        }

        /**
         * @brief Assigns _value to the value, or makes one of it where there is
         *        none.
         *
         * @param[in] _value  what is assigned, forwarded.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        void
        assign_value(
            Other&& _value
        )
        {
            if (this->m_engaged)
            {
                this->m_value = re_std::forward<Other>(_value);
            }
            else
            {
                construct(re_std::forward<Other>(_value));
            }

            return;
        }

        /**
         * @brief Makes a copy of _other's value, if it has one.
         *
         * @param[in] _other  the other one.
         * @pre  There is none here.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        copy_from(
            const optional_storage& _other
        )
        {
            if (_other.m_engaged)
            {
                construct(_other.m_value);
            }

            return;
        }

        /**
         * @brief Makes a value by moving _other's, if it has one.
         *
         * @param[in] _other  the other one, which keeps its value, moved from.
         * @pre  There is none here.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        move_from(
            optional_storage&& _other
        )
        {
            if (_other.m_engaged)
            {
                construct(re_std::move(_other.m_value));
            }

            return;
        }

        /**
         * @brief Assigns _other's value, or ends the one here where it has
         *        none.
         *
         * @param[in] _other  the other one.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign_copy(
            const optional_storage& _other
        )
        {
            if (_other.m_engaged)
            {
                assign_value(_other.m_value);
            }
            else
            {
                destroy();
            }

            return;
        }

        /**
         * @brief Assigns _other's value by moving it, or ends the one here
         *        where it has none.
         *
         * @param[in] _other  the other one, which keeps its value, moved from.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign_move(
            optional_storage&& _other
        )
        {
            if (_other.m_engaged)
            {
                assign_value(re_std::move(_other.m_value));
            }
            else
            {
                destroy();
            }

            return;
        }
    };


//==============================================================================
// 3.  WHICH MEMBERS THERE ARE
//==============================================================================

    // optional_base
    //   type: the storage of a Type with those of the four members that it has:
    // to be assigned a Type has to be there to be made too, and an assignment
    // is trivial where making and ending are so as well.
    template<typename Type>
    using optional_base = special_members<
        optional_storage<typename remove_cv<Type>::type>,
        member_way_of<
            is_copy_constructible<Type>::value,
            is_trivially_copy_constructible<Type>::value>::value,
        member_way_of<
            is_move_constructible<Type>::value,
            is_trivially_move_constructible<Type>::value>::value,
        member_way_of<
            ( (is_copy_constructible<Type>::value) &&
              (is_copy_assignable<Type>::value) ),
            ( (is_trivially_copy_constructible<Type>::value)  &&
              (is_trivially_copy_assignable<Type>::value)     &&
              (is_trivially_destructible<Type>::value) )>::value,
        member_way_of<
            ( (is_move_constructible<Type>::value) &&
              (is_move_assignable<Type>::value) ),
            ( (is_trivially_move_constructible<Type>::value)  &&
              (is_trivially_move_assignable<Type>::value)     &&
              (is_trivially_destructible<Type>::value) )>::value>;

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_BASE_HPP
