/*******************************************************************************
* djinterp [re_std]                                         sp_control_block.hpp
*
* The control blocks of shared_ptr and weak_ptr:
*   What the pointers to one object have in common: how many own it, how many
* look at it, what ends it, and what ends the block itself. A block is made in
* one of two ways: for an object that is there already, with what deletes it;
* or with the objects in the same piece of memory, which is what make_shared
* and allocate_shared do.
*
*   ALL THAT OWN COUNT FOR ONE THAT LOOKS, so that the block is there as long as
* anyone has it.
*
*   ALLOCATORS: memory is asked for in units as big as they are aligned, so that
* a block is aligned as its objects ask; objects are made and ended by an
* allocator that is told of their type, but those of the forms for_overwrite.
*
*   ATOMICS: RE_STD_HAS_SP_ATOMICS is 1 where the compiler has operations of its
* own: __atomic_* of GCC, Clang and Intel, _Interlocked* of MSVC. Where it is 0
* two threads must not have pointers to one object.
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
* path:      /inc/re_std/cpp/memory/sp_control_block.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_SP_CONTROL_BLOCK_HPP
#define RE_STD_MEMORY_SP_CONTROL_BLOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>   // size_t
#include <cstdlib>   // abort
#include <new>       // placement new
#include <typeinfo>  // type_info
// re_std
#include "../type_traits/type_traits.hpp"   // enable_if, is_convertible
#include "../utility/forward.hpp"           // forward
#include "../utility/move.hpp"              // move
#include "./addressof.hpp"                  // addressof
#include "./aligned_memory.hpp"             // aligned_memory
#include "./allocator_traits.hpp"           // allocator_traits
#include "./destroy_at.hpp"                 // destroy_at
#include "./pointer_traits.hpp"             // pointer_traits
#include "./to_address.hpp"                 // to_address
#include "../new/bad_array_new_length.hpp"  // bad_array_new_length


// =============================================================================
// RE_STD_HAS_SP_ATOMICS
// =============================================================================

#ifndef RE_STD_HAS_SP_ATOMICS
    #if defined(__has_builtin)
        #if __has_builtin(__atomic_fetch_add) && __has_builtin(__atomic_load_n)
            #define RE_STD_HAS_SP_ATOMICS 1
        #else
            #define RE_STD_HAS_SP_ATOMICS 0
        #endif
    #elif defined(RE_STD_COMPILER_GCC) || defined(RE_STD_COMPILER_INTEL)
        #define RE_STD_HAS_SP_ATOMICS 1
    #elif defined(_MSC_VER)
        #define RE_STD_HAS_SP_ATOMICS 1
    #else
        #define RE_STD_HAS_SP_ATOMICS 0
    #endif
#endif

#if ( (RE_STD_HAS_SP_ATOMICS)  &&                                              \
      defined(_MSC_VER)        &&                                              \
      !defined(__clang__) )
    // _InterlockedCompareExchange, _InterlockedIncrement, _InterlockedDecrement
    //   function: the compiler's own; intrin.h, which declares them, brings
    // thousands more.
    extern "C"
    long
    __cdecl
    _InterlockedCompareExchange(
        long volatile*,
        long,
        long
    );

    extern "C"
    long
    __cdecl
    _InterlockedIncrement(
        long volatile*
    );

    extern "C"
    long
    __cdecl
    _InterlockedDecrement(
        long volatile*
    );

    #pragma intrinsic(_InterlockedCompareExchange)
    #pragma intrinsic(_InterlockedIncrement)
    #pragma intrinsic(_InterlockedDecrement)
#endif

namespace re_std
{

namespace internal
{

    // sp_count_t
    //   type: how often something is owned.
    typedef long sp_count_t;

    /**
     * @brief Reads a count.
     *
     * @param[in] _count  the count.
     * @return its value.
     */
    inline
    sp_count_t
    sp_atomic_load(
        const sp_count_t* _count
    ) RE_STD_NOEXCEPT
    {
#if (!RE_STD_HAS_SP_ATOMICS)
        return *_count;
#elif ( defined(_MSC_VER) && !defined(__clang__) )
        return ::_InterlockedCompareExchange(const_cast<sp_count_t*>(_count),
                                             0,
                                             0);
#else
        return __atomic_load_n(_count, __ATOMIC_ACQUIRE);
#endif
    }

    /**
     * @brief Counts one more. Who counts has one already, and needs to see
     *        nothing first.
     *
     * @param[in,out] _count  the count.
     */
    inline
    void
    sp_atomic_inc(
        sp_count_t* _count
    ) RE_STD_NOEXCEPT
    {
#if (!RE_STD_HAS_SP_ATOMICS)
        ++*_count;
#elif ( defined(_MSC_VER) && !defined(__clang__) )
        ::_InterlockedIncrement(_count);
#else
        static_cast<void>(__atomic_fetch_add(_count, 1, __ATOMIC_RELAXED));
#endif

        return;
    }

    /**
     * @brief Counts one less. Who counts the last one sees what all others did
     *        before.
     *
     * @param[in,out] _count  the count.
     * @return true if that was the last one.
     */
    inline
    bool
    sp_atomic_dec(
        sp_count_t* _count
    ) RE_STD_NOEXCEPT
    {
#if (!RE_STD_HAS_SP_ATOMICS)
        return --*_count == 0;
#elif ( defined(_MSC_VER) && !defined(__clang__) )
        return ::_InterlockedDecrement(_count) == 0;
#else
        return __atomic_sub_fetch(_count, 1, __ATOMIC_ACQ_REL) == 0;
#endif
    }

    /**
     * @brief Counts one more, unless there is none.
     *
     * @param[in,out] _count  the count.
     * @return true if there was one.
     */
    inline
    bool
    sp_atomic_inc_if_nonzero(
        sp_count_t* _count
    ) RE_STD_NOEXCEPT
    {
        sp_count_t found = sp_atomic_load(_count);

        while (found != 0)
        {
            #if (!RE_STD_HAS_SP_ATOMICS)
                ++*_count;

                return true;
            #elif ( defined(_MSC_VER) && !defined(__clang__) )
                const sp_count_t before =
                    ::_InterlockedCompareExchange(_count, found + 1, found);
                if (before == found)
                {
                    return true;
                }
                found = before;
            #else
                if (__atomic_compare_exchange_n(_count,
                                                &found,
                                                found + 1,
                                                true,
                                                __ATOMIC_ACQ_REL,
                                                __ATOMIC_ACQUIRE))
                {
                    return true;
                }
            #endif
        }

        return false;
    }

#if RE_STD_HAS_RTTI
    // sp_type_id
    //   type: what tells the type of a deleter.
    typedef const std::type_info& sp_type_id;

    /**
     * @brief Gives that of a type.
     *
     * @return it.
     */
    template<typename Type>
    sp_type_id
    sp_type_id_of() RE_STD_NOEXCEPT
    {
        return typeid(Type);
    }
#else
    // sp_type_id
    //   type: what tells the type of a deleter.
    typedef const void* sp_type_id;

    // sp_type_tag
    //   struct: an object for each type, whose place tells one from another
    // where there is no RTTI. It is not const, since a linker may put two that
    // are and have the same value in one place.
    template<typename Type>
    struct sp_type_tag
    {
        static char here;
    };

    template<typename Type>
    char sp_type_tag<Type>::here = 0;

    /**
     * @brief Gives that of a type.
     *
     * @return it.
     */
    template<typename Type>
    sp_type_id
    sp_type_id_of() RE_STD_NOEXCEPT
    {
        return &sp_type_tag<typename remove_cv<Type>::type>::here;
    }
#endif

    // sp_control_block_base
    //   class: how many shared_ptr own an object, and how many weak_ptr look at
    // it; what ends the object, and what ends the block. All that own count for
    // one that looks, so that the block is there as long as anyone has it.
    class sp_control_block_base
    {
    public:
        /**
         * @brief Has one that owns.
         */
        sp_control_block_base() RE_STD_NOEXCEPT
            : m_use_count(1),
              m_weak_count(1)
        {}

        sp_control_block_base(
            const sp_control_block_base&
        ) = delete;

        sp_control_block_base&
        operator=(
            const sp_control_block_base&
        ) = delete;

        /**
         * @brief Counts one more that owns.
         */
        void
        add_ref() RE_STD_NOEXCEPT
        {
            sp_atomic_inc(&m_use_count);

            return;
        }

        /**
         * @brief Counts one more that owns, unless the object has ended.
         *
         * @return true if it has not.
         */
        bool
        add_ref_if_nonzero() RE_STD_NOEXCEPT
        {
            return sp_atomic_inc_if_nonzero(&m_use_count);
        }

        /**
         * @brief Counts one less that owns, and ends the object after the last.
         */
        void
        release() RE_STD_NOEXCEPT
        {
            if (sp_atomic_dec(&m_use_count))
            {
                this->dispose();
                this->weak_release();
            }

            return;
        }

        /**
         * @brief Counts one more that looks.
         */
        void
        weak_add_ref() RE_STD_NOEXCEPT
        {
            sp_atomic_inc(&m_weak_count);

            return;
        }

        /**
         * @brief Counts one less that looks, and ends the block after the last.
         */
        void
        weak_release() RE_STD_NOEXCEPT
        {
            if (sp_atomic_dec(&m_weak_count))
            {
                this->destroy();
            }

            return;
        }

        /**
         * @brief Says how many own the object.
         *
         * @return the count.
         */
        sp_count_t
        use_count() const RE_STD_NOEXCEPT
        {
            return sp_atomic_load(&m_use_count);
        }

        /**
         * @brief Gives the deleter, where the block has one of a type.
         *
         * @return a pointer to it, or null.
         */
        virtual
        void*
        get_deleter(
            sp_type_id
        ) RE_STD_NOEXCEPT
        {
            return nullptr;
        }

    protected:
        // a block ends itself, in destroy
        virtual
        ~sp_control_block_base()
        {}

    private:
        /**
         * @brief Ends the object.
         */
        virtual
        void
        dispose() RE_STD_NOEXCEPT = 0;

        /**
         * @brief Ends the block, and gives its memory back.
         */
        virtual
        void
        destroy() RE_STD_NOEXCEPT = 0;

        sp_count_t m_use_count;
        sp_count_t m_weak_count;
    };

    /**
     * @brief Gives the greater of two numbers.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return it.
     */
    RE_STD_CONSTEXPR_INLINE
    std::size_t
    sp_greater(
        std::size_t _a,
        std::size_t _b
    ) RE_STD_NOEXCEPT
    {
        return (_a > _b) ? _a : _b;
    }

    // sp_by_new
    //   struct: stands for an allocator where there is none: memory comes from
    // operator new, and objects are made by a placement new.
    struct sp_by_new
    {};

    // sp_room
    //   struct: the unit in which an allocator is asked for memory: as big as
    // it is aligned.
    template<std::size_t Alignment>
    struct sp_room
    {
        alignas(Alignment) unsigned char bytes[Alignment];
    };

    // sp_memory
    //   struct: asks an allocator for memory, and gives it back.
    template<typename    Alloc,
             std::size_t Alignment>
    struct sp_memory
    {
        typedef sp_room<Alignment> room;
        typedef typename allocator_traits<Alloc>::template rebind_alloc<room>
            own_type;
        typedef allocator_traits<own_type> traits;

        /**
         * @brief Says how many units so many bytes are.
         *
         * @param[in] _bytes  the bytes.
         * @return the units.
         */
        static
        std::size_t
        rooms(
            std::size_t _bytes
        ) RE_STD_NOEXCEPT
        {
            return (_bytes + sizeof(room) - 1u) / sizeof(room);
        }

        /**
         * @brief Asks for memory.
         *
         * @param[in] _alloc  the allocator.
         * @param[in] _bytes  how much.
         * @return where it is.
         */
        static
        void*
        take(
            const Alloc& _alloc,
            std::size_t  _bytes
        )
        {
            own_type own(_alloc);

            return static_cast<void*>(
                re_std::to_address(traits::allocate(own, rooms(_bytes))));
        }

        /**
         * @brief Gives it back.
         *
         * @param[in] _alloc   the allocator.
         * @param[in] _memory  where it is.
         * @param[in] _bytes   how much it is.
         */
        static
        void
        give(
            const Alloc& _alloc,
            void*        _memory,
            std::size_t  _bytes
        ) RE_STD_NOEXCEPT
        {
            typedef pointer_traits<typename traits::pointer> pointers;

            own_type own(_alloc);
            traits::deallocate(own,
                               pointers::pointer_to(
                                   *static_cast<room*>(_memory)),
                               rooms(_bytes));

            return;
        }
    };

    // sp_memory<sp_by_new, Alignment>
    //   struct: asks operator new.
    template<std::size_t Alignment>
    struct sp_memory<sp_by_new, Alignment>
    {
        /**
         * @brief Asks for memory.
         *
         * @param[in] _bytes  how much.
         * @return where it is.
         */
        static
        void*
        take(
            const sp_by_new&,
            std::size_t _bytes
        )
        {
            return aligned_memory::take(_bytes, Alignment);
        }

        /**
         * @brief Gives it back.
         *
         * @param[in] _memory  where it is.
         */
        static
        void
        give(
            const sp_by_new&,
            void* _memory,
            std::size_t
        ) RE_STD_NOEXCEPT
        {
            aligned_memory::give(_memory, Alignment);

            return;
        }
    };

    // sp_objects
    //   struct: makes and ends an object by an allocator that is told of its
    // type.
    template<typename Bare,
             typename Alloc>
    struct sp_objects
    {
        typedef typename allocator_traits<Alloc>::template rebind_alloc<Bare>
            own_type;
        typedef allocator_traits<own_type> traits;

        /**
         * @brief Makes one.
         *
         * @param[in] _alloc  the allocator.
         * @param[in] _place  where.
         * @param[in] _args   what its constructor is given.
         */
        template<typename... Args>
        static
        void
        make(
            const Alloc& _alloc,
            Bare*        _place,
            Args&&...    _args
        )
        {
            own_type own(_alloc);

            traits::construct(own, _place, re_std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief Ends one.
         *
         * @param[in] _alloc   the allocator.
         * @param[in] _object  the object.
         */
        static
        void
        end(
            const Alloc& _alloc,
            Bare*        _object
        ) RE_STD_NOEXCEPT
        {
            own_type own(_alloc);

            traits::destroy(own, _object);

            return;
        }
    };

    // sp_objects<Bare, sp_by_new>
    //   struct: makes one by a placement new, and ends it by its destructor.
    template<typename Bare>
    struct sp_objects<Bare, sp_by_new>
    {
        /**
         * @brief Makes one.
         *
         * @param[in] _place  where.
         * @param[in] _args   what its constructor is given.
         */
        template<typename... Args>
        static
        void
        make(
            const sp_by_new&,
            Bare*     _place,
            Args&&... _args
        )
        {
            ::new (static_cast<void*>(_place))
                Bare(re_std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief Ends one.
         *
         * @param[in] _object  the object.
         */
        static
        void
        end(
            const sp_by_new&,
            Bare* _object
        ) RE_STD_NOEXCEPT
        {
            re_std::destroy_at(_object);

            return;
        }
    };

    // sp_block
    //   class: what the blocks have in common: how one is made in memory from
    // an allocator, and gives that back. Block is the class that derives from
    // it, which says how it is aligned, and by bytes how long it is.
    template<typename Block,
             typename Alloc>
    class sp_block
        : public sp_control_block_base
    {
    protected:
        /**
         * @brief Keeps the allocator.
         *
         * @param[in] _alloc  the allocator.
         */
        explicit
        sp_block(
            const Alloc& _alloc
        ) RE_STD_NOEXCEPT
            : m_alloc(_alloc)
        {}

        /**
         * @brief Makes a block.
         *
         * @param[in] _alloc  the allocator.
         * @param[in] _bytes  how long it is.
         * @param[in] _args   what its constructor is given besides.
         * @return the block.
         */
        template<typename... Args>
        static
        Block*
        made(
            const Alloc& _alloc,
            std::size_t  _bytes,
            Args&&...    _args
        )
        {
            typedef sp_memory<Alloc, Block::alignment> memory;

            // gives the memory back where the constructor throws
            struct taken
            {
                const Alloc& alloc;
                void*        place;
                std::size_t  bytes;

                ~taken()
                {
                    if (place != nullptr)
                    {
                        memory::give(alloc, place, bytes);
                    }
                }
            };

            taken        room  = { _alloc, memory::take(
                _alloc,
                _bytes), _bytes };
            Block* const block = ::new (room.place)
                Block(_alloc, re_std::forward<Args>(_args)...);
            room.place = nullptr;

            return block;
        }

        /**
         * @brief Gives the allocator.
         *
         * @return a reference to it.
         */
        const Alloc&
        alloc() const RE_STD_NOEXCEPT
        {
            return m_alloc;
        }

    private:
        /**
         * @brief Ends the block, and gives its memory back.
         */
        void
        destroy() RE_STD_NOEXCEPT override
        {
            typedef sp_memory<Alloc, Block::alignment> memory;

            Block* const      block = static_cast<Block*>(this);
            const Alloc       alloc(m_alloc);
            const std::size_t bytes = block->bytes();

            block->~Block();
            memory::give(alloc, static_cast<void*>(block), bytes);

            return;
        }

        RE_STD_NO_UNIQUE_ADDRESS Alloc m_alloc;
    };

    // sp_cb_pointer
    //   class: the block of an object that was there before: a pointer to it,
    // and what deletes it.
    template<typename Pointer,
             typename Deleter,
             typename Alloc>
    class sp_cb_pointer
        : public sp_block<sp_cb_pointer<Pointer, Deleter, Alloc>, Alloc>
    {
    public:
        // alignment
        //   constant: that of the block.
        static constexpr std::size_t alignment =
            sp_greater(sp_greater(alignof(sp_control_block_base),
                                  alignof(Pointer)),
                       sp_greater(alignof(Deleter), alignof(Alloc)));

        /**
         * @brief Makes one.
         *
         * @param[in]     _alloc    the allocator.
         * @param[in]     _pointer  the pointer.
         * @param[in,out] _deleter  what deletes it, which is moved from.
         * @return the block.
         */
        static
        sp_control_block_base*
        make(
            const Alloc&   _alloc,
            const Pointer& _pointer,
            Deleter&       _deleter
        )
        {
            return sp_cb_pointer::made(_alloc,
                                       sizeof(sp_cb_pointer),
                                       _pointer,
                                       _deleter);
        }

        /**
         * @brief Gives the deleter, where it is of a type.
         *
         * @param[in] _type  the type.
         * @return a pointer to it, or null.
         */
        void*
        get_deleter(
            sp_type_id _type
        ) RE_STD_NOEXCEPT override
        {
            return (_type == sp_type_id_of<Deleter>())
                   ? const_cast<void*>(static_cast<const volatile void*>(
                         re_std::addressof(m_deleter)))
                   : nullptr;
        }

    private:
        // makes it, and ends it
        friend class sp_block<sp_cb_pointer, Alloc>;

        /**
         * @brief Keeps both.
         *
         * @param[in]     _alloc    the allocator.
         * @param[in]     _pointer  the pointer.
         * @param[in,out] _deleter  what deletes it.
         */
        sp_cb_pointer(
            const Alloc&   _alloc,
            const Pointer& _pointer,
            Deleter&       _deleter
        )
            : sp_block<sp_cb_pointer, Alloc>(_alloc),
              m_pointer(_pointer),
              m_deleter(re_std::move(_deleter))
        {}

        /**
         * @brief Says how long the block is.
         *
         * @return its size.
         */
        std::size_t
        bytes() const RE_STD_NOEXCEPT
        {
            return sizeof(sp_cb_pointer);
        }

        /**
         * @brief Deletes the object.
         */
        void
        dispose() RE_STD_NOEXCEPT override
        {
            m_deleter(m_pointer);

            return;
        }

        Pointer                          m_pointer;
        RE_STD_NO_UNIQUE_ADDRESS Deleter m_deleter;
    };

    // sp_each_by_itself, sp_each_unmade, sp_each_like
    //   structs: how the objects of a block are made: with the value that their
    // type has by itself; without one, where it has no constructor; or as those
    // that an element is made of, over and over.
    struct sp_each_by_itself
    {
        /**
         * @brief Makes one.
         *
         * @param[in] _maker  what makes it.
         * @param[in] _place  where.
         */
        template<typename Bare,
                 typename Maker>
        void
        make(
            const Maker& _maker,
            Bare*        _place,
            std::size_t
        ) const
        {
            sp_objects<Bare, Maker>::make(_maker, _place);

            return;
        }
    };

    struct sp_each_unmade
    {
        /**
         * @brief Makes one.
         *
         * @param[in] _place  where.
         */
        template<typename Bare,
                 typename Maker>
        void
        make(
            const Maker&,
            Bare* _place,
            std::size_t
        ) const
        {
            ::new (static_cast<void*>(_place)) Bare;

            return;
        }
    };

    template<typename Object>
    struct sp_each_like
    {
        const Object* first;
        std::size_t   count;

        /**
         * @brief Makes one.
         *
         * @param[in] _maker   what makes it.
         * @param[in] _place   where.
         * @param[in] _number  which it is.
         */
        template<typename Bare,
                 typename Maker>
        void
        make(
            const Maker& _maker,
            Bare*        _place,
            std::size_t  _number
        ) const
        {
            sp_objects<Bare, Maker>::make(_maker,
                                          _place,
                                          first[_number % count]);

            return;
        }
    };

    // sp_cb_objects
    //   class: the block of objects that are in the same piece of memory, after
    // it. An Object is no array: of an array of arrays they are the innermost
    // elements. Alloc gives the memory; Maker, which is the same or an
    // sp_by_new, makes the objects and ends them.
    template<typename Object,
             typename Alloc,
             typename Maker>
    class sp_cb_objects
        : public sp_block<sp_cb_objects<Object, Alloc, Maker>, Alloc>
    {
    public:
        // bare_type
        //   type: that of an object, before it is const.
        typedef typename remove_cv<Object>::type bare_type;

        // alignment
        //   constant: that of the block, and of what follows it.
        static constexpr std::size_t alignment =
            sp_greater(sp_greater(alignof(sp_control_block_base),
                                  alignof(std::size_t)),
                       sp_greater(alignof(Object), alignof(Alloc)));

        /**
         * @brief Makes the block, and one object in it.
         *
         * @param[in,out] _block  the block.
         * @param[in]     _alloc  the allocator.
         * @param[in]     _args   what the object's constructor is given.
         * @return the object.
         */
        template<typename... Args>
        static
        bare_type*
        make_one(
            sp_control_block_base*& _block,
            const Alloc&            _alloc,
            Args&&...               _args
        )
        {
            unfinished       out = { with_room(_alloc, 1u) };
            bare_type* const at  = out.block->data();

            sp_objects<bare_type, Maker>::make(maker(_alloc),
                                               at,
                                               re_std::forward<Args>(_args)...);
            _block    = out.block;
            out.block = nullptr;

            return at;
        }

        /**
         * @brief Makes the block, and so many objects in it.
         *
         * @param[in,out] _block  the block.
         * @param[in]     _alloc  the allocator.
         * @param[in]     _count  how many.
         * @param[in]     _how    how each is made.
         * @return the first of them.
         */
        template<typename How>
        static
        bare_type*
        make_all(
            sp_control_block_base*& _block,
            const Alloc&            _alloc,
            std::size_t             _count,
            const How&              _how
        )
        {
            unfinished       out  = { with_room(_alloc, _count) };
            bare_type* const at   = out.block->data();
            begun            done = { _alloc, at, 0u, _count };

            for (; done.count != _count; ++done.count)
            {
                _how.make(maker(_alloc), at + done.count, done.count);
            }
            _block    = out.block;
            out.block = nullptr;

            return at;
        }

    private:
        // makes it, and ends it
        friend class sp_block<sp_cb_objects, Alloc>;

        // unfinished
        //   struct: a block whose objects are not all there: it gives its
        // memory back where an exception comes from one.
        struct unfinished
        {
            sp_cb_objects* block;

            ~unfinished()
            {
                if (block != nullptr)
                {
                    block->weak_release();
                }
            }
        };

        // begun
        //   struct: the objects that are there, which are ended where they are
        // not all.
        struct begun
        {
            const Alloc& alloc;
            bare_type*   first;
            std::size_t  count;
            std::size_t  wanted;

            ~begun()
            {
                if (count != wanted)
                {
                    end_all(alloc, first, count);
                }
            }
        };

        /**
         * @brief Has room for so many objects.
         *
         * @param[in] _alloc  the allocator.
         * @param[in] _count  how many.
         */
        sp_cb_objects(
            const Alloc& _alloc,
            std::size_t  _count
        ) RE_STD_NOEXCEPT
            : sp_block<sp_cb_objects, Alloc>(_alloc),
              m_count(_count)
        {}

        /**
         * @brief Makes the block alone.
         *
         * @note  Throws bad_array_new_length where no memory is that long.
         * @param[in] _alloc  the allocator.
         * @param[in] _count  how many objects it is to have room for.
         * @return the block.
         */
        static
        sp_cb_objects*
        with_room(
            const Alloc& _alloc,
            std::size_t  _count
        )
        {
            const std::size_t most =
                ((static_cast<std::size_t>(-1) / 2u) - (start() + alignment)) /
                sizeof(Object);

            if (_count > most)
            {
                #if RE_STD_HAS_EXCEPTIONS
                    throw bad_array_new_length();
                #else
                    std::abort();
                #endif
            }

            return sp_cb_objects::made(_alloc, length(_count), _count);
        }

        /**
         * @brief Says how long a block for so many objects is.
         *
         * @param[in] _count  how many.
         * @return its size.
         */
        static
        std::size_t
        length(
            std::size_t _count
        ) RE_STD_NOEXCEPT
        {
            return start() + (_count * sizeof(Object));
        }

        /**
         * @brief Says how long the block is.
         *
         * @return its size.
         */
        std::size_t
        bytes() const RE_STD_NOEXCEPT
        {
            return length(m_count);
        }

        /**
         * @brief Says how far from the block its objects begin.
         *
         * @return the bytes between.
         */
        static
        std::size_t
        start() RE_STD_NOEXCEPT
        {
            return ( (sizeof(sp_cb_objects) + (alignof(Object) - 1u)) /
                     alignof(Object) ) *
                   alignof(Object);
        }

        /**
         * @brief Gives the objects.
         *
         * @return the first of them.
         */
        bare_type*
        data() RE_STD_NOEXCEPT
        {
            return reinterpret_cast<bare_type*>(
                reinterpret_cast<unsigned char*>(this) + start());
        }

        /**
         * @brief Gives what makes the objects.
         *
         * @param[in] _alloc  the allocator.
         * @return the allocator, or what stands for none.
         */
        static
        const Maker&
        maker(
            const Alloc& _alloc
        ) RE_STD_NOEXCEPT
        {
            return maker_of(_alloc, is_same<Maker, Alloc>());
        }

        /**
         * @brief Gives it where the allocator makes them.
         *
         * @param[in] _alloc  the allocator.
         * @return the allocator.
         */
        template<typename Given>
        static
        const Maker&
        maker_of(
            const Given& _alloc,
            true_type
        ) RE_STD_NOEXCEPT
        {
            return _alloc;
        }

        /**
         * @brief Gives it where the allocator gives memory alone.
         *
         * @return what stands for none.
         */
        template<typename Given>
        static
        const Maker&
        maker_of(
            const Given&,
            false_type
        ) RE_STD_NOEXCEPT
        {
            static const Maker none = {};

            return none;
        }

        /**
         * @brief Ends objects, the last one first.
         *
         * @param[in] _alloc  the allocator.
         * @param[in] _first  the first of them.
         * @param[in] _count  how many.
         */
        static
        void
        end_all(
            const Alloc& _alloc,
            bare_type*   _first,
            std::size_t  _count
        ) RE_STD_NOEXCEPT
        {
            for (; _count != 0u; --_count)
            {
                sp_objects<bare_type, Maker>::end(maker(_alloc),
                                                  _first + (_count - 1u));
            }

            return;
        }

        /**
         * @brief Ends the objects.
         */
        void
        dispose() RE_STD_NOEXCEPT override
        {
            end_all(this->alloc(), this->data(), m_count);

            return;
        }

        std::size_t m_count;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SP_CONTROL_BLOCK_HPP
