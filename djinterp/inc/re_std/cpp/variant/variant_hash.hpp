/*******************************************************************************
* djinterp [re_std]                                             variant_hash.hpp
*
* hash<variant<Types...>>:
*   The hash of the value, mixed with the number of its alternative, so that
* variant<int, long> of 1 as the one and as the other differ; and a number of
* its own for a variant without a value. There where every alternative has a
* hash.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash of a variant, part of re_std's
* <variant>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/variant/variant_hash.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_HASH_HPP
#define RE_STD_VARIANT_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/hash.hpp"          // hash, is_hashed
#include "../type_traits/type_traits.hpp"  // remove_const
#include "./monostate_hash.hpp"            // hash<monostate>
#include "./variant.hpp"                   // variant
#include "./variant_dispatch.hpp"          // variant_switch
#include "./variant_visitation.hpp"        // variant_access


namespace re_std
{

namespace internal
{

    // variant_step_hashes
    //   struct: the step that hashes an alternative.
    template<typename... Types>
    struct variant_step_hashes
    {
        /**
         * @brief Hashes alternative Index of a variant.
         *
         * @param[in] _variant  the variant.
         * @return the hash.
         */
        template<std::size_t Index>
        static
        std::size_t
        at(
            const variant<Types...>& _variant
        )
        {
            return hash<typename remove_const<
                typename type_at<Index, Types...>::type>::type>()(
                    variant_access::at<Index>(_variant));
        }
    };

    // variant_hash
    //   class: the hash of a variant of which an alternative has none:
    // disabled, as std's are.
    template<bool        IsHashed,
             typename... Types>
    class variant_hash
        : public hash_disabled
    {};

    // variant_hash<true, Types...>
    //   class: that of one whose alternatives all have one.
    template<typename... Types>
    class variant_hash<true, Types...>
    {
    public:
        // argument_type
        //   type: variant<Types...>. std has dropped the name in C++20.
        typedef variant<Types...> argument_type;

        // result_type
        //   type: size_t, as argument_type.
        typedef std::size_t result_type;

        /**
         * @brief Hashes a variant.
         *
         * @param[in] _variant  the variant.
         * @return its value's hash, mixed with the alternative's number.
         */
        std::size_t
        operator()(
            const variant<Types...>& _variant
        ) const
        {
            const std::size_t golden = static_cast<std::size_t>(0x9e3779b9u);

            if (_variant.valueless_by_exception())
            {
                return golden;
            }

            const std::size_t index = _variant.index();
            const std::size_t value = variant_switch<
                std::size_t,
                variant_step_hashes<Types...>,
                0,
                sizeof...(Types)>::call(index,
                                        _variant);

            return (value ^ ((index * golden) + (value << 6) + (value >> 2)));
        }
    };

}  // internal

// hash<variant<Types...>>
//   struct: the hash of a variant.
template<typename... Types>
struct hash<variant<Types...> >
    : internal::variant_hash<
          conjunction<internal::is_hashed<
              typename remove_const<Types>::type>...>::value,
          Types...>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_HASH_HPP
