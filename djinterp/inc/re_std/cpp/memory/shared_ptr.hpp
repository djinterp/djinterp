/*******************************************************************************
* djinterp [re_std]                                               shared_ptr.hpp
*
* shared_ptr:
*   Owns an object together with every copy of itself, and deletes it when the
* last of them ends or points elsewhere. shared_ptr<T[]> and shared_ptr<T[N]>
* own arrays. A count that all of them have in common, in a block of its own,
* says how many there are (sp_control_block.hpp).
*
*   WHERE IT POINTS AND WHAT IT OWNS are two things: shared_ptr<int>(p, &p->n)
* points at a member and keeps the whole object.
*
*   WHAT IT IS MADE OF is asked first, as std does it: a pointer that delete, or
* delete[] for an array, can be written for, and that goes to where this one
* points; a deleter that can be moved and called with the pointer; and of an
* array none to a derived class. What fails to be made because there is no
* memory for the block deletes the object, so that nothing is lost.
*
*   PORTABILITY:
*   From C++11 on, with what C++17, C++20 and C++26 added: arrays, <=>, and the
* comparison of owners by owner_equal and owner_hash. Two pointers are ordered
* by less of the type that they have in common, which orders all of them.
* unique(), which std took away in C++20, is there below it.
*
*   THREADS: several may each have a shared_ptr of their own to one object; one
* that several have is for atomic_load and its kin (shared_ptr_atomic.hpp).
*
* HOW TO USE
* ----------
*   shared_ptr<int> p(new int(5)); or make_shared<int>(5), which asks for memory
* once; q = p; and either may end first.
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
* path:      /inc/re_std/cpp/memory/shared_ptr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_SHARED_PTR_HPP
#define RE_STD_MEMORY_SHARED_PTR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // nullptr_t, ptrdiff_t, size_t
#include <cstdlib>  // abort
// re_std
#include "../compare/compare"                   // compare_three_way
#include "../functional/hash.hpp"               // hash
#include "../functional/less.hpp"               // less
#include "../functional/reference_wrapper.hpp"  // reference_wrapper
#include "../type_traits/type_traits.hpp"       // enable_if, is_convertible
#include "../utility/declval.hpp"               // declval
#include "../utility/move.hpp"                  // move
#include "./bad_weak_ptr.hpp"                   // bad_weak_ptr
#include "./sp_control_block.hpp"               // the blocks that count
#include "./unique_ptr.hpp"                     // unique_ptr


namespace re_std
{

// declared here, since each knows the others
template<typename Type>
class shared_ptr;

template<typename Type>
class weak_ptr;

template<typename Type>
class enable_shared_from_this;

namespace internal
{

    // sp_can_delete
    //   trait: whether a shared_ptr<Type> can delete what a Given* points at by
    // itself: not what a void* does, 0, by delete, 1, or if Type is an array by
    // delete[], 2.
    template<typename Given,
             typename Type,
             int      How = ( (is_void<Given>::value)
                                  ? 0
                                  : (is_array<Type>::value ? 2 : 1) ),
             typename     = void>
    struct sp_can_delete
        : false_type
    {};

    // sp_can_delete<Given, Type, 1, void_t<...>>
    //   trait: where delete can be written.
    template<typename Given,
             typename Type>
    struct sp_can_delete<Given,
                         Type,
                         1,
                         void_t<decltype(delete re_std::declval<Given*>())> >
        : true_type
    {};

    // sp_can_delete<Given, Type, 2, void_t<...>>
    //   trait: where delete[] can be. The pointer is another expression than
    // above, since GCC takes delete and delete[] of the same one for one type.
    template<typename Given,
             typename Type>
    struct sp_can_delete<Given,
                         Type,
                         2,
                         void_t<decltype(
                             delete[] re_std::declval<Given* const&>())> >
        : true_type
    {};

    // sp_unasked
    //   struct: a last parameter that nobody gives.
    struct sp_unasked
    {};

    // sp_can_point
    //   trait: whether a shared_ptr<Type> can own what a Given* points at. Not
    // where Type is an array, and there is none of what that points at.
    template<typename Given,
             typename Type,
             typename = void>
    struct sp_can_point
        : conditional<is_array<Type>::value,
                      false_type,
                      is_convertible<Given*, Type*> >::type
    {};

    // sp_can_point<Given, Type[], void_t<...>>
    //   trait: of an array, where the elements differ in const alone.
    template<typename Given,
             typename Type>
    struct sp_can_point<Given, Type[], void_t<Given (*)[]> >
        : is_convertible<Given (*)[], Type (*)[]>
    {};

    // sp_can_point<Given, Type[Size], void_t<...>>
    //   trait: the same of an array of a length.
    template<typename    Given,
             typename    Type,
             std::size_t Size>
    struct sp_can_point<Given, Type[Size], void_t<Given (*)[Size]> >
        : is_convertible<Given (*)[Size], Type (*)[Size]>
    {};

    // sp_is_compatible
    //   trait: whether what a shared_ptr<Given> owns can be a
    // shared_ptr<Type>'s too.
    template<typename Given,
             typename Type>
    struct sp_is_compatible
        : is_convertible<Given*, Type*>
    {};

    // sp_is_compatible<Given[Size], Type[]>
    //   trait: an array of a length is one of any.
    template<typename    Given,
             typename    Type,
             std::size_t Size>
    struct sp_is_compatible<Given[Size], Type[]>
        : is_convertible<Given (*)[], Type (*)[]>
    {};

    // sp_can_call
    //   trait: whether a deleter can be moved, and called with a pointer.
    template<typename Deleter,
             typename Pointer,
             typename = void>
    struct sp_can_call
        : false_type
    {};

    // sp_can_call<Deleter, Pointer, void_t<...>>
    //   trait: where the call can be written.
    template<typename Deleter,
             typename Pointer>
    struct sp_can_call<Deleter,
                       Pointer,
                       void_t<decltype(re_std::declval<Deleter&>()(
                                  re_std::declval<Pointer&>()))> >
        : is_move_constructible<Deleter>
    {};

    // sp_delete
    //   struct: what deletes an object that came without a deleter. It is no
    // type that anyone can ask get_deleter for.
    template<typename Given,
             bool     IsArray>
    struct sp_delete
    {
        /**
         * @brief Deletes it.
         *
         * @param[in] _pointer  what new gave.
         */
        void
        operator()(
            Given* _pointer
        ) const
        {
            static_assert(sizeof(Given) >= 0u,
                "re_std: a shared_ptr is made of a pointer to a complete type");
            delete _pointer;

            return;
        }
    };

    // sp_delete<Given, true>
    //   struct: what deletes an array.
    template<typename Given>
    struct sp_delete<Given, true>
    {
        /**
         * @brief Deletes it.
         *
         * @param[in] _pointer  what new[] gave.
         */
        void
        operator()(
            Given* _pointer
        ) const
        {
            delete[] _pointer;

            return;
        }
    };

    /**
     * @brief Makes the block of an object that is there already; ends the
     *        object where no block can be made.
     *
     * @param[in]     _pointer  a pointer to it.
     * @param[in,out] _deleter  what ends it, which is moved from.
     * @param[in]     _alloc    the allocator.
     * @return the block.
     */
    template<typename Pointer,
             typename Deleter,
             typename Alloc>
    sp_control_block_base*
    sp_owned(
        const Pointer& _pointer,
        Deleter&       _deleter,
        const Alloc&   _alloc
    )
    {
        // what ends it
        struct doomed
        {
            const Pointer& pointer;
            Deleter&       deleter;
            bool           is_owned;

            ~doomed()
            {
                if (!is_owned)
                {
                    Pointer own = pointer;
                    deleter(own);
                }
            }
        };

        doomed                       guard = { _pointer, _deleter, false };
        sp_control_block_base* const out   =
            sp_cb_pointer<Pointer,
                          Deleter,
                          Alloc>::make(_alloc, _pointer, _deleter);
        guard.is_owned = true;

        return out;
    }

    // sp_access
    //   struct: what the functions of <memory> that are no members do with a
    // shared_ptr's insides.
    struct sp_access
    {
        /**
         * @brief Makes a shared_ptr of what it is to have.
         *
         * @param[in] _pointer  the pointer.
         * @param[in] _control  the block, which counts it already.
         * @return it.
         */
        template<typename Type>
        static
        shared_ptr<Type>
        made(
            typename shared_ptr<Type>::element_type* _pointer,
            sp_control_block_base*                   _control
        ) RE_STD_NOEXCEPT
        {
            shared_ptr<Type> out;

            out.m_pointer = _pointer;
            out.m_control = _control;
            out.link(_pointer, is_array<Type>());

            return out;
        }

        /**
         * @brief Gives the block.
         *
         * @param[in] _pointer  a shared_ptr or a weak_ptr.
         * @return a pointer to it, or null.
         */
        template<typename Pointer>
        static
        sp_control_block_base*
        control(
            const Pointer& _pointer
        ) RE_STD_NOEXCEPT
        {
            return _pointer.m_control;
        }
    };

}  // internal

// shared_ptr
//   class: a pointer to what it owns together with others; the last one of them
// deletes it. Type is what it points at, or an array, with a length or without.
template<typename Type>
class shared_ptr
{
public:
    // element_type
    //   type: what it points at; of an array, an element.
    typedef typename remove_extent<Type>::type element_type;

    // weak_type
    //   type: what looks at it without owning it.
    typedef weak_ptr<Type> weak_type;

    /**
     * @brief Owns nothing.
     */
    RE_STD_CONSTEXPR
    shared_ptr() RE_STD_NOEXCEPT
        : m_pointer(nullptr),
          m_control(nullptr)
    {}

    /**
     * @brief Owns nothing.
     */
    RE_STD_CONSTEXPR
    shared_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_pointer(nullptr),
          m_control(nullptr)
    {}

    /**
     * @brief Owns what a pointer points at, and deletes it in the end; at once,
     *        where there is no memory to count its owners.
     *
     * @param[in] _pointer  the pointer.
     */
    template<typename Given,
             typename enable_if<
                 ( (re_std::internal::sp_can_delete<Given, Type>::value) &&
                   (re_std::internal::sp_can_point<Given, Type>::value) ),
                 int>::type = 0>
    explicit
    shared_ptr(
        Given* _pointer
    )
        : m_pointer(_pointer),
          m_control(nullptr)
    {
        typedef re_std::internal::sp_delete<Given,
                                            is_array<Type>::value> deleter_type;

        deleter_type deleter;
        m_control = re_std::internal::sp_owned(_pointer,
                                               deleter,
                                               re_std::internal::sp_by_new());
        this->link(_pointer, is_array<Type>());
    }

    /**
     * @brief Owns it, and calls a deleter in the end.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     */
    template<typename Given,
             typename Deleter,
             typename enable_if<
                 ( (re_std::internal::sp_can_call<Deleter, Given*>::value) &&
                   (re_std::internal::sp_can_point<Given, Type>::value) ),
                 int>::type = 0>
    shared_ptr(
        Given*  _pointer,
        Deleter _deleter
    )
        : m_pointer(_pointer),
          m_control(nullptr)
    {
        m_control =
            re_std::internal::sp_owned(_pointer,
                                       _deleter,
                                       re_std::internal::sp_by_new());
        this->link(_pointer, is_array<Type>());
    }

    /**
     * @brief Owns it, and calls a deleter in the end, with memory for the count
     *        of an allocator.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     * @param[in] _alloc    the allocator.
     */
    template<typename Given,
             typename Deleter,
             typename Alloc,
             typename enable_if<
                 ( (re_std::internal::sp_can_call<Deleter, Given*>::value) &&
                   (re_std::internal::sp_can_point<Given, Type>::value) ),
                 int>::type = 0>
    shared_ptr(
        Given*  _pointer,
        Deleter _deleter,
        Alloc   _alloc
    )
        : m_pointer(_pointer),
          m_control(nullptr)
    {
        m_control = re_std::internal::sp_owned(_pointer, _deleter, _alloc);
        this->link(_pointer, is_array<Type>());
    }

    /**
     * @brief Owns nothing that there is, and calls a deleter in the end.
     *
     * @note  Whether the deleter takes null is asked in the last parameter,
     *        which no one gives: there it is not asked for a pointer that is
     *        not null, where a deleter that is a lambda expression of any type
     *        could have no answer (LWG 4110).
     * @param[in] _pointer  null, which the deleter is given.
     * @param[in] _deleter  what deletes it.
     */
    template<typename Deleter>
    shared_ptr(
        std::nullptr_t _pointer,
        Deleter        _deleter,
        typename enable_if<
            re_std::internal::sp_can_call<Deleter, std::nullptr_t>::value,
            re_std::internal::sp_unasked>::type = re_std::internal::sp_unasked()
    )
        : m_pointer(_pointer),
          m_control(nullptr)
    {
        m_control =
            re_std::internal::sp_owned(_pointer,
                                       _deleter,
                                       re_std::internal::sp_by_new());
    }

    /**
     * @brief Owns nothing that there is, and calls a deleter in the end, with
     *        memory for the count of an allocator.
     *
     * @note  Whether the deleter takes null is asked in the last parameter,
     *        which no one gives: there it is not asked for a pointer that is
     *        not null, where a deleter that is a lambda expression of any type
     *        could have no answer (LWG 4110).
     * @param[in] _pointer  null, which the deleter is given.
     * @param[in] _deleter  what deletes it.
     * @param[in] _alloc    the allocator.
     */
    template<typename Deleter,
             typename Alloc>
    shared_ptr(
        std::nullptr_t _pointer,
        Deleter        _deleter,
        Alloc          _alloc,
        typename enable_if<
            re_std::internal::sp_can_call<Deleter, std::nullptr_t>::value,
            re_std::internal::sp_unasked>::type = re_std::internal::sp_unasked()
    )
        : m_pointer(_pointer),
          m_control(nullptr)
    {
        m_control = re_std::internal::sp_owned(_pointer, _deleter, _alloc);
    }

    /**
     * @brief Points at something else and shares what another owns: a member of
     *        an object, and the object.
     *
     * @param[in] _other    what owns it.
     * @param[in] _pointer  where this one points.
     */
    template<typename Given>
    shared_ptr(
        const shared_ptr<Given>& _other,
        element_type*            _pointer
    ) RE_STD_NOEXCEPT
        : m_pointer(_pointer),
          m_control(_other.m_control)
    {
        this->count();
    }

    /**
     * @brief The same, and takes the place of the other.
     *
     * @param[in,out] _other    what owns it, and does not after that.
     * @param[in]     _pointer  where this one points.
     */
    template<typename Given>
    shared_ptr(
        shared_ptr<Given>&& _other,
        element_type*       _pointer
    ) RE_STD_NOEXCEPT
        : m_pointer(_pointer),
          m_control(_other.m_control)
    {
        _other.m_pointer = nullptr;
        _other.m_control = nullptr;
    }

    /**
     * @brief Shares what another owns.
     *
     * @param[in] _other  the other one.
     */
    shared_ptr(
        const shared_ptr& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.m_pointer),
          m_control(_other.m_control)
    {
        this->count();
    }

    /**
     * @brief Shares what one of another type owns.
     *
     * @param[in] _other  the other one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    shared_ptr(
        const shared_ptr<Given>& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.m_pointer),
          m_control(_other.m_control)
    {
        this->count();
    }

    /**
     * @brief Takes the place of another.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     */
    shared_ptr(
        shared_ptr&& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.m_pointer),
          m_control(_other.m_control)
    {
        _other.m_pointer = nullptr;
        _other.m_control = nullptr;
    }

    /**
     * @brief Takes the place of one of another type.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    shared_ptr(
        shared_ptr<Given>&& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.m_pointer),
          m_control(_other.m_control)
    {
        _other.m_pointer = nullptr;
        _other.m_control = nullptr;
    }

    /**
     * @brief Shares what a weak_ptr looks at.
     *
     * @note  Throws bad_weak_ptr where that is gone.
     * @param[in] _other  the other one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    explicit
    shared_ptr(
        const weak_ptr<Given>& _other
    )
        : m_pointer(nullptr),
          m_control(nullptr)
    {
        if ( (_other.m_control == nullptr) ||
             (!_other.m_control->add_ref_if_nonzero()) )
        {
            #if RE_STD_HAS_EXCEPTIONS
                throw bad_weak_ptr();
            #else
                std::abort();
            #endif
        }
        m_control = _other.m_control;
        m_pointer = _other.m_pointer;
    }

    /**
     * @brief Takes what a unique_ptr owns, and its deleter, or a reference to
     *        that where it has one.
     *
     * @param[in,out] _other  what owns it; it does still where there is no
     *                        memory to count the owners.
     */
    template<typename Given,
             typename Deleter,
             typename enable_if<
                 ( (re_std::internal::sp_is_compatible<Given, Type>::value) &&
                   (is_convertible<typename unique_ptr<Given, Deleter>::pointer,
                                   element_type*>::value) ),
                 int>::type = 0>
    shared_ptr(
        unique_ptr<Given, Deleter>&& _other
    )
        : m_pointer(nullptr),
          m_control(nullptr)
    {
        typedef typename unique_ptr<Given, Deleter>::pointer pointer;

        if (_other.get() != pointer())
        {
            this->own(_other, is_reference<Deleter>());
            m_pointer = _other.get();
            this->link(_other.get(), is_array<Type>());
            _other.release();
        }
    }

    /**
     * @brief Owns it no more; the last one that does deletes it.
     */
    ~shared_ptr()
    {
        if (m_control != nullptr)
        {
            m_control->release();
        }
    }

    /**
     * @brief Shares what another owns, and not what it owned.
     *
     * @param[in] _other  the other one.
     * @return this one.
     */
    shared_ptr&
    operator=(
        const shared_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Shares what one of another type owns, and not what it owned.
     *
     * @param[in] _other  the other one.
     * @return this one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    shared_ptr&
    operator=(
        const shared_ptr<Given>& _other
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Takes the place of another, and does not own what it did.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     * @return this one.
     */
    shared_ptr&
    operator=(
        shared_ptr&& _other
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(re_std::move(_other)).swap(*this);

        return *this;
    }

    /**
     * @brief Takes the place of one of another type, and does not own what it
     *        did.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     * @return this one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    shared_ptr&
    operator=(
        shared_ptr<Given>&& _other
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(re_std::move(_other)).swap(*this);

        return *this;
    }

    /**
     * @brief Takes what a unique_ptr owns, and does not own what it did.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     * @return this one.
     */
    template<typename Given,
             typename Deleter,
             typename enable_if<
                 ( (re_std::internal::sp_is_compatible<Given, Type>::value) &&
                   (is_convertible<typename unique_ptr<Given, Deleter>::pointer,
                                   element_type*>::value) ),
                 int>::type = 0>
    shared_ptr&
    operator=(
        unique_ptr<Given, Deleter>&& _other
    )
    {
        shared_ptr(re_std::move(_other)).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges what two own.
     *
     * @param[in,out] _other  the other one.
     */
    void
    swap(
        shared_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        element_type* const pointer = m_pointer;
        re_std::internal::sp_control_block_base* const control = m_control;

        m_pointer        = _other.m_pointer;
        m_control        = _other.m_control;
        _other.m_pointer = pointer;
        _other.m_control = control;

        return;
    }

    /**
     * @brief Owns nothing any more.
     */
    void
    reset() RE_STD_NOEXCEPT
    {
        shared_ptr().swap(*this);

        return;
    }

    /**
     * @brief Owns something else.
     *
     * @param[in] _pointer  the pointer.
     */
    template<typename Given,
             typename enable_if<
                 ( (re_std::internal::sp_can_delete<Given, Type>::value) &&
                   (re_std::internal::sp_can_point<Given, Type>::value) ),
                 int>::type = 0>
    void
    reset(
        Given* _pointer
    )
    {
        shared_ptr(_pointer).swap(*this);

        return;
    }

    /**
     * @brief Owns something else, and calls a deleter in the end.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     */
    template<typename Given,
             typename Deleter,
             typename enable_if<
                 ( (re_std::internal::sp_can_call<Deleter, Given*>::value) &&
                   (re_std::internal::sp_can_point<Given, Type>::value) ),
                 int>::type = 0>
    void
    reset(
        Given*  _pointer,
        Deleter _deleter
    )
    {
        shared_ptr(_pointer, re_std::move(_deleter)).swap(*this);

        return;
    }

    /**
     * @brief The same, with memory of an allocator.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     * @param[in] _alloc    the allocator.
     */
    template<typename Given,
             typename Deleter,
             typename Alloc,
             typename enable_if<
                 ( (re_std::internal::sp_can_call<Deleter, Given*>::value) &&
                   (re_std::internal::sp_can_point<Given, Type>::value) ),
                 int>::type = 0>
    void
    reset(
        Given*  _pointer,
        Deleter _deleter,
        Alloc   _alloc
    )
    {
        shared_ptr(_pointer, re_std::move(_deleter), _alloc).swap(*this);

        return;
    }

    /**
     * @brief Gives the pointer.
     *
     * @return the pointer.
     */
    element_type*
    get() const RE_STD_NOEXCEPT
    {
        return m_pointer;
    }

    /**
     * @brief Gives what it points at.
     *
     * @pre   It points at something.
     * @return a reference to it.
     */
    typename add_lvalue_reference<element_type>::type
    operator*() const RE_STD_NOEXCEPT
    {
        return *m_pointer;
    }

    /**
     * @brief Gives the pointer, for a member of what it points at.
     *
     * @return the pointer.
     */
    element_type*
    operator->() const RE_STD_NOEXCEPT
    {
        return m_pointer;
    }

    /**
     * @brief Gives an element of an array.
     *
     * @param[in] _index  its number.
     * @pre   There is one of that number.
     * @return a reference to it.
     */
    template<typename Held = Type,
             typename enable_if<is_array<Held>::value,
                                int>::type = 0>
    typename add_lvalue_reference<
        typename shared_ptr<Held>::element_type>::type
    operator[](
        std::ptrdiff_t _index
    ) const
    {
        return m_pointer[_index];
    }

    /**
     * @brief Says how many own it.
     *
     * @return the count, which another thread may have changed by then.
     */
    long
    use_count() const RE_STD_NOEXCEPT
    {
        return (m_control != nullptr) ? m_control->use_count() : 0L;
    }

#if (!RE_STD_LANG_IS_CPP20_OR_HIGHER)
    /**
     * @brief Says whether no other owns it. std has it no more from C++20 on.
     *
     * @return true if so.
     */
    bool
    unique() const RE_STD_NOEXCEPT
    {
        return this->use_count() == 1L;
    }
#endif

    /**
     * @brief Says whether it points at something.
     *
     * @return false where it does not.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_pointer != nullptr;
    }

    /**
     * @brief Says whether what it owns comes before what a shared_ptr has to do
     *        with, by the block that counts.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_before(
        const shared_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        typedef re_std::internal::sp_control_block_base* control;

        return less<control>()(m_control,
                               re_std::internal::sp_access::control(_other));
    }

    /**
     * @brief Says whether what it owns comes before what a weak_ptr has to do
     *        with, by the block that counts.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_before(
        const weak_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        typedef re_std::internal::sp_control_block_base* control;

        return less<control>()(m_control,
                               re_std::internal::sp_access::control(_other));
    }

    /**
     * @brief Says whether a shared_ptr has to do with the same.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_equal(
        const shared_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        return m_control == re_std::internal::sp_access::control(_other);
    }

    /**
     * @brief Says whether a weak_ptr has to do with the same.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_equal(
        const weak_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        return m_control == re_std::internal::sp_access::control(_other);
    }

    /**
     * @brief Gives a number for what counts, the same for all that have to do
     *        with it.
     *
     * @return the hash.
     */
    std::size_t
    owner_hash() const RE_STD_NOEXCEPT
    {
        return hash<re_std::internal::sp_control_block_base*>()(m_control);
    }

private:
    // those that share with it, and those that look into it
    template<typename Other>
    friend class shared_ptr;

    template<typename Other>
    friend class weak_ptr;

    friend struct re_std::internal::sp_access;

    /**
     * @brief Counts one more, where something is owned.
     */
    void
    count() RE_STD_NOEXCEPT
    {
        if (m_control != nullptr)
        {
            m_control->add_ref();
        }

        return;
    }

    /**
     * @brief Makes the block for what a unique_ptr owns, whose deleter is moved
     *        into it.
     *
     * @param[in,out] _owner  the unique_ptr.
     */
    template<typename Owner>
    void
    own(
        Owner& _owner,
        false_type
    )
    {
        typedef typename Owner::pointer      pointer;
        typedef typename Owner::deleter_type deleter;

        m_control = re_std::internal::sp_cb_pointer<
            pointer,
            deleter,
            re_std::internal::sp_by_new>::make(re_std::internal::sp_by_new(),
                                               _owner.get(),
                                               _owner.get_deleter());

        return;
    }

    /**
     * @brief Makes it with a reference to the deleter.
     *
     * @param[in,out] _owner  the unique_ptr.
     */
    template<typename Owner>
    void
    own(
        Owner& _owner,
        true_type
    )
    {
        typedef typename Owner::pointer pointer;
        typedef reference_wrapper<
            typename remove_reference<
                typename Owner::deleter_type>::type> deleter;

        deleter to(_owner.get_deleter());
        m_control = re_std::internal::sp_cb_pointer<
            pointer,
            deleter,
            re_std::internal::sp_by_new>::make(re_std::internal::sp_by_new(),
                                               _owner.get(),
                                               to);

        return;
    }

    /**
     * @brief Does nothing for an array.
     */
    template<typename Given>
    void
    link(
        const Given&,
        true_type
    ) RE_STD_NOEXCEPT
    {
        return;
    }

    /**
     * @brief Tells an object that wants to know it what owns it.
     *
     * @param[in] _pointer  the pointer that was given.
     */
    template<typename Given>
    void
    link(
        Given* const& _pointer,
        false_type
    ) RE_STD_NOEXCEPT
    {
        this->tell(_pointer, _pointer);

        return;
    }

    /**
     * @brief Does nothing where a deleter had something else than a pointer.
     */
    template<typename Given>
    void
    link(
        const Given&,
        false_type
    ) RE_STD_NOEXCEPT
    {
        return;
    }

    /**
     * @brief Tells one whose class derives from enable_shared_from_this.
     *
     * @param[in] _base     that base of the object.
     * @param[in] _pointer  the object.
     */
    template<typename Base,
             typename Given>
    typename enable_if<
        is_convertible<Given*, const enable_shared_from_this<Base>*>::value,
        void>::type
    tell(
        const enable_shared_from_this<Base>* _base,
        Given*                               _pointer
    ) RE_STD_NOEXCEPT
    {
        typedef typename remove_cv<Given>::type bare_type;

        if ( (_base != nullptr) &&
             (_base->m_weak.expired()) )
        {
            _base->m_weak = shared_ptr<bare_type>(*this,
                                                  const_cast<
                                                      bare_type*>(_pointer));
        }

        return;
    }

    // tell
    //   function: does nothing for any other.
    void
    tell(
        ...
    ) const RE_STD_NOEXCEPT
    {
        return;
    }

    // m_pointer, m_control
    //   members: where it points, and the block that counts its owners.
    element_type*                            m_pointer;
    re_std::internal::sp_control_block_base* m_control;
};


//==============================================================================
// 3.  COMPARISONS
//==============================================================================

/**
 * @brief Says whether two point at the same.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename TypeB>
bool
operator==(
    const shared_ptr<TypeA>& _a,
    const shared_ptr<TypeB>& _b
) RE_STD_NOEXCEPT
{
    return _a.get() == _b.get();
}

/**
 * @brief Says whether one points nowhere.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator==(
    const shared_ptr<Type>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return !_pointer;
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
/**
 * @brief Orders two, by where they point.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return their order.
 */
template<typename TypeA,
         typename TypeB>
strong_ordering
operator<=>(
    const shared_ptr<TypeA>& _a,
    const shared_ptr<TypeB>& _b
) RE_STD_NOEXCEPT
{
    return compare_three_way()(_a.get(), _b.get());
}

/**
 * @brief Orders a pointer and the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return their order.
 */
template<typename Type>
strong_ordering
operator<=>(
    const shared_ptr<Type>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<Type>::element_type* pointer;

    return compare_three_way()(_pointer.get(), static_cast<pointer>(nullptr));
}
#else
/**
 * @brief Says whether two point at something else.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename TypeB>
bool
operator!=(
    const shared_ptr<TypeA>& _a,
    const shared_ptr<TypeB>& _b
) RE_STD_NOEXCEPT
{
    return _a.get() != _b.get();
}

/**
 * @brief Says whether one comes before another, by where they point.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename TypeB>
bool
operator<(
    const shared_ptr<TypeA>& _a,
    const shared_ptr<TypeB>& _b
) RE_STD_NOEXCEPT
{
    typedef typename common_type<
        typename shared_ptr<TypeA>::element_type*,
        typename shared_ptr<TypeB>::element_type*>::type common_pointer;

    return less<common_pointer>()(_a.get(), _b.get());
}

/**
 * @brief Says whether one comes after another.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename TypeB>
bool
operator>(
    const shared_ptr<TypeA>& _a,
    const shared_ptr<TypeB>& _b
) RE_STD_NOEXCEPT
{
    return _b < _a;
}

/**
 * @brief Says whether one does not come after another.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename TypeB>
bool
operator<=(
    const shared_ptr<TypeA>& _a,
    const shared_ptr<TypeB>& _b
) RE_STD_NOEXCEPT
{
    return !(_b < _a);
}

/**
 * @brief Says whether one does not come before another.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename TypeB>
bool
operator>=(
    const shared_ptr<TypeA>& _a,
    const shared_ptr<TypeB>& _b
) RE_STD_NOEXCEPT
{
    return !(_a < _b);
}

/**
 * @brief Says whether one points nowhere.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator==(
    std::nullptr_t,
    const shared_ptr<Type>& _pointer
) RE_STD_NOEXCEPT
{
    return !_pointer;
}

/**
 * @brief Says whether one points at something.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator!=(
    const shared_ptr<Type>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_pointer);
}

/**
 * @brief Says whether one points at something.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator!=(
    std::nullptr_t,
    const shared_ptr<Type>& _pointer
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_pointer);
}

/**
 * @brief Says whether a pointer comes before the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator<(
    const shared_ptr<Type>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<Type>::element_type* pointer;

    return less<pointer>()(_pointer.get(), nullptr);
}

/**
 * @brief Says whether the null pointer comes before a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator<(
    std::nullptr_t,
    const shared_ptr<Type>& _pointer
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<Type>::element_type* pointer;

    return less<pointer>()(nullptr, _pointer.get());
}

/**
 * @brief Says whether a pointer comes after the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator>(
    const shared_ptr<Type>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return nullptr < _pointer;
}

/**
 * @brief Says whether the null pointer comes after a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator>(
    std::nullptr_t,
    const shared_ptr<Type>& _pointer
) RE_STD_NOEXCEPT
{
    return _pointer < nullptr;
}

/**
 * @brief Says whether a pointer does not come after the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator<=(
    const shared_ptr<Type>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return !(nullptr < _pointer);
}

/**
 * @brief Says whether the null pointer does not come after a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator<=(
    std::nullptr_t,
    const shared_ptr<Type>& _pointer
) RE_STD_NOEXCEPT
{
    return !(_pointer < nullptr);
}

/**
 * @brief Says whether a pointer does not come before the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator>=(
    const shared_ptr<Type>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return !(_pointer < nullptr);
}

/**
 * @brief Says whether the null pointer does not come before a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type>
bool
operator>=(
    std::nullptr_t,
    const shared_ptr<Type>& _pointer
) RE_STD_NOEXCEPT
{
    return !(nullptr < _pointer);
}
#endif


//==============================================================================
// 4.  WHAT IS DEDUCED
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    // shared_ptr(weak_ptr), shared_ptr(unique_ptr)
    //   deduction guides: one of the same type.
    template<typename Type>
    shared_ptr(weak_ptr<Type>) -> shared_ptr<Type>;

    template<typename Type,
             typename Deleter>
    shared_ptr(unique_ptr<Type, Deleter>) -> shared_ptr<Type>;
#endif

}  // re_std

// each of the two makes the other
#include "./weak_ptr.hpp"  // weak_ptr

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SHARED_PTR_HPP
