/*******************************************************************************
* djinterp [re_std]                                         variant_dispatch.hpp
*
* A number that is known as the program runs, as one that the compiler knows:
*   A variant knows by a number which of its alternatives it holds, and what is
* to be done with the alternative asks for its type. variant_switch calls a step
* with the one that belongs to the number: a switch of eight cases, and another
* one where there are more, which the compiler makes a table or a few
* comparisons of.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <variant> instead.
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
* path:      /inc/re_std/cpp/variant/variant_dispatch.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_DISPATCH_HPP
#define RE_STD_VARIANT_DISPATCH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../utility/forward.hpp"      // forward
#include "../utility/unreachable.hpp"  // unreachable


namespace re_std
{

namespace internal
{

    // variant_case
    //   struct: one case of a switch: what Step does for Index.
    template<typename    Result,
             typename    Step,
             std::size_t Index,
             bool        IsThere>
    struct variant_case
    {
        /**
         * @brief Has the step done.
         *
         * @param[in] _args  what the step is called with, forwarded.
         * @return what it gives.
         */
        template<typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            Args&&... _args
        )
        {
            return Step::template at<Index>(re_std::forward<Args>(_args)...);
        }
    };

    // variant_case<Result, Step, Index, false>
    //   struct: a case beyond the last number, which no variant has.
    template<typename    Result,
             typename    Step,
             std::size_t Index>
    struct variant_case<Result, Step, Index, false>
    {
        /**
         * @brief Is not reached.
         *
         * @return never.
         */
        template<typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            Args&&...
        )
        {
            re_std::unreachable();
        }
    };

    // variant_switch
    //   struct: the switch over the numbers from First on, of Count.
    template<typename    Result,
             typename    Step,
             std::size_t First,
             std::size_t Count,
             bool        IsThere = (First < Count)>
    struct variant_switch
    {
        /**
         * @brief Has Step done for a number.
         *
         * @param[in] _index  the number, from First to less than Count.
         * @param[in] _args   what the step is called with, forwarded.
         * @return what it gives.
         */
        template<typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            std::size_t _index,
            Args&&...   _args
        )
        {
            switch (_index - First)
            {
                case 0:
                    return variant_case<
                        Result, Step, First + 0, (First + 0 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                case 1:
                    return variant_case<
                        Result, Step, First + 1, (First + 1 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                case 2:
                    return variant_case<
                        Result, Step, First + 2, (First + 2 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                case 3:
                    return variant_case<
                        Result, Step, First + 3, (First + 3 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                case 4:
                    return variant_case<
                        Result, Step, First + 4, (First + 4 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                case 5:
                    return variant_case<
                        Result, Step, First + 5, (First + 5 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                case 6:
                    return variant_case<
                        Result, Step, First + 6, (First + 6 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                case 7:
                    return variant_case<
                        Result, Step, First + 7, (First + 7 < Count)>::call(
                            re_std::forward<Args>(_args)...);

                default:
                    return variant_switch<
                        Result, Step, First + 8, Count>::call(
                            _index,
                            re_std::forward<Args>(_args)...);
            }
        }
    };

    // variant_switch<Result, Step, First, Count, false>
    //   struct: the switch after the last number.
    template<typename    Result,
             typename    Step,
             std::size_t First,
             std::size_t Count>
    struct variant_switch<Result, Step, First, Count, false>
    {
        /**
         * @brief Is not reached.
         *
         * @return never.
         */
        template<typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            std::size_t,
            Args&&...
        )
        {
            re_std::unreachable();
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_DISPATCH_HPP
