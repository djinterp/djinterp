/*******************************************************************************
* djinterp [re_std]                                          special_members.hpp
*
* How a class that keeps one thing of several is copied, moved and assigned:
*   optional, variant and expected keep what they hold in a union, whose own
* special members are of no use where one of the members' is not trivial. Each
* of the four is there for the whole where it is for all that may be held;
* trivial where all of them are, so that the compiler copies bytes and passes
* the whole in registers; and else made of functions of the storage's.
*
*   A constructor or an assignment can only be trivial where the class does not
* write it. So each of the four is a layer, a class template with one form for
* each of the three ways, and special_members puts the four over a storage. The
* class on top declares none of the four: what the layers have falls through.
*
*   A storage has:
*     - the constructors of the class on top, inherited by each layer, and one
*       without arguments, by which it holds nothing;
*     - copy_from(const Storage&) and move_from(Storage&&), which make what is
*       held here of what is held there, where nothing is held;
*     - assign_copy(const Storage&) and assign_move(Storage&&);
*     - the constants copies_nothrow, moves_nothrow, assigns_copy_nothrow and
*       assigns_move_nothrow;
*     - a destructor, trivial where it can be.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <optional>, <variant> or <expected>.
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
* path:      /inc/re_std/cpp/utility/special_members.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE WAYS
    --------
2.  THE LAYERS
    ----------
*/

#ifndef RE_STD_UTILITY_SPECIAL_MEMBERS_HPP
#define RE_STD_UTILITY_SPECIAL_MEMBERS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE WAYS
//==============================================================================

    // member_way
    //   enum: how a special member is there: not at all; as the compiler writes
    // it, trivial; or by the storage's functions.
    enum class member_way
    {
        none,
        trivial,
        own
    };

    // member_way_of
    //   trait: the way of a member that can be there, or not, and be trivial.
    template<bool Can,
             bool IsTrivial>
    struct member_way_of
    {
        // value
        //   constant: the way.
        static constexpr member_way value =
            ( Can ? (IsTrivial ? member_way::trivial : member_way::own)
                  : member_way::none );
    };


//==============================================================================
// 2.  THE LAYERS
//==============================================================================

    // copy_made
    //   class: the layer of the constructor that copies; here the compiler's,
    // trivial.
    template<typename   Base,
             member_way Way>
    class copy_made
        : public Base
    {
    public:
        using Base::Base;
    };

    // copy_made<Base, own>
    //   class: the layer of one that is made of the storage's functions.
    template<typename Base>
    class copy_made<Base, member_way::own>
        : public Base
    {
    public:
        using Base::Base;

        copy_made() = default;

        /**
         * @brief Copies, by the storage's copy_from.
         *
         * @param[in] _other  the other one.
         */
        RE_STD_CONSTEXPR_CPP20
        copy_made(
            const copy_made& _other
        ) noexcept(Base::copies_nothrow)
            : Base()
        {
            this->copy_from(static_cast<const Base&>(_other));
        }

        copy_made(
            copy_made&&
        ) = default;

        copy_made&
        operator=(
            const copy_made&
        ) = default;

        copy_made&
        operator=(
            copy_made&&
        ) = default;
    };

    // copy_made<Base, none>
    //   class: the layer of one that is not there.
    template<typename Base>
    class copy_made<Base, member_way::none>
        : public Base
    {
    public:
        using Base::Base;

        copy_made() = default;

        copy_made(
            const copy_made&
        ) = delete;

        copy_made(
            copy_made&&
        ) = default;

        copy_made&
        operator=(
            const copy_made&
        ) = default;

        copy_made&
        operator=(
            copy_made&&
        ) = default;
    };

    // move_made
    //   class: the layer of the constructor that moves; here the compiler's,
    // trivial.
    template<typename   Base,
             member_way Way>
    class move_made
        : public Base
    {
    public:
        using Base::Base;
    };

    // move_made<Base, own>
    //   class: the layer of one that is made of the storage's functions.
    template<typename Base>
    class move_made<Base, member_way::own>
        : public Base
    {
    public:
        using Base::Base;

        move_made() = default;

        move_made(
            const move_made&
        ) = default;

        /**
         * @brief Moves, by the storage's move_from.
         *
         * @param[in] _other  the other one.
         */
        RE_STD_CONSTEXPR_CPP20
        move_made(
            move_made&& _other
        ) noexcept(Base::moves_nothrow)
            : Base()
        {
            this->move_from(static_cast<Base&&>(_other));
        }

        move_made&
        operator=(
            const move_made&
        ) = default;

        move_made&
        operator=(
            move_made&&
        ) = default;
    };

    // move_made<Base, none>
    //   class: the layer of one that is not there.
    template<typename Base>
    class move_made<Base, member_way::none>
        : public Base
    {
    public:
        using Base::Base;

        move_made() = default;

        move_made(
            const move_made&
        ) = default;

        move_made(
            move_made&&
        ) = delete;

        move_made&
        operator=(
            const move_made&
        ) = default;

        move_made&
        operator=(
            move_made&&
        ) = default;
    };

    // copy_assigned
    //   class: the layer of the assignment of a copy; here the compiler's,
    // trivial.
    template<typename   Base,
             member_way Way>
    class copy_assigned
        : public Base
    {
    public:
        using Base::Base;
    };

    // copy_assigned<Base, own>
    //   class: the layer of one that is made of the storage's functions.
    template<typename Base>
    class copy_assigned<Base, member_way::own>
        : public Base
    {
    public:
        using Base::Base;

        copy_assigned() = default;

        copy_assigned(
            const copy_assigned&
        ) = default;

        copy_assigned(
            copy_assigned&&
        ) = default;

        /**
         * @brief Assigns a copy, by the storage's assign_copy.
         *
         * @param[in] _other  the other one.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        copy_assigned&
        operator=(
            const copy_assigned& _other
        ) noexcept(Base::assigns_copy_nothrow)
        {
            this->assign_copy(static_cast<const Base&>(_other));

            return *this;
        }

        copy_assigned&
        operator=(
            copy_assigned&&
        ) = default;
    };

    // copy_assigned<Base, none>
    //   class: the layer of one that is not there.
    template<typename Base>
    class copy_assigned<Base, member_way::none>
        : public Base
    {
    public:
        using Base::Base;

        copy_assigned() = default;

        copy_assigned(
            const copy_assigned&
        ) = default;

        copy_assigned(
            copy_assigned&&
        ) = default;

        copy_assigned&
        operator=(
            const copy_assigned&
        ) = delete;

        copy_assigned&
        operator=(
            copy_assigned&&
        ) = default;
    };

    // move_assigned
    //   class: the layer of the assignment that moves; here the compiler's,
    // trivial.
    template<typename   Base,
             member_way Way>
    class move_assigned
        : public Base
    {
    public:
        using Base::Base;
    };

    // move_assigned<Base, own>
    //   class: the layer of one that is made of the storage's functions.
    template<typename Base>
    class move_assigned<Base, member_way::own>
        : public Base
    {
    public:
        using Base::Base;

        move_assigned() = default;

        move_assigned(
            const move_assigned&
        ) = default;

        move_assigned(
            move_assigned&&
        ) = default;

        move_assigned&
        operator=(
            const move_assigned&
        ) = default;

        /**
         * @brief Assigns by moving, by the storage's assign_move.
         *
         * @param[in] _other  the other one.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        move_assigned&
        operator=(
            move_assigned&& _other
        ) noexcept(Base::assigns_move_nothrow)
        {
            this->assign_move(static_cast<Base&&>(_other));

            return *this;
        }
    };

    // move_assigned<Base, none>
    //   class: the layer of one that is not there.
    template<typename Base>
    class move_assigned<Base, member_way::none>
        : public Base
    {
    public:
        using Base::Base;

        move_assigned() = default;

        move_assigned(
            const move_assigned&
        ) = default;

        move_assigned(
            move_assigned&&
        ) = default;

        move_assigned&
        operator=(
            const move_assigned&
        ) = default;

        move_assigned&
        operator=(
            move_assigned&&
        ) = delete;
    };

    // special_members
    //   type: a storage with the four over it, each in its way.
    template<typename   Storage,
             member_way Copy,
             member_way Move,
             member_way CopyAssign,
             member_way MoveAssign>
    using special_members =
        move_assigned<
            copy_assigned<
                move_made<
                    copy_made<Storage, Copy>,
                    Move>,
                CopyAssign>,
            MoveAssign>;

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_SPECIAL_MEMBERS_HPP
