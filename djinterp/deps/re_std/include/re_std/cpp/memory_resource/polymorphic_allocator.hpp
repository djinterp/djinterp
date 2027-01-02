/*******************************************************************************
* re_std [memory_resource]                             polymorphic_allocator.hpp
*
* an allocator that asks a memory_resource:
*   A container of one type, vector<int, polymorphic_allocator<int> >, which is
* pmr::vector<int>, can take its memory from anywhere: the allocator has a
* pointer to a memory_resource, and asks that. What the container's elements
* need they get from the same resource, if they take an allocator that this one
* can be turned into: so do the strings of a pmr::vector<pmr::string>.
*
*   A COPY OF A CONTAINER asks the default resource, not the one that the
* container asks, and assigning to a container leaves its resource as it is: a
* resource must be there as long as what asks it, and a copy may be there for
* longer.
*
*   std has it from C++17, and new_object and the like from C++20; re_std has it
* all at every level. Below C++11 a container makes an element of one value
* only, and what takes an allocator is given it after that value; the members of
* a pair do not get it there.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::polymorphic_allocator, part of re_std's
* <memory_resource>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/memory_resource/polymorphic_allocator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AN ELEMENT AND ITS ALLOCATOR
    ----------------------------
2.  POLYMORPHIC_ALLOCATOR
    ---------------------
3.  WHETHER TWO ARE EQUAL
    ---------------------
*/

#ifndef RE_STD_MEMORY_RESOURCE_POLYMORPHIC_ALLOCATOR_HPP
#define RE_STD_MEMORY_RESOURCE_POLYMORPHIC_ALLOCATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../memory/aligned_memory.hpp"     // max_alignment
#include "../new/bad_array_new_length.hpp"  // bad_array_new_length
#include "../type_traits/alignment_of.hpp"  // alignment_of
#include "./default_resource.hpp"           // get_default_resource
#include "./memory_resource.hpp"            // memory_resource
#include "./polymorphic_allocator_fwd.hpp"  // the default type
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../memory/uninitialized_construct_using_allocator.hpp"  // it
    #include "../utility/forward.hpp"                                 // forward
#endif

// std
#include <cstddef>  // size_t, ptrdiff_t
#include <new>      // placement new
#if !RE_STD_HAS_EXCEPTIONS
    #include <cstdlib>  // abort
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  AN ELEMENT AND ITS ALLOCATOR
//==============================================================================

    /**
     * @brief Refuses a count of objects that take more room than there can be.
     *
     * @param[in] _count  how many.
     * @param[in] _size   the size of one.
     * @throws bad_array_new_length where it is too many.
     */
    inline
    void
    resource_check_count(
        std::size_t _count,
        std::size_t _size
    )
    {
        if (_count > static_cast<std::size_t>(-1) / _size)
        {
            #if RE_STD_HAS_EXCEPTIONS
                throw bad_array_new_length();
            #else
                std::abort();
            #endif
        }

        return;
    }

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

    // takes_resource
    //   trait: whether a Type has an allocator_type that an Allocator can be
    // turned into: uses_allocator, which needs C++11.
    template<typename Type,
             typename Allocator>
    struct takes_resource
    {
        // yes, no
        //   type: the answers, which have two sizes.
        typedef char no;

        struct yes
        {
            char answer[2];
        };

        // has
        //   function: declared only: whether there is such a type.
        template<typename Other>
        static yes has(typename Other::allocator_type*);

        template<typename Other>
        static no has(...);

        // turns
        //   trait: whether the Allocator can be turned into it.
        template<typename Other,
                 bool     Has>
        struct turns
        {
            static const bool value = false;
        };

        template<typename Other>
        struct turns<Other, true>
        {
            static const Allocator& given();
            static yes take(typename Other::allocator_type);
            static no take(...);

            static const bool value = (sizeof(take(given())) == sizeof(yes));
        };

        // value
        //   constant: whether both are so.
        static const bool value =
            turns<Type, sizeof(has<Type>(0)) == sizeof(yes)>::value;
    };

    // resource_element
    //   struct: makes an element that takes no allocator.
    template<bool Takes>
    struct resource_element
    {
        /**
         * @brief Makes one of nothing.
         *
         * @param[in] _place  where.
         */
        template<typename Type,
                 typename Allocator>
        static
        void
        make(
            Type* _place,
            const Allocator&
        )
        {
            ::new (static_cast<void*>(_place)) Type();

            return;
        }

        /**
         * @brief Makes one of a value.
         *
         * @param[in] _place  where.
         * @param[in] _value  the value.
         */
        template<typename Type,
                 typename Allocator,
                 typename Value>
        static
        void
        make(
            Type* _place,
            const Allocator&,
            const Value& _value
        )
        {
            ::new (static_cast<void*>(_place)) Type(_value);

            return;
        }
    };

    // resource_element<true>
    //   struct: makes one that takes an allocator, after its value.
    template<>
    struct resource_element<true>
    {
        /**
         * @brief Makes one of nothing.
         *
         * @param[in] _place      where.
         * @param[in] _allocator  the allocator.
         */
        template<typename Type,
                 typename Allocator>
        static
        void
        make(
            Type*            _place,
            const Allocator& _allocator
        )
        {
            ::new (static_cast<void*>(_place)) Type(_allocator);

            return;
        }

        /**
         * @brief Makes one of a value.
         *
         * @param[in] _place      where.
         * @param[in] _allocator  the allocator.
         * @param[in] _value      the value.
         */
        template<typename Type,
                 typename Allocator,
                 typename Value>
        static
        void
        make(
            Type*            _place,
            const Allocator& _allocator,
            const Value&     _value
        )
        {
            ::new (static_cast<void*>(_place)) Type(_value,
                                                    _allocator);

            return;
        }
    };

#endif  // !RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

namespace pmr
{


//==============================================================================
// 2.  POLYMORPHIC_ALLOCATOR
//==============================================================================

// polymorphic_allocator<Type>
//   class: that allocator.
template<typename Type>
class polymorphic_allocator
{
public:
    // value_type
    //   type: what it gives memory for.
    typedef Type value_type;

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

    // pointer, const_pointer, reference, const_reference, size_type,
    // difference_type, rebind
    //   type: what a container of C++98 asks its allocator for, and
    // allocator_traits says from C++11.
    typedef Type*          pointer;
    typedef const Type*    const_pointer;
    typedef Type&          reference;
    typedef const Type&    const_reference;
    typedef std::size_t    size_type;
    typedef std::ptrdiff_t difference_type;

    template<typename Other>
    struct rebind
    {
        typedef polymorphic_allocator<Other> other;
    };

#endif  // !RE_STD_LANG_IS_CPP11_OR_HIGHER

    // ---------------------------------------------------------------
    // construction
    // ---------------------------------------------------------------

    /**
     * @brief Makes an allocator that asks what is the default resource now.
     */
    polymorphic_allocator() RE_STD_NOEXCEPT
        : m_resource(pmr::get_default_resource())
    {}

    /**
     * @brief Makes an allocator that asks a resource. A pointer to one is
     *        enough where an allocator is taken.
     *
     * @param[in] _resource  the resource, not null.
     */
    polymorphic_allocator(
        memory_resource* _resource
    ) RE_STD_NOEXCEPT
        : m_resource(_resource)
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an allocator that asks the same resource.
     *
     * @param[in] _other  the allocator.
     */
    polymorphic_allocator(
        const polymorphic_allocator& _other
    ) = default;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an allocator that asks the same resource for another type.
     *
     * @param[in] _other  the allocator.
     */
    template<typename Other>
    polymorphic_allocator(
        const polymorphic_allocator<Other>& _other
    ) RE_STD_NOEXCEPT
        : m_resource(_other.resource())
    {}

    // ---------------------------------------------------------------
    // memory
    // ---------------------------------------------------------------

    /**
     * @brief Gives memory for objects.
     *
     * @param[in] _count  how many.
     * @return the memory; throws bad_array_new_length where they are more than
     *         there can be, and what the resource throws.
     */
    RE_STD_NODISCARD
    Type*
    allocate(
        std::size_t _count
    )
    {
        re_std::internal::resource_check_count(_count,
                                               sizeof(Type));

        return static_cast<Type*>(
            m_resource->allocate(_count * sizeof(Type),
                                 alignment_of<Type>::value));
    }

    /**
     * @brief Takes that memory back.
     *
     * @param[in] _memory  the memory.
     * @param[in] _count   how many objects it is for.
     */
    void
    deallocate(
        Type*       _memory,
        std::size_t _count
    )
    {
        m_resource->deallocate(_memory,
                               _count * sizeof(Type),
                               alignment_of<Type>::value);

        return;
    }

    /**
     * @brief Gives memory for anything (C++20).
     *
     * @param[in] _bytes      how much.
     * @param[in] _alignment  the alignment.
     * @return the memory.
     */
    RE_STD_NODISCARD
    void*
    allocate_bytes(
        std::size_t _bytes,
        std::size_t _alignment = re_std::internal::max_alignment::value
    )
    {
        return m_resource->allocate(_bytes,
                                    _alignment);
    }

    /**
     * @brief Takes that memory back (C++20).
     *
     * @param[in] _memory     the memory.
     * @param[in] _bytes      how much, as allocate_bytes was told.
     * @param[in] _alignment  the alignment, as allocate_bytes was told.
     */
    void
    deallocate_bytes(
        void*       _memory,
        std::size_t _bytes,
        std::size_t _alignment = re_std::internal::max_alignment::value
    )
    {
        m_resource->deallocate(_memory,
                               _bytes,
                               _alignment);

        return;
    }

    /**
     * @brief Gives memory for objects of any type (C++20).
     *
     * @param[in] _count  how many.
     * @return the memory; throws bad_array_new_length where they are more than
     *         there can be.
     */
    template<typename Object>
    RE_STD_NODISCARD
    Object*
    allocate_object(
        std::size_t _count = 1
    )
    {
        re_std::internal::resource_check_count(_count,
                                               sizeof(Object));

        return static_cast<Object*>(
            allocate_bytes(_count * sizeof(Object),
                           alignment_of<Object>::value));
    }

    /**
     * @brief Takes that memory back (C++20).
     *
     * @param[in] _memory  the memory.
     * @param[in] _count   how many objects it is for.
     */
    template<typename Object>
    void
    deallocate_object(
        Object*     _memory,
        std::size_t _count = 1
    )
    {
        deallocate_bytes(_memory,
                         _count * sizeof(Object),
                         alignment_of<Object>::value);

        return;
    }

    // ---------------------------------------------------------------
    // objects
    // ---------------------------------------------------------------

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an object in memory of the resource, which goes on to it if
     *        it takes an allocator (C++20).
     *
     * @param[in] _args  the arguments for it, forwarded.
     * @return a pointer to it, for delete_object.
     */
    template<typename    Object,
             typename... Args>
    RE_STD_NODISCARD
    Object*
    new_object(
        Args&&... _args
    )
    {
        Object* const object = this->template allocate_object<Object>();

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                construct(object,
                          re_std::forward<Args>(_args)...);
            }
            catch (...)
            {
                deallocate_object(object);

                throw;
            }
        #else
            construct(object,
                      re_std::forward<Args>(_args)...);
        #endif

        return object;
    }

    /**
     * @brief Makes an object in memory that is there. If it takes an allocator
     *        it is given this one, and so are the members of a pair.
     *
     * @param[in] _place  where.
     * @param[in] _args   the arguments for it, forwarded.
     */
    template<typename    Object,
             typename... Args>
    void
    construct(
        Object*   _place,
        Args&&... _args
    )
    {
        re_std::uninitialized_construct_using_allocator(
            _place,
            *this,
            re_std::forward<Args>(_args)...);

        return;
    }

#else

    /**
     * @brief Makes an object of nothing in memory of the resource, which goes
     *        on to it if it takes an allocator.
     *
     * @return a pointer to it, for delete_object.
     */
    template<typename Object>
    Object*
    new_object()
    {
        Object* const object = this->template allocate_object<Object>();

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                construct(object);
            }
            catch (...)
            {
                deallocate_object(object);

                throw;
            }
        #else
            construct(object);
        #endif

        return object;
    }

    /**
     * @brief Makes an object of a value in memory of the resource, which goes
     *        on to it if it takes an allocator.
     *
     * @param[in] _value  the value.
     * @return a pointer to it, for delete_object.
     */
    template<typename Object,
             typename Value>
    Object*
    new_object(
        const Value& _value
    )
    {
        Object* const object = this->template allocate_object<Object>();

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                construct(object,
                          _value);
            }
            catch (...)
            {
                deallocate_object(object);

                throw;
            }
        #else
            construct(object,
                      _value);
        #endif

        return object;
    }

    /**
     * @brief Makes an object of nothing in memory that is there. If it takes
     *        an allocator it is given this one.
     *
     * @param[in] _place  where.
     */
    template<typename Object>
    void
    construct(
        Object* _place
    )
    {
        re_std::internal::resource_element<
            re_std::internal::takes_resource<
                Object,
                polymorphic_allocator>::value>::make(_place,
                                                     *this);

        return;
    }

    /**
     * @brief Makes an object of a value in memory that is there. If it takes
     *        an allocator it is given this one after the value.
     *
     * @param[in] _place  where.
     * @param[in] _value  the value.
     */
    template<typename Object,
             typename Value>
    void
    construct(
        Object*      _place,
        const Value& _value
    )
    {
        re_std::internal::resource_element<
            re_std::internal::takes_resource<
                Object,
                polymorphic_allocator>::value>::make(_place,
                                                     *this,
                                                     _value);

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys an object, and leaves its memory.
     *
     * @param[in] _object  the object.
     */
    template<typename Object>
    void
    destroy(
        Object* _object
    )
    {
        _object->~Object();

        return;
    }

    /**
     * @brief Destroys an object that new_object made, and takes its memory back
     *        (C++20).
     *
     * @param[in] _object  the object.
     */
    template<typename Object>
    void
    delete_object(
        Object* _object
    )
    {
        destroy(_object);
        deallocate_object(_object);

        return;
    }

    // ---------------------------------------------------------------
    // the resource
    // ---------------------------------------------------------------

    /**
     * @brief Finds the allocator for a copy of a container that has this one.
     *
     * @return one that asks the default resource.
     */
    polymorphic_allocator
    select_on_container_copy_construction() const
    {
        return polymorphic_allocator();
    }

    /**
     * @brief Finds the resource that it asks.
     *
     * @return a pointer to it.
     */
    memory_resource*
    resource() const RE_STD_NOEXCEPT
    {
        return m_resource;
    }

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Finds the most objects there can be, for a container of C++98.
     *
     * @return the count.
     */
    std::size_t
    max_size() const RE_STD_NOEXCEPT
    {
        return static_cast<std::size_t>(-1) / sizeof(Type);
    }

#endif  // !RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Tests whether what one of the two gives the other can take back.
     *        It is a friend, so that a pointer to a resource will do for one.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return whether.
     */
    RE_STD_NODISCARD friend
    bool
    operator==(
        const polymorphic_allocator& _a,
        const polymorphic_allocator& _b
    ) RE_STD_NOEXCEPT
    {
        return (*_a.m_resource == *_b.m_resource);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Tests whether that is not so. C++20 makes it of ==.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return whether.
     */
    RE_STD_NODISCARD friend
    bool
    operator!=(
        const polymorphic_allocator& _a,
        const polymorphic_allocator& _b
    ) RE_STD_NOEXCEPT
    {
        return (!(*_a.m_resource == *_b.m_resource));
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    // an allocator that a container has does not change its resource
    RE_STD_DELETED_FN(
        polymorphic_allocator& operator=(const polymorphic_allocator&))

    // m_resource
    //   member: what it asks.
    memory_resource* m_resource;
};


//==============================================================================
// 3.  WHETHER TWO ARE EQUAL
//==============================================================================

/**
 * @brief Tests whether what one allocator gives another, of another type, can
 *        take back.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return whether.
 */
template<typename Type1,
         typename Type2>
RE_STD_NODISCARD
bool
operator==(
    const polymorphic_allocator<Type1>& _a,
    const polymorphic_allocator<Type2>& _b
) RE_STD_NOEXCEPT
{
    return (*_a.resource() == *_b.resource());
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests whether that is not so. C++20 makes it of ==.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return whether.
 */
template<typename Type1,
         typename Type2>
RE_STD_NODISCARD
bool
operator!=(
    const polymorphic_allocator<Type1>& _a,
    const polymorphic_allocator<Type2>& _b
) RE_STD_NOEXCEPT
{
    return (!(*_a.resource() == *_b.resource()));
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_POLYMORPHIC_ALLOCATOR_HPP
