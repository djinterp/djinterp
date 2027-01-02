/*******************************************************************************
* djinterp [re_std]                                         raw_memory_guard.hpp
*
* raw_memory_guard:
*   Ends the objects that were made in raw memory where one of them throws
* while it is made, so that the memory holds none again.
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
* path:      /inc/re_std/cpp/memory/raw_memory_guard.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RAW_MEMORY_GUARD_HPP
#define RE_STD_MEMORY_RAW_MEMORY_GUARD_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./addressof.hpp"   // addressof
#include "./destroy_at.hpp"  // destroy_at


namespace re_std
{

namespace internal
{

    // raw_memory_guard
    //   class: the objects that were made one after another so far, which it
    // ends where an exception leaves the rest unmade.
    template<typename Iter>
    class raw_memory_guard
    {
    public:
        /**
         * @brief Begins with none.
         *
         * @param[in] _at  the place of the next object: it is to outlive the
         *                 guard.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        raw_memory_guard(
            const Iter& _at
        )
            : m_first(_at),
              m_at(re_std::addressof(_at)),
              m_is_done(false)
        {}

        /**
         * @brief Ends them, unless all were made.
         */
        RE_STD_CONSTEXPR_CPP20
        ~raw_memory_guard()
        {
            if (!m_is_done)
            {
                for (; m_first != *m_at; ++m_first)
                {
                    re_std::destroy_at(re_std::addressof(*m_first));
                }
            }
        }

        raw_memory_guard(
            const raw_memory_guard&
        ) = delete;

        raw_memory_guard&
        operator=(
            const raw_memory_guard&
        ) = delete;

        /**
         * @brief Says that all were made.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        done() RE_STD_NOEXCEPT
        {
            m_is_done = true;

            return;
        }

    private:
        Iter        m_first;
        const Iter* m_at;
        bool        m_is_done;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RAW_MEMORY_GUARD_HPP
