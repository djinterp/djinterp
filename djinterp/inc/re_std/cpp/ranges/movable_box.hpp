/*******************************************************************************
* djinterp [re_std]                                              movable_box.hpp
*
* movable_box:
*   What a view keeps a function or a value in: it can be assigned where what is
* in it cannot, for a view has to be, and is made of nothing where that is.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <ranges> instead.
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
* path:      /inc/re_std/cpp/ranges/movable_box.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_MOVABLE_BOX_HPP
#define RE_STD_RANGES_MOVABLE_BOX_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"  // is_copyable, is_movable
#include "../memory/addressof.hpp"         // addressof
#include "../memory/construct_at.hpp"      // construct_at
#include "../memory/destroy_at.hpp"        // destroy_at
#include "../optional/in_place.hpp"        // in_place, in_place_t
#include "../optional/optional.hpp"        // optional
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/move.hpp"             // move


namespace re_std
{

namespace internal
{

    // boxed_plainly
    //   trait: whether a Type is kept as it is: where it is assigned as it is
    // copied and moved, or can be ended and made again in its place without a
    // throw.
    template<typename Type>
    struct boxed_plainly
        : integral_constant<bool,
              ( is_copy_constructible<Type>::value
                ? ( (is_copyable<Type>::value) ||
                    ( (is_nothrow_move_constructible<Type>::value) &&
                      (is_nothrow_copy_constructible<Type>::value) ) )
                : ( (is_movable<Type>::value) ||
                    (is_nothrow_move_constructible<Type>::value) ) )>
    {};

    // movable_box
    //   class: a Type that can be moved, and copied where it can be, with the
    // assignments that it may not have itself, as a lambda expression's has
    // none. Here as an optional of it, which is empty where an assignment has
    // thrown.
    template<typename Type,
             bool     IsPlain = boxed_plainly<Type>::value>
    class movable_box
    {
        static_assert( ( (is_object<Type>::value) &&
                         (is_move_constructible<Type>::value) ),
            "re_std: what a view keeps is an object that can be moved");

    public:
        /**
         * @brief Makes one of nothing.
         */
        template<typename Kept = Type,
                 typename enable_if<is_default_constructible<Kept>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        movable_box() noexcept(is_nothrow_default_constructible<Kept>::value)
            : m_value(in_place)
        {}

        /**
         * @brief Makes one of a value.
         *
         * @param[in] _value  the value.
         */
        RE_STD_CONSTEXPR explicit
        movable_box(
            const Type& _value
        ) noexcept(is_nothrow_copy_constructible<Type>::value)
            : m_value(_value)
        {}

        /**
         * @brief Makes one of a value, by moving it.
         *
         * @param[in] _value  the value.
         */
        RE_STD_CONSTEXPR explicit
        movable_box(
            Type&& _value
        ) noexcept(is_nothrow_move_constructible<Type>::value)
            : m_value(re_std::move(_value))
        {}

        /**
         * @brief Makes one of what a value is made of.
         *
         * @param[in] _args  that, forwarded.
         */
        template<typename... Args,
                 typename enable_if<is_constructible<Type, Args...>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR explicit
        movable_box(
            in_place_t,
            Args&&... _args
        ) noexcept(is_nothrow_constructible<Type, Args...>::value)
            : m_value(in_place, re_std::forward<Args>(_args)...)
        {}

        movable_box(
            const movable_box&
        ) = default;

        movable_box(
            movable_box&&
        ) = default;

        /**
         * @brief Copies the value of another.
         *
         * @param[in] _other  the other box.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        movable_box&
        operator=(
            const movable_box& _other
        )
        {
            if (this != re_std::addressof(_other))
            {
                if (_other.m_value.has_value())
                {
                    m_value.emplace(*_other.m_value);
                }
                else
                {
                    m_value.reset();
                }
            }

            return *this;
        }

        /**
         * @brief Moves the value of another.
         *
         * @param[in] _other  the other box.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        movable_box&
        operator=(
            movable_box&& _other
        ) noexcept(is_nothrow_move_constructible<Type>::value)
        {
            if (this != re_std::addressof(_other))
            {
                if (_other.m_value.has_value())
                {
                    m_value.emplace(re_std::move(*_other.m_value));
                }
                else
                {
                    m_value.reset();
                }
            }

            return *this;
        }

        /**
         * @brief Says whether there is a value.
         *
         * @return true if there is.
         */
        RE_STD_CONSTEXPR
        bool
        has_value() const RE_STD_NOEXCEPT
        {
            return m_value.has_value();
        }

        /**
         * @brief Gives the value.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR_CPP14
        Type&
        operator*() RE_STD_NOEXCEPT
        {
            return *m_value;
        }

        /**
         * @brief Gives the value of a const one.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Type&
        operator*() const RE_STD_NOEXCEPT
        {
            return *m_value;
        }

    private:
        optional<Type> m_value;
    };

    // boxed_value
    //   struct: a value that takes the room it needs, so that nothing is laid
    // into what is left over in it: it is ended and made again in its place.
    template<typename Type,
             bool     IsEmpty = is_empty<Type>::value>
    struct boxed_value
    {
        /**
         * @brief Makes the value where it stays.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR explicit
        boxed_value(
            in_place_t,
            Args&&... _args
        ) noexcept(is_nothrow_constructible<Type, Args...>::value)
            : value(re_std::forward<Args>(_args)...)
        {}

        Type value;
    };

    // boxed_value<Type, true>
    //   struct: one that has nothing in it, which takes no room.
    template<typename Type>
    struct boxed_value<Type, true>
    {
        /**
         * @brief Makes the value where it stays.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR explicit
        boxed_value(
            in_place_t,
            Args&&... _args
        ) noexcept(is_nothrow_constructible<Type, Args...>::value)
            : value(re_std::forward<Args>(_args)...)
        {}

        RE_STD_NO_UNIQUE_ADDRESS Type value;
    };

    // movable_box<Type, true>
    //   class: the same, as the value itself: it is there always.
    template<typename Type>
    class movable_box<Type, true>
    {
        static_assert( ( (is_object<Type>::value) &&
                         (is_move_constructible<Type>::value) ),
            "re_std: what a view keeps is an object that can be moved");

    public:
        /**
         * @brief Makes one of nothing.
         */
        template<typename Kept = Type,
                 typename enable_if<is_default_constructible<Kept>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        movable_box() noexcept(is_nothrow_default_constructible<Kept>::value)
            : m_box(in_place)
        {}

        /**
         * @brief Makes one of a value.
         *
         * @param[in] _value  the value.
         */
        RE_STD_CONSTEXPR explicit
        movable_box(
            const Type& _value
        ) noexcept(is_nothrow_copy_constructible<Type>::value)
            : m_box(in_place, _value)
        {}

        /**
         * @brief Makes one of a value, by moving it.
         *
         * @param[in] _value  the value.
         */
        RE_STD_CONSTEXPR explicit
        movable_box(
            Type&& _value
        ) noexcept(is_nothrow_move_constructible<Type>::value)
            : m_box(in_place, re_std::move(_value))
        {}

        /**
         * @brief Makes one of what a value is made of.
         *
         * @param[in] _args  that, forwarded.
         */
        template<typename... Args,
                 typename enable_if<is_constructible<Type, Args...>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR explicit
        movable_box(
            in_place_t,
            Args&&... _args
        ) noexcept(is_nothrow_constructible<Type, Args...>::value)
            : m_box(in_place, re_std::forward<Args>(_args)...)
        {}

        movable_box(
            const movable_box&
        ) = default;

        movable_box(
            movable_box&&
        ) = default;

        /**
         * @brief Copies the value of another.
         *
         * @param[in] _other  the other box.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        movable_box&
        operator=(
            const movable_box& _other
        )
        {
            copy_by(_other, is_copyable<Type>());

            return *this;
        }

        /**
         * @brief Moves the value of another.
         *
         * @param[in] _other  the other box.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        movable_box&
        operator=(
            movable_box&& _other
        ) noexcept(is_nothrow_move_constructible<Type>::value)
        {
            move_by(_other, is_movable<Type>());

            return *this;
        }

        /**
         * @brief Says whether there is a value.
         *
         * @return true if there is.
         */
        RE_STD_CONSTEXPR
        bool
        has_value() const RE_STD_NOEXCEPT
        {
            return true;
        }

        /**
         * @brief Gives the value.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR_CPP14
        Type&
        operator*() RE_STD_NOEXCEPT
        {
            return m_box.value;
        }

        /**
         * @brief Gives the value of a const one.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Type&
        operator*() const RE_STD_NOEXCEPT
        {
            return m_box.value;
        }

    private:
        /**
         * @brief Copies by the assignment that Type has.
         *
         * @param[in] _other  the other box.
         */
        template<typename = void>
        RE_STD_CONSTEXPR_CPP20
        void
        copy_by(
            const movable_box& _other,
            true_type
        )
        {
            m_box.value = _other.m_box.value;

            return;
        }

        /**
         * @brief Copies by ending the value, and making another in its place.
         *
         * @param[in] _other  the other box.
         */
        template<typename = void>
        RE_STD_CONSTEXPR_CPP20
        void
        copy_by(
            const movable_box& _other,
            false_type
        )
        {
            if (this != re_std::addressof(_other))
            {
                re_std::destroy_at(re_std::addressof(m_box.value));
                re_std::construct_at(re_std::addressof(m_box.value),
                                     _other.m_box.value);
            }

            return;
        }

        /**
         * @brief Moves by the assignment that Type has.
         *
         * @param[in,out] _other  the other box.
         */
        template<typename = void>
        RE_STD_CONSTEXPR_CPP20
        void
        move_by(
            movable_box& _other,
            true_type
        )
        {
            m_box.value = re_std::move(_other.m_box.value);

            return;
        }

        /**
         * @brief Moves by ending the value, and making another in its place.
         *
         * @param[in,out] _other  the other box.
         */
        template<typename = void>
        RE_STD_CONSTEXPR_CPP20
        void
        move_by(
            movable_box& _other,
            false_type
        )
        {
            if (this != re_std::addressof(_other))
            {
                re_std::destroy_at(re_std::addressof(m_box.value));
                re_std::construct_at(re_std::addressof(m_box.value),
                                     re_std::move(_other.m_box.value));
            }

            return;
        }

        RE_STD_NO_UNIQUE_ADDRESS boxed_value<Type> m_box;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_MOVABLE_BOX_HPP
