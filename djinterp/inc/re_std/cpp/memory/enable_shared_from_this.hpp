/*******************************************************************************
* djinterp [re_std]                                  enable_shared_from_this.hpp
*
* enable_shared_from_this:
*   What a class derives from, publicly and once, if its objects are to give
* shared_ptrs to themselves: a shared_ptr made of this would count by itself,
* and delete the object twice. The base looks at the object by a weak_ptr,
* which the first shared_ptr that owns the object sets.
*
* HOW TO USE
* ----------
*   struct node : enable_shared_from_this<node> { ... }; and in it
* shared_from_this().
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
* path:      /inc/re_std/cpp/memory/enable_shared_from_this.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_ENABLE_SHARED_FROM_THIS_HPP
#define RE_STD_MEMORY_ENABLE_SHARED_FROM_THIS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./shared_ptr.hpp"  // shared_ptr
#include "./weak_ptr.hpp"    // weak_ptr


namespace re_std
{

// enable_shared_from_this
//   class: a base for a class whose objects are to give a shared_ptr to
// themselves. The first shared_ptr that owns one tells it so.
template<typename Type>
class enable_shared_from_this
{
public:
    /**
     * @brief Gives a shared_ptr to this object.
     *
     * @note  Throws bad_weak_ptr where no shared_ptr owns it.
     * @return one that owns it with the others.
     */
    shared_ptr<Type>
    shared_from_this()
    {
        return shared_ptr<Type>(m_weak);
    }

    /**
     * @brief Gives a shared_ptr to this object, which is const.
     *
     * @note  Throws bad_weak_ptr where no shared_ptr owns it.
     * @return one that owns it with the others.
     */
    shared_ptr<const Type>
    shared_from_this() const
    {
        return shared_ptr<const Type>(m_weak);
    }

    /**
     * @brief Gives a weak_ptr to this object.
     *
     * @return one that looks at it.
     */
    weak_ptr<Type>
    weak_from_this() RE_STD_NOEXCEPT
    {
        return m_weak;
    }

    /**
     * @brief Gives a weak_ptr to this object, which is const.
     *
     * @return one that looks at it.
     */
    weak_ptr<const Type>
    weak_from_this() const RE_STD_NOEXCEPT
    {
        return m_weak;
    }

protected:
    /**
     * @brief Is owned by nobody yet.
     */
    RE_STD_CONSTEXPR
    enable_shared_from_this() RE_STD_NOEXCEPT
        : m_weak()
    {}

    /**
     * @brief Is another object, which nobody owns.
     */
    enable_shared_from_this(
        const enable_shared_from_this&
    ) RE_STD_NOEXCEPT
        : m_weak()
    {}

    /**
     * @brief Stays the object that it is.
     *
     * @return this one.
     */
    enable_shared_from_this&
    operator=(
        const enable_shared_from_this&
    ) RE_STD_NOEXCEPT
    {
        return *this;
    }

    ~enable_shared_from_this() = default;

private:
    // the first one that owns it says so
    template<typename Other>
    friend class shared_ptr;

    // m_weak
    //   member: looks at the object itself.
    mutable weak_ptr<Type> m_weak;
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_ENABLE_SHARED_FROM_THIS_HPP
