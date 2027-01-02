/*******************************************************************************
* re_std [typeindex]                                              type_index.hpp
*
* class type_index:
*   Copyable, assignable wrapper around a std::type_info reference, so a
* type's identity can be used as a key in associative and unordered
* containers. Mirrors std::type_index (C++11). Holds a const type_info*
* (never null — there is no default ctor, matching std), so the type is
* copyable and assignable where a bare type_info is not.
*
*   re_std has no <typeinfo> re-export module; type_index uses std::type_info
* directly behind RE_STD_HAS_RTTI (the same RTTI gate
* any/bad_any_cast uses). The whole class is unavailable when RTTI /
* <typeinfo> is absent — type_index is meaningless without it.
*
*   Tiered surface: the six relational operators ship as explicit members
* on C++11–C++17; on C++20 they are replaced by operator== plus
* operator<=> (returning re_std::strong_ordering, from the shipped
* re_std::compare), with the compiler synthesising !=, <, <=, >, >= — the
* explicit legacy four are gated out there to avoid redundant/ambiguous
* candidates. Not constexpr on any tier: type_info::before / hash_code /
* name are not constant expressions (true of std::type_index too).
*
* HOW TO USE
* ----------
*   Include this header for re_std::type_index, part of re_std's <typeindex>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/typeindex/type_index.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_TYPEINDEX_TYPE_INDEX_HPP
#define RE_STD_TYPEINDEX_TYPE_INDEX_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
#if RE_STD_HAS_RTTI

// std
#include <cstddef>   // size_t
#include <typeinfo>  // std::type_info

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
#include "../compare/strong_ordering.hpp"  // strong_ordering (C++20 op<=>)
#endif


namespace re_std
{

    // type_index
    //   class: lightweight, copyable handle to a type's std::type_info.
    class type_index
    {
    public:

        /**
         * @brief Constructs a type_index referring to _tinfo.
         *
         * @note    Implicit, as std's is, so that `type_index ti = typeid(T);`
         *          works. Stores the address of the type_info, which has static
         *          storage duration.
         *
         * @param[in] _tinfo  the type_info, as typeid gives it.
         */
        type_index(
            const std::type_info& _tinfo
        ) noexcept
            : m_target(&_tinfo)
        {}

        /**
         * @brief Tells whether two type_indexes denote the same type.
         *
         * @param[in] _rhs  the other type_index.
         * @return true when the two type_infos denote the same type.
         */
        bool operator==(
            const type_index& _rhs
        ) const noexcept
        {
            return *m_target == *_rhs.m_target;
        }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
        // legacy relational operators (C++11–C++17). On C++20 these are
        // synthesised from operator<=> / operator==, so they are gated out
        // to avoid redundant explicit candidates.
        /**
         * @brief Tells whether two type_indexes denote different types.
         *
         * @param[in] _rhs  the other type_index.
         * @return true when the two type_infos denote different types.
         */
        bool operator!=(
            const type_index& _rhs
        ) const noexcept
        {
            return *m_target != *_rhs.m_target;
        }

        /**
         * @brief Tells whether this type comes before _rhs's in the
         *        implementation's collation order.
         *
         * @param[in] _rhs  the other type_index.
         * @return the result of type_info::before.
         */
        bool operator<(
            const type_index& _rhs
        ) const noexcept
        {
            return m_target->before(*_rhs.m_target) != 0;
        }

        /**
         * @brief Tells whether this type comes after _rhs's in the
         *        implementation's collation order.
         *
         * @param[in] _rhs  the other type_index.
         * @return true when _rhs's type comes before this one.
         */
        bool operator>(
            const type_index& _rhs
        ) const noexcept
        {
            return _rhs.m_target->before(*m_target) != 0;
        }

        /**
         * @brief Tells whether this type does not come after _rhs's in the
         *        implementation's collation order.
         *
         * @param[in] _rhs  the other type_index.
         * @return true unless _rhs's type comes before this one.
         */
        bool operator<=(
            const type_index& _rhs
        ) const noexcept
        {
            return _rhs.m_target->before(*m_target) == 0;
        }

        /**
         * @brief Tells whether this type does not come before _rhs's in the
         *        implementation's collation order.
         *
         * @param[in] _rhs  the other type_index.
         * @return true unless this type comes before _rhs's.
         */
        bool operator>=(
            const type_index& _rhs
        ) const noexcept
        {
            return m_target->before(*_rhs.m_target) == 0;
        }
#endif  // !C++20

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        /**
         * @brief Compares two type_indexes three ways (C++20).
         *
         * @note    Built from type_info::before; the compiler rewrites <, <=, >
         *          and >= from this, and != from ==.
         *
         * @param[in] _rhs  the other type_index.
         * @return equal for the same type, else less or greater by
         *         type_info::before.
         */
        re_std::strong_ordering operator<=>(
            const type_index& _rhs
        ) const noexcept
        {
            if (*m_target == *_rhs.m_target)
            {
                return re_std::strong_ordering::equal;
            }

            if (m_target->before(*_rhs.m_target) != 0)
            {
                return re_std::strong_ordering::less;
            }

            return re_std::strong_ordering::greater;
        }
#endif  // C++20

        /**
         * @brief Returns the hash code of the type, as type_info::hash_code
         *        gives it (C++11).
         *
         * @return a value equal for type_indexes denoting the same type; the
         *         key hash<type_index> uses.
         */
        std::size_t hash_code() const noexcept
        {
            return m_target->hash_code();
        }

        /**
         * @brief Returns the implementation-defined name of the type, as
         *        type_info::name gives it.
         *
         * @return a null-terminated string.
         */
        const char* name() const noexcept
        {
            return m_target->name();
        }

    private:

        const std::type_info* m_target;
    };

}  // re_std
#endif  // RE_STD_HAS_RTTI
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPEINDEX_TYPE_INDEX_HPP
