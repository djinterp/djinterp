/*******************************************************************************
* djinterp [container]                                     array_lock_policy.hpp
*
* The lock policy of the concurrent arrays, read from their options.
*   DThreadsafeArray and DCowArray read their lock policy from their options
* (DContainerOptLockPolicy<Policy>). When the options name none, they take
* D_CFG_CONTAINER_DEFAULT_LOCK_POLICY (DDefaultLockPolicy unless a project
* changes it); when D_CFG_CONTAINER_REQUIRE_LOCK_POLICY is 1, they don't
* compile, and the message names the option. Both knobs live in cfg_array.h;
* this header is the one place that reads them.
*
* HOW TO USE
* ----------
*   Included by threadsafe_array.hpp and cow_array.hpp; name a policy with
* DContainerOptLockPolicy<P> in an array's options, and has_lock_policy_option
* tells whether a pack names one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_DEFAULT_LOCK_POLICY (cfg_array.h) names the lock policy used
* when the options name none; with D_CFG_CONTAINER_REQUIRE_LOCK_POLICY at 1 an
* array that names none does not compile. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/array/array_lock_policy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.05
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHETHER OPTIONS NAME A POLICY
    -----------------------------
2.  THE POLICY RESOLVED
    -------------------
*/

#ifndef DJINTERP_CONTAINER_ARRAY_LOCK_POLICY_HPP
#define DJINTERP_CONTAINER_ARRAY_LOCK_POLICY_HPP 1

// fLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant, std::is_same
// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../../sync/lock_policy.hpp"  // DDefaultLockPolicy
#include "../container_options.hpp"    // DContainerAxis, container_axis_*
// config
#include "../../../config/cpp/container/array/cfg_array.h"  // the two knobs


NS_DJINTERP


//==============================================================================
// 1.  WHETHER OPTIONS NAME A POLICY
//==============================================================================

// has_lock_policy_option
//   trait: true when the option set Set names a lock policy
// (DContainerOptLockPolicy<Policy>).
template<typename Set>
struct has_lock_policy_option : std::integral_constant<
    bool,
    !std::is_same<container_axis_type_t<Set,
                                        DContainerAxis::lock_policy,
                                        void>,
                  void>::value>
{};


//==============================================================================
// 2.  THE POLICY RESOLVED
//==============================================================================

NS_INTERNAL

    // resolve_lock_policy
    //   helper: the lock policy Set names, or Default when it names none;
    // with Require, naming none is a compile-time error.  Default and
    // Require come from cfg_array.h's knobs; the suite passes its own to
    // test them.
    template<typename Set,
             typename Default = D_CFG_CONTAINER_DEFAULT_LOCK_POLICY,
             bool     Require = (D_CFG_CONTAINER_REQUIRE_LOCK_POLICY != 0)>
    struct resolve_lock_policy
    {
        D_STATIC_ASSERT(( (!Require) ||
                          (has_lock_policy_option<Set>::value) ),
                        "D_CFG_CONTAINER_REQUIRE_LOCK_POLICY is 1: name the "
                        "array's lock policy with "
                        "DContainerOptLockPolicy<Policy> (DNullLockPolicy for "
                        "none).");

        using type = container_axis_type_t<
            Set,
            DContainerAxis::lock_policy,
            Default>;
    };

    // resolve_lock_policy_t
    //   type: resolve_lock_policy<Set>::type.
    template<typename Set>
    using resolve_lock_policy_t =
        typename resolve_lock_policy<Set>::type;

NS_END  // internal
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ARRAY_LOCK_POLICY_HPP
