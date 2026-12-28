/*******************************************************************************
* djinterp [re_std]                                          expected_reinit.hpp
*
* expected_keeper:
*   Holds the member of an expected that is to be replaced while the new one is
* made in its place, and puts it back if making that throws; for the expected of
* C++98. From C++11 on expected_base.hpp has one of its own, which moves.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <expected> instead.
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
* requires:  C++98
* path:      /inc/re_std/cpp/expected/expected_reinit.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXPECTED_REINIT_HPP
#define RE_STD_EXPECTED_REINIT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <new>  // placement new
// re_std
#include "../memory/addressof.hpp"  // addressof


namespace re_std
{

namespace internal
{

    // expected_keeper
    //   class: the old member, while the new one is made.
    template<typename Old>
    class expected_keeper
    {
    public:
        /**
         * @brief Copies the old member, and ends it.
         *
         * @param[in] _old  the member, alive.
         */
        explicit
        expected_keeper(
            Old& _old
        )
            : m_place(re_std::addressof(_old)),
              m_kept(_old),
              m_restore(true)
        {
            _old.~Old();
        }

        /**
         * @brief Puts the old member back where the new one was not made.
         */
        ~expected_keeper()
        {
            if (m_restore)
            {
                ::new (static_cast<void*>(m_place)) Old(m_kept);
            }
        }

        /**
         * @brief Says that the new member stands.
         */
        void
        release() RE_STD_NOEXCEPT
        {
            m_restore = false;

            return;
        }

    private:
        // not to be copied
        expected_keeper(
            const expected_keeper&
        );

        expected_keeper&
        operator=(
            const expected_keeper&
        );

        Old* m_place;
        Old  m_kept;
        bool m_restore;
    };

}  // internal

}  // re_std

#endif  // !RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_REINIT_HPP
