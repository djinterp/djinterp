/*******************************************************************************
* djinterp [re_std]                                            optional_hash.hpp
*
* hash<optional<T>>:
*   The value's hash, and a number of its own for an empty optional. There where
* hash<T> is; a const T is hashed as T.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash of an optional, part of re_std's
* <optional>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/optional/optional_hash.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_HASH_HPP
#define RE_STD_OPTIONAL_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/hash.hpp"          // hash, is_hashed
#include "../type_traits/type_traits.hpp"  // remove_const
#include "./optional.hpp"                  // optional


namespace re_std
{

namespace internal
{

    // optional_hash
    //   class: the hash of an optional<Type>, where a Type has none: disabled,
    // as std's are.
    template<typename Type,
             bool     IsHashed = is_hashed<
                 typename remove_const<Type>::type>::value>
    class optional_hash
        : public hash_disabled
    {};

    // optional_hash<Type, true>
    //   class: that of a Type that has one.
    template<typename Type>
    class optional_hash<Type, true>
    {
    public:
        // argument_type
        //   type: optional<Type>. std has dropped the name in C++20.
        typedef optional<Type> argument_type;

        // result_type
        //   type: size_t, as argument_type.
        typedef std::size_t result_type;

        /**
         * @brief Hashes an optional.
         *
         * @param[in] _optional  the optional.
         * @return its value's hash, or for an empty one a number that a small
         *         integer's hash is not.
         */
        std::size_t
        operator()(
            const optional<Type>& _optional
        ) const
        {
            return ( _optional.has_value()
                     ? hash<typename remove_const<Type>::type>()(*_optional)
                     : static_cast<std::size_t>(0x9e3779b9u) );
        }
    };

}  // internal

// hash<optional<Type>>
//   struct: the hash of an optional.
template<typename Type>
struct hash<optional<Type> >
    : internal::optional_hash<Type>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_HASH_HPP
