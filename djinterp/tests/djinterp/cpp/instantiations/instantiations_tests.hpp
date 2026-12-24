/*******************************************************************************
* djinterp [instantiations]                             instantiations_tests.hpp
*
*   What every source of the instantiation suite reads first: the std headers
* its arguments come from, and two samples of its own. A template argument of
* int stands for whatever its template asks nothing of; when it asks
* something, give it a better one.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTING_INSTANTIATIONS_
#define DJINTERP_TESTING_INSTANTIATIONS_ 1

// std
#include <condition_variable>  // std::condition_variable
#include <functional>          // std::function, std::hash
#include <list>                // std::list
#include <map>                 // std::map
#include <memory>              // std::allocator
#include <ratio>               // std::milli
#include <string>              // std::string
#include <vector>              // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root


NS_DJINTERP
NS_TESTING

// sample_enum
//   enum: the enumeration for a template that wants one, counted as they are.
enum class sample_enum
{
    first,
    second,
    count
};

// sample_list
//   type: a template of one parameter, which std::vector is not.
template<typename Type>
using sample_list = std::vector<Type>;

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTING_INSTANTIATIONS_
