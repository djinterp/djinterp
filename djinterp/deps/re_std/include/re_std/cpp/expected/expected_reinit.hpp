/*******************************************************************************
* re_std [expected]                                          expected_reinit.hpp
*
* expected_reinit support header:
*   internal::expected_reinit: puts one member of an expected's union in the
* place of the other. An expected always holds one of the two, so the old one
* is given up only when the new one cannot fail to be made; when making it and
* moving it can both throw, the old one is moved aside and put back if it does.
*
* HOW TO USE
* ----------
*   Include this header for the assignments of re_std::expected. It is part of
* re_std's own workings, not of <expected>.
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
* path:      /include/re_std/cpp/expected/expected_reinit.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_EXPECTED_REINIT_HPP
#define RE_STD_EXPECTED_REINIT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <new>  // placement new
// re_std
#include "../memory/addressof.hpp"  // addressof

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../type_traits/type_traits.hpp"  // is_nothrow_constructible
#endif


namespace re_std
{

namespace internal
{

// expected_keeper
//   class: holds an expected's old member while the new one is made in its
// place, and puts it back unless told that the new one stands. Below C++11,
// which has no moves, it copies.
template<typename Old>
class expected_keeper
{
public:
    /**
     * @brief Moves the old member aside and ends its life.
     *
     * @param[in] _old  the member, alive.
     */
    explicit
    expected_keeper(
        Old& _old
    )
        : m_place(re_std::addressof(_old)),
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
          m_kept(static_cast<Old&&>(_old)),
#else
          m_kept(_old),
#endif
          m_restore(true)
    {
        _old.~Old();
    }

    /**
     * @brief Puts the old member back when the new one was never made.
     */
    ~expected_keeper()
    {
        if (m_restore)
        {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
            ::new (static_cast<void*>(m_place)) Old(
                static_cast<Old&&>(m_kept));
#else
            ::new (static_cast<void*>(m_place)) Old(m_kept);
#endif
        }
    }

    /**
     * @brief Says that the new member stands.
     */
    void release() RE_STD_NOEXCEPT
    {
        m_restore = false;

        return;
    }

private:
    // not to be copied
    expected_keeper(
        const expected_keeper&
    );

    expected_keeper& operator=(
        const expected_keeper&
    );

    Old* m_place;
    Old  m_kept;
    bool m_restore;
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// expected_order
//   type: which of the three ways a member is made by.
template<int Order>
struct expected_order
{};

/**
 * @brief Makes the new member in the old one's place, when making it cannot
 *        throw.
 *
 * @param[in,out] _new  where the new member goes.
 * @param[in,out] _old  the old member, alive.
 * @param[in] _args  the new member's constructor's arguments, forwarded.
 */
template<typename    New,
         typename    Old,
         typename... Args>
void
expected_reinit_by(
    expected_order<0>,
    New&      _new,
    Old&      _old,
    Args&&... _args
)
{
    _old.~Old();
    ::new (static_cast<void*>(re_std::addressof(_new))) New(
        static_cast<Args&&>(_args)...);

    return;
}

/**
 * @brief Makes the new member elsewhere first, when moving it cannot throw.
 *
 * @param[in,out] _new  where the new member goes.
 * @param[in,out] _old  the old member, alive.
 * @param[in] _args  the new member's constructor's arguments, forwarded.
 */
template<typename    New,
         typename    Old,
         typename... Args>
void
expected_reinit_by(
    expected_order<1>,
    New&      _new,
    Old&      _old,
    Args&&... _args
)
{
    New made(static_cast<Args&&>(_args)...);

    _old.~Old();
    ::new (static_cast<void*>(re_std::addressof(_new))) New(
        static_cast<New&&>(made));

    return;
}

/**
 * @brief Makes the new member with the old one kept aside, when making it and
 *        moving it can both throw.
 *
 * @param[in,out] _new  where the new member goes.
 * @param[in,out] _old  the old member, alive.
 * @param[in] _args  the new member's constructor's arguments, forwarded.
 */
template<typename    New,
         typename    Old,
         typename... Args>
void
expected_reinit_by(
    expected_order<2>,
    New&      _new,
    Old&      _old,
    Args&&... _args
)
{
    expected_keeper<Old> keeper(_old);

    ::new (static_cast<void*>(re_std::addressof(_new))) New(
        static_cast<Args&&>(_args)...);
    keeper.release();

    return;
}

/**
 * @brief Puts a new member of an expected's union in the place of the old one,
 *        which is still there if making the new one throws.
 *
 * @param[in,out] _new  where the new member goes.
 * @param[in,out] _old  the old member, alive.
 * @param[in] _args  the new member's constructor's arguments, forwarded.
 */
template<typename    New,
         typename    Old,
         typename... Args>
void
expected_reinit(
    New&      _new,
    Old&      _old,
    Args&&... _args
)
{
    typedef expected_order<
        is_nothrow_constructible<New, Args&&...>::value
            ? 0
            : is_nothrow_move_constructible<New>::value ? 1
                                                        : 2> order_type;

    internal::expected_reinit_by(order_type(),
                                 _new,
                                 _old,
                                 static_cast<Args&&>(_args)...);

    return;
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_EXPECTED_REINIT_HPP
