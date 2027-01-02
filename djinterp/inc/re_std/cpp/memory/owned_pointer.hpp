/*******************************************************************************
* djinterp [re_std]                                            owned_pointer.hpp
*
* owned_pointer:
*   A pointer and the deleter that goes with it. A deleter that has nothing in
* it, as default_delete or the object of a lambda expression without captures,
* takes no room: a unique_ptr with one is no bigger than its pointer. Until
* 2026-12-27 it was two pointers long.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <memory> instead.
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
* path:      /inc/re_std/cpp/memory/owned_pointer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_OWNED_POINTER_HPP
#define RE_STD_MEMORY_OWNED_POINTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "../utility/swap.hpp"             // swap
#include "../utility/forward.hpp"          // forward


namespace re_std
{

namespace internal
{

    // deleter_pointer
    //   trait: the type of pointer that a deleter works with: its member type
    // pointer, or a pointer to the element where it has none.
    template<typename Type,
             typename Deleter,
             typename = void>
    struct deleter_pointer
    {
        typedef Type* type;
    };

    // deleter_pointer<Type, Deleter, void_t<...>>
    //   trait: where it has one.
    template<typename Type,
             typename Deleter>
    struct deleter_pointer<
        Type,
        Deleter,
        void_t<typename remove_reference<Deleter>::type::pointer> >
    {
        typedef typename remove_reference<Deleter>::type::pointer type;
    };

    // is_made_by_itself
    //   trait: whether a unique_ptr may make its deleter: not a pointer to a
    // function, which would point nowhere.
    template<typename Deleter>
    struct is_made_by_itself
        : conjunction<negation<is_pointer<Deleter> >,
                      is_default_constructible<Deleter> >
    {};

    // deleter_room
    //   class: a deleter, kept as a member.
    template<typename Deleter,
             bool     IsBase = conjunction<is_empty<Deleter>,
                                           negation<is_final<Deleter> > >
                                   ::value>
    class deleter_room
    {
    public:
        /**
         * @brief Makes one of nothing.
         */
        RE_STD_CONSTEXPR
        deleter_room()
            : m_deleter()
        {}

        /**
         * @brief Makes one of what is given.
         *
         * @param[in] _given  what it is made of.
         */
        template<typename Given>
        RE_STD_CONSTEXPR
        deleter_room(
            Given&& _given,
            int
        )
            : m_deleter(re_std::forward<Given>(_given))
        {}

        /**
         * @brief Gives the deleter.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR_CPP14
        typename remove_reference<Deleter>::type&
        deleter() RE_STD_NOEXCEPT
        {
            return m_deleter;
        }

        /**
         * @brief Gives the deleter; of a reference, what it refers to.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        typename add_lvalue_reference<const Deleter>::type
        deleter() const RE_STD_NOEXCEPT
        {
            return m_deleter;
        }

    private:
        Deleter m_deleter;
    };

    // deleter_room<Deleter, true>
    //   class: one that has nothing in it, kept as a base, where it takes no
    // room.
    template<typename Deleter>
    class deleter_room<Deleter, true>
        : private Deleter
    {
    public:
        /**
         * @brief Makes one of nothing.
         */
        RE_STD_CONSTEXPR
        deleter_room()
            : Deleter()
        {}

        /**
         * @brief Makes one of what is given.
         *
         * @param[in] _given  what it is made of.
         */
        template<typename Given>
        RE_STD_CONSTEXPR
        deleter_room(
            Given&& _given,
            int
        )
            : Deleter(re_std::forward<Given>(_given))
        {}

        /**
         * @brief Gives the deleter.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR_CPP14
        Deleter&
        deleter() RE_STD_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief Gives the deleter.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Deleter&
        deleter() const RE_STD_NOEXCEPT
        {
            return *this;
        }
    };

    // owned_pointer
    //   class: what a unique_ptr has: a pointer, and its deleter. It is moved
    // as the deleter can be: CanMove says whether by a constructor, CanAssign
    // whether by assignment.
    template<typename Pointer,
             typename Deleter,
             bool     CanMove   = is_move_constructible<Deleter>::value,
             bool     CanAssign = is_move_assignable<Deleter>::value>
    class owned_pointer
        : private deleter_room<Deleter>
    {
    public:
        /**
         * @brief Has no pointer.
         */
        RE_STD_CONSTEXPR
        owned_pointer()
            : deleter_room<Deleter>(),
              m_pointer()
        {}

        /**
         * @brief Has a pointer, and a deleter of its own making.
         *
         * @param[in] _pointer  the pointer.
         */
        RE_STD_CONSTEXPR explicit
        owned_pointer(
            const Pointer& _pointer
        )
            : deleter_room<Deleter>(),
              m_pointer(_pointer)
        {}

        /**
         * @brief Has a pointer and a deleter.
         *
         * @param[in] _pointer  the pointer.
         * @param[in] _deleter  what the deleter is made of.
         */
        template<typename Given>
        RE_STD_CONSTEXPR
        owned_pointer(
            const Pointer& _pointer,
            Given&&        _deleter
        )
            : deleter_room<Deleter>(re_std::forward<Given>(_deleter), 0),
              m_pointer(_pointer)
        {}

        /**
         * @brief Takes what another has.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        owned_pointer(
            owned_pointer&& _other
        ) RE_STD_NOEXCEPT
            : deleter_room<Deleter>(re_std::forward<Deleter>(_other.deleter()),
                                    0),
              m_pointer(_other.release())
        {}

        /**
         * @brief Deletes what it has, and takes what another has.
         *
         * @param[in,out] _other  the other.
         * @return this one.
         */
        RE_STD_CONSTEXPR_CPP20
        owned_pointer&
        operator=(
            owned_pointer&& _other
        ) RE_STD_NOEXCEPT
        {
            this->reset(_other.release());
            this->deleter() = re_std::forward<Deleter>(_other.deleter());

            return *this;
        }

        using deleter_room<Deleter>::deleter;

        /**
         * @brief Gives the pointer.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Pointer&
        pointer() const RE_STD_NOEXCEPT
        {
            return m_pointer;
        }

        /**
         * @brief Gives the pointer away.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR_CPP20
        Pointer
        release() RE_STD_NOEXCEPT
        {
            Pointer out = m_pointer;

            m_pointer = Pointer();

            return out;
        }

        /**
         * @brief Has another pointer, and deletes what was there.
         *
         * @param[in] _pointer  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        reset(
            Pointer _pointer
        ) RE_STD_NOEXCEPT
        {
            // a deleter may want a reference to it that is not const
            Pointer old = m_pointer;

            m_pointer = _pointer;
            if (old != Pointer())
            {
                this->deleter()(old);
            }

            return;
        }

        /**
         * @brief Exchanges what two have.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap(
            owned_pointer& _other
        ) RE_STD_NOEXCEPT
        {
            using re_std::swap;

            swap(m_pointer, _other.m_pointer);
            swap(this->deleter(), _other.deleter());

            return;
        }

    private:
        Pointer m_pointer;
    };

    // owned_pointer<Pointer, Deleter, true, false>
    //   class: one whose deleter cannot be assigned.
    template<typename Pointer,
             typename Deleter>
    class owned_pointer<Pointer, Deleter, true, false>
        : private deleter_room<Deleter>
    {
    public:
        /**
         * @brief Has no pointer.
         */
        RE_STD_CONSTEXPR
        owned_pointer()
            : deleter_room<Deleter>(),
              m_pointer()
        {}

        /**
         * @brief Has a pointer, and a deleter of its own making.
         *
         * @param[in] _pointer  the pointer.
         */
        RE_STD_CONSTEXPR explicit
        owned_pointer(
            const Pointer& _pointer
        )
            : deleter_room<Deleter>(),
              m_pointer(_pointer)
        {}

        /**
         * @brief Has a pointer and a deleter.
         *
         * @param[in] _pointer  the pointer.
         * @param[in] _deleter  what the deleter is made of.
         */
        template<typename Given>
        RE_STD_CONSTEXPR
        owned_pointer(
            const Pointer& _pointer,
            Given&&        _deleter
        )
            : deleter_room<Deleter>(re_std::forward<Given>(_deleter), 0),
              m_pointer(_pointer)
        {}

        /**
         * @brief Takes what another has.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        owned_pointer(
            owned_pointer&& _other
        ) RE_STD_NOEXCEPT
            : deleter_room<Deleter>(re_std::forward<Deleter>(_other.deleter()),
                                    0),
              m_pointer(_other.release())
        {}

        owned_pointer&
        operator=(
            owned_pointer&&
        ) = delete;

        using deleter_room<Deleter>::deleter;

        /**
         * @brief Gives the pointer.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Pointer&
        pointer() const RE_STD_NOEXCEPT
        {
            return m_pointer;
        }

        /**
         * @brief Gives the pointer away.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR_CPP20
        Pointer
        release() RE_STD_NOEXCEPT
        {
            Pointer out = m_pointer;

            m_pointer = Pointer();

            return out;
        }

        /**
         * @brief Has another pointer, and deletes what was there.
         *
         * @param[in] _pointer  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        reset(
            Pointer _pointer
        ) RE_STD_NOEXCEPT
        {
            // a deleter may want a reference to it that is not const
            Pointer old = m_pointer;

            m_pointer = _pointer;
            if (old != Pointer())
            {
                this->deleter()(old);
            }

            return;
        }

        /**
         * @brief Exchanges what two have.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap(
            owned_pointer& _other
        ) RE_STD_NOEXCEPT
        {
            using re_std::swap;

            swap(m_pointer, _other.m_pointer);
            swap(this->deleter(), _other.deleter());

            return;
        }

    private:
        Pointer m_pointer;
    };

    // owned_pointer<Pointer, Deleter, false, true>
    //   class: one whose deleter cannot be made of another.
    template<typename Pointer,
             typename Deleter>
    class owned_pointer<Pointer, Deleter, false, true>
        : private deleter_room<Deleter>
    {
    public:
        /**
         * @brief Has no pointer.
         */
        RE_STD_CONSTEXPR
        owned_pointer()
            : deleter_room<Deleter>(),
              m_pointer()
        {}

        /**
         * @brief Has a pointer, and a deleter of its own making.
         *
         * @param[in] _pointer  the pointer.
         */
        RE_STD_CONSTEXPR explicit
        owned_pointer(
            const Pointer& _pointer
        )
            : deleter_room<Deleter>(),
              m_pointer(_pointer)
        {}

        /**
         * @brief Has a pointer and a deleter.
         *
         * @param[in] _pointer  the pointer.
         * @param[in] _deleter  what the deleter is made of.
         */
        template<typename Given>
        RE_STD_CONSTEXPR
        owned_pointer(
            const Pointer& _pointer,
            Given&&        _deleter
        )
            : deleter_room<Deleter>(re_std::forward<Given>(_deleter), 0),
              m_pointer(_pointer)
        {}

        owned_pointer(
            owned_pointer&&
        ) = delete;

        /**
         * @brief Deletes what it has, and takes what another has.
         *
         * @param[in,out] _other  the other.
         * @return this one.
         */
        RE_STD_CONSTEXPR_CPP20
        owned_pointer&
        operator=(
            owned_pointer&& _other
        ) RE_STD_NOEXCEPT
        {
            this->reset(_other.release());
            this->deleter() = re_std::forward<Deleter>(_other.deleter());

            return *this;
        }

        using deleter_room<Deleter>::deleter;

        /**
         * @brief Gives the pointer.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Pointer&
        pointer() const RE_STD_NOEXCEPT
        {
            return m_pointer;
        }

        /**
         * @brief Gives the pointer away.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR_CPP20
        Pointer
        release() RE_STD_NOEXCEPT
        {
            Pointer out = m_pointer;

            m_pointer = Pointer();

            return out;
        }

        /**
         * @brief Has another pointer, and deletes what was there.
         *
         * @param[in] _pointer  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        reset(
            Pointer _pointer
        ) RE_STD_NOEXCEPT
        {
            // a deleter may want a reference to it that is not const
            Pointer old = m_pointer;

            m_pointer = _pointer;
            if (old != Pointer())
            {
                this->deleter()(old);
            }

            return;
        }

        /**
         * @brief Exchanges what two have.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap(
            owned_pointer& _other
        ) RE_STD_NOEXCEPT
        {
            using re_std::swap;

            swap(m_pointer, _other.m_pointer);
            swap(this->deleter(), _other.deleter());

            return;
        }

    private:
        Pointer m_pointer;
    };

    // owned_pointer<Pointer, Deleter, false, false>
    //   class: one whose deleter stays where it is.
    template<typename Pointer,
             typename Deleter>
    class owned_pointer<Pointer, Deleter, false, false>
        : private deleter_room<Deleter>
    {
    public:
        /**
         * @brief Has no pointer.
         */
        RE_STD_CONSTEXPR
        owned_pointer()
            : deleter_room<Deleter>(),
              m_pointer()
        {}

        /**
         * @brief Has a pointer, and a deleter of its own making.
         *
         * @param[in] _pointer  the pointer.
         */
        RE_STD_CONSTEXPR explicit
        owned_pointer(
            const Pointer& _pointer
        )
            : deleter_room<Deleter>(),
              m_pointer(_pointer)
        {}

        /**
         * @brief Has a pointer and a deleter.
         *
         * @param[in] _pointer  the pointer.
         * @param[in] _deleter  what the deleter is made of.
         */
        template<typename Given>
        RE_STD_CONSTEXPR
        owned_pointer(
            const Pointer& _pointer,
            Given&&        _deleter
        )
            : deleter_room<Deleter>(re_std::forward<Given>(_deleter), 0),
              m_pointer(_pointer)
        {}

        owned_pointer(
            owned_pointer&&
        ) = delete;

        owned_pointer&
        operator=(
            owned_pointer&&
        ) = delete;

        using deleter_room<Deleter>::deleter;

        /**
         * @brief Gives the pointer.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Pointer&
        pointer() const RE_STD_NOEXCEPT
        {
            return m_pointer;
        }

        /**
         * @brief Gives the pointer away.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR_CPP20
        Pointer
        release() RE_STD_NOEXCEPT
        {
            Pointer out = m_pointer;

            m_pointer = Pointer();

            return out;
        }

        /**
         * @brief Has another pointer, and deletes what was there.
         *
         * @param[in] _pointer  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        reset(
            Pointer _pointer
        ) RE_STD_NOEXCEPT
        {
            // a deleter may want a reference to it that is not const
            Pointer old = m_pointer;

            m_pointer = _pointer;
            if (old != Pointer())
            {
                this->deleter()(old);
            }

            return;
        }

        /**
         * @brief Exchanges what two have.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap(
            owned_pointer& _other
        ) RE_STD_NOEXCEPT
        {
            using re_std::swap;

            swap(m_pointer, _other.m_pointer);
            swap(this->deleter(), _other.deleter());

            return;
        }

    private:
        Pointer m_pointer;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_OWNED_POINTER_HPP
