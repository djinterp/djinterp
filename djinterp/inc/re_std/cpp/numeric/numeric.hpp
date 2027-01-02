/*******************************************************************************
* djinterp [re_std]                                                  numeric.hpp
*
* umbrella header for re_std's <numeric> implementation.
*
* current contents:
*   serial folds:
*     accumulate (C++98), inner_product (C++98).
*   sequence-writing folds:
*     partial_sum (C++98), adjacent_difference (C++98).
*   sequence generation:
*     iota (C++11), ranges::iota (C++23).
*   number theory:
*     gcd (C++17), lcm (C++17), midpoint (C++20).
*   saturation arithmetic:
*     add_sat, sub_sat, mul_sat, div_sat, saturate_cast (C++26).
*   parallel-friendly folds (serial implementations):
*     reduce (C++17), transform_reduce (C++17),
*     inclusive_scan (C++17), exclusive_scan (C++17),
*     transform_inclusive_scan (C++17), transform_exclusive_scan (C++17).
*
* not here:
*   parallel-execution-policy overloads             - await <execution>
*
* design notes:
*   - reduce() and the scan family REQUIRE associative ops; the
*     standard permits parallel reordering. re_std's implementations
*     are currently serial. Calling code that respects the
*     associativity contract will not need to change when re_std
*     grows parallel infrastructure.
*   - accumulate() is a strict left-fold; its op need NOT be
*     associative. Use accumulate when iteration order matters.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <numeric> at once: it
* includes each header of its folder, numeric/.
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
* path:      /inc/re_std/cpp/numeric/numeric.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.09
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_NUMERIC_HPP
#define RE_STD_NUMERIC_HPP 1

// re_std
#include "../../config.hpp"                // RE_STD_* configuration
#include "./accumulate.hpp"                // accumulate
#include "./inner_product.hpp"             // inner_product
#include "./partial_sum.hpp"               // partial_sum
#include "./adjacent_difference.hpp"       // adjacent_difference
#include "./iota.hpp"                      // iota
#include "./ranges_iota.hpp"               // ranges::iota
#include "./gcd.hpp"                       // gcd
#include "./lcm.hpp"                       // lcm
#include "./midpoint.hpp"                  // midpoint, of integers, pointers
#include "./midpoint_floating.hpp"         // midpoint, of floating-point
#include "./saturation_arith.hpp"          // add_sat and its like
#include "./reduce.hpp"                    // reduce
#include "./transform_reduce.hpp"          // transform_reduce
#include "./inclusive_scan.hpp"            // inclusive_scan
#include "./exclusive_scan.hpp"            // exclusive_scan
#include "./transform_inclusive_scan.hpp"  // transform_inclusive_scan
#include "./transform_exclusive_scan.hpp"  // transform_exclusive_scan


#endif  // RE_STD_NUMERIC_HPP
