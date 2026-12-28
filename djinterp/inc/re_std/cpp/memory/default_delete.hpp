/*******************************************************************************
* djinterp [re_std]                                           default_delete.hpp
*
* default_delete:
*   What a unique_ptr does with its pointer in the end unless it is told
* otherwise: delete, or delete[] for an array. Its type has to be complete
* where that is done, and not where the unique_ptr is named.
*   PORTABILITY:
*   From C++98 on, for whoever wants a function object that deletes; the
* conversions are there from C++11 on, as unique_ptr is. Its call is a constant
* expression from C++20 on, as new and delete are; std has it so from C++23.
*
* HOW TO USE
* ----------
*   default_delete<int>()(pointer) deletes; unique_ptr<int> has one.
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
* path:      /inc/re_std/cpp/memory/default_delete.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_DEFAULT_DELETE_HPP
#define RE_STD_MEMORY_DEFAULT_DELETE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible


namespace re_std
{

// default_delete
//   struct: deletes what a pointer points at. It has nothing in it, so that a
// unique_ptr is no bigger than its pointer.
template<typename Type>
struct default_delete
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Makes one.
     */
    RE_STD_CONSTEXPR
    default_delete() noexcept = default;

    /**
     * @brief Makes one of that for another type, whose pointers are pointers to
     *        this one too.
     */
    template<typename Other,
             typename enable_if<is_convertible<Other*, Type*>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    default_delete(
        const default_delete<Other>&
    ) RE_STD_NOEXCEPT
    {}
#endif

    /**
     * @brief Deletes it.
     *
     * @param[in] _pointer  what new gave.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    operator()(
        Type* _pointer
    ) const
    {
        // what is not complete would be deleted without its destructor, and has
        // no size either; nor has void, which GCC and Clang give one
        typedef char type_is_an_object[is_void<Type>::value ? -1 : 1];
        static_cast<void>(sizeof(type_is_an_object));
        static_cast<void>(sizeof(Type));

        delete _pointer;

        return;
    }
};

// default_delete<Type[]>
//   struct: deletes an array.
template<typename Type>
struct default_delete<Type[]>
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Makes one.
     */
    RE_STD_CONSTEXPR
    default_delete() noexcept = default;

    /**
     * @brief Makes one of that for an array of a type that differs in const
     *        alone.
     */
    template<typename Other,
             typename enable_if<
                 is_convertible<Other (*)[], Type (*)[]>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    default_delete(
        const default_delete<Other[]>&
    ) RE_STD_NOEXCEPT
    {}

    /**
     * @brief Deletes it.
     *
     * @param[in] _pointer  what new[] gave.
     */
    template<typename Other,
             typename enable_if<
                 is_convertible<Other (*)[], Type (*)[]>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    void
    operator()(
        Other* _pointer
    ) const
    {
        static_cast<void>(sizeof(Other));

        delete[] _pointer;

        return;
    }
#else
    /**
     * @brief Deletes it.
     *
     * @param[in] _pointer  what new[] gave.
     */
    void
    operator()(
        Type* _pointer
    ) const
    {
        static_cast<void>(sizeof(Type));

        delete[] _pointer;

        return;
    }
#endif
};

}  // re_std


#endif  // RE_STD_MEMORY_DEFAULT_DELETE_HPP
