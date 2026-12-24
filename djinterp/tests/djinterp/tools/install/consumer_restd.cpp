/*******************************************************************************
* djinterp [tools]                                            consumer_restd.cpp
*
*   A C++98 program that takes re_std from an installed djinterp, by an umbrella
* with no extension and by a header, and links nothing of it.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/tools/install/consumer_restd.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <vector>  // std::vector
// re_std
#include <re_std/cpp/algorithm/sort.hpp>      // re_std::sort
#include <re_std/cpp/array/array_umbrella>  // re_std::array


int
main()
{
    std::vector<int> values;

    values.push_back(3);
    values.push_back(1);
    values.push_back(2);

    re_std::sort(values.begin(), values.end());

    const re_std::array<int, 3> held = { { values[0], values[1], 9 } };

    return ( (values[0] == 1)  &&
             (values[2] == 3)  &&
             (held.back() == 9) )
           ? 0
           : 1;
}
