/*******************************************************************************
* re_std [functional]                                           func_storage.hpp
*
* func_storage support header:
*   internal storage core for move_only_function and copyable_function.
*
*   Not a public header.  Provides the small-buffer union, the lifetime
* operations table, and the manager that binds a concrete target type to them.
*
*   WHY SMALL-BUFFER AT ALL.
*   The overwhelmingly common target is a capture-light lambda or a function
* pointer - one or two words.  Heap-allocating those would make every
* construction an allocation and every call a second indirection.  The buffer
* is three pointers wide, which holds a function pointer, a member-pointer
* (two words on the Itanium ABI, more on MSVC's), or a lambda capturing a
* pointer and an index, without touching the allocator.
*
*   THE SBO ELIGIBILITY TEST INCLUDES is_nothrow_move_constructible, AND THAT
* IS NOT AN OPTIMISATION - IT IS REQUIRED FOR CORRECTNESS.  A wrapper's own
* move constructor is noexcept, so it must be able to relocate an in-buffer
* target without any chance of throwing.  A type whose move can throw is
* therefore forced onto the heap, where relocation is a pointer copy and
* cannot fail.  Dropping that condition would give a noexcept move that can
* terminate.
*
*   OPERATIONS ARE A STATIC TABLE, NOT VIRTUAL FUNCTIONS.
*   A vtable pointer would force every target onto a polymorphic base and cost
* an allocation for the base subobject.  One shared `const func_ops*` per
* target type, pointing at a namespace-scope constant, keeps the wrapper two
* words of state plus the buffer, and makes an empty wrapper exactly "ops is
* null" with no other bookkeeping.
*
*   `m_copy` IS NULL FOR MOVE-ONLY TARGETS and is simply never called by
* move_only_function.    Sharing one table shape between the copyable and
* move-only wrappers is what lets them share this entire file.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <functional> at once: it
* includes each header of its folder, functional/.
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
* path:      /include/re_std/cpp/functional/func_storage.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_FUNC_STORAGE_HPP
#define RE_STD_FUNCTIONAL_FUNC_STORAGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // is_nothrow_move_constructible
#include "../utility/utility.hpp"          // utility
#include "../memory/addressof.hpp"         // addressof
#include "./invoke.hpp"                    // invoke


namespace re_std
{
namespace internal
{

// func_buffer
//   union: the small-buffer storage.  The alignment members are declared for
// their alignment only and are never read.
union func_buffer
{
    void* m_ptr;
    char  m_data[3 * sizeof(void*)];
    void (*m_align_func)();
    long double m_align_max;
};

// func_fits
//   trait: may Target live inside the buffer?  All three conditions are
// load-bearing; see the header note on the noexcept one in particular.
template<typename Target>
struct func_fits
{
    static const bool value =
        (   sizeof(Target)  <= sizeof(func_buffer)
         && alignof(Target) <= alignof(func_buffer)
         && is_nothrow_move_constructible<Target>::value);
};

// func_ops
//   struct: the lifetime operations for one target type.  `m_copy` is null
// when the target is not copy-constructible.
struct func_ops
{
    void (*m_destroy)(func_buffer&);
    void (*m_move)(func_buffer&, func_buffer&);
    void (*m_copy)(func_buffer&, const func_buffer&);
};

// func_manager
//   struct: binds a target type to a func_ops table.  Primary template is the
// SBO case; the specialisation below is the heap case.
template<typename Target,
         bool Small = func_fits<Target>::value>
struct func_manager
{
    /**
     * @brief Returns the target held in the buffer.
     *
     * @param[in,out] _b  the buffer.
     * @return a reference to it.
     */
    static
    Target& get(
        func_buffer& _b
    )
    {
        return *static_cast<Target*>(static_cast<void*>(_b.m_data));
    }

    /**
     * @brief Returns the target held in the buffer, const.
     *
     * @param[in] _b  the buffer.
     * @return a const reference to it.
     */
    static
    const Target& get(
        const func_buffer& _b
    )
    {
        return *static_cast<const Target*>(static_cast<const void*>(_b.m_data));
    }

    /**
     * @brief Builds the target in the buffer from _args.
     *
     * @param[in,out] _b     the buffer.
     * @param[in]     _args  the target's constructor's arguments, forwarded.
     */
    template<typename... Args>
    static
    void construct(
        func_buffer& _b,
        Args&&...    _args
    )
    {
        ::new (static_cast<void*>(_b.m_data))
            Target(static_cast<Args&&>(_args)...);

        return;
    }

    /**
     * @brief Destroys the target held in the buffer.
     *
     * @param[in,out] _b  the buffer.
     */
    static
    void destroy(
        func_buffer& _b
    )
    {
        get(_b).~Target();

        return;
    }

    /**
     * @brief Moves the target from _from's buffer into _to's, and destroys the
     *        one left.
     *
     * @param[in,out] _to    the empty buffer.
     * @param[in,out] _from  the buffer to move from.
     */
    static
    void move(
        func_buffer& _to,
        func_buffer& _from
    )
    {
        ::new (static_cast<void*>(_to.m_data))
            Target(static_cast<Target&&>(get(_from)));
        get(_from).~Target();

        return;
    }

    /**
     * @brief Copies the target into _to's buffer.
     *
     * @param[in,out] _to    the empty buffer.
     * @param[in]     _from  the buffer to copy.
     */
    static
    void copy(
        func_buffer&       _to,
        const func_buffer& _from
    )
    {
        ::new (static_cast<void*>(_to.m_data)) Target(get(_from));

        return;
    }
};

// func_manager<Target, false>
//   struct: heap case.  Relocation is a pointer copy, which is why a
// throwing-move target is routed here.
template<typename Target>
struct func_manager<Target, false>
{
    /**
     * @brief Returns the target held on the heap, the buffer holding its
     *        pointer.
     *
     * @param[in,out] _b  the buffer.
     * @return a reference to it.
     */
    static
    Target& get(
        func_buffer& _b
    )
    {
        return *static_cast<Target*>(_b.m_ptr);
    }

    /**
     * @brief Returns the target held on the heap, the buffer holding its
     *        pointer, const.
     *
     * @param[in] _b  the buffer.
     * @return a const reference to it.
     */
    static
    const Target& get(
        const func_buffer& _b
    )
    {
        return *static_cast<const Target*>(_b.m_ptr);
    }

    /**
     * @brief Builds the target on the heap, the buffer holding its pointer from
     *        _args.
     *
     * @param[in,out] _b     the buffer.
     * @param[in]     _args  the target's constructor's arguments, forwarded.
     */
    template<typename... Args>
    static
    void construct(
        func_buffer& _b,
        Args&&...    _args
    )
    {
        _b.m_ptr = new Target(static_cast<Args&&>(_args)...);

        return;
    }

    /**
     * @brief Destroys the target held on the heap, the buffer holding its
     *        pointer.
     *
     * @param[in,out] _b  the buffer.
     */
    static
    void destroy(
        func_buffer& _b
    )
    {
        delete static_cast<Target*>(_b.m_ptr);
        _b.m_ptr = 0;

        return;
    }

    /**
     * @brief Moves the target's pointer from _from to _to: no allocation.
     *
     * @param[in,out] _to    the empty buffer.
     * @param[in,out] _from  the buffer to move from.
     */
    static
    void move(
        func_buffer& _to,
        func_buffer& _from
    )
    {
        _to.m_ptr   = _from.m_ptr;
        _from.m_ptr = 0;

        return;
    }

    /**
     * @brief Copies the target into a new heap object, held by _to.
     *
     * @param[in,out] _to    the empty buffer.
     * @param[in]     _from  the buffer to copy.
     */
    static
    void copy(
        func_buffer&       _to,
        const func_buffer& _from
    )
    {
        _to.m_ptr = new Target(*static_cast<const Target*>(_from.m_ptr));

        return;
    }
};

// func_ops_holder
//   struct: the shared operations table for Target, SPECIALISED on Copyable
// rather than selecting the copy slot with a ternary.
//
//   That distinction is not stylistic and the difference is invisible until it
// bites.  Writing the table as
//
//       Copyable ? &func_manager<Target>::copy : 0
//
// looks like it omits copy for a move-only target, but `?:` is a RUN-TIME
// selection: naming func_manager<Target>::copy in either branch odr-uses it
// and forces its instantiation, whose body copy-constructs Target.  For a
// move-only target - a lambda capturing a unique_ptr, say, which is the whole
// reason move_only_function exists - that is a hard error inside a function
// nobody will ever call.
//
//   Specialising on the flag means the copy branch is never instantiated at
// all for the move-only case.  Found by compiling, not by reading.
template<typename Target,
         bool Copyable>
struct func_ops_holder;

// func_ops_holder<Target, true>
//   trait: the ops table for a copyable Target, its copy slot filled.
template<typename Target>
struct func_ops_holder<Target, true>
{
    static const func_ops value;
};

template<typename Target>
const func_ops func_ops_holder<Target, true>::value =
{
    &func_manager<Target>::destroy,
    &func_manager<Target>::move,
    &func_manager<Target>::copy
};

// func_ops_holder<Target, false>
//   trait: the ops table for a move-only Target: its copy slot null, so that
// Target's copy is never instantiated.
template<typename Target>
struct func_ops_holder<Target, false>
{
    static const func_ops value;
};

template<typename Target>
const func_ops func_ops_holder<Target, false>::value =
{
    &func_manager<Target>::destroy,
    &func_manager<Target>::move,
    0
};

}  // internal
}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_FUNC_STORAGE_HPP
