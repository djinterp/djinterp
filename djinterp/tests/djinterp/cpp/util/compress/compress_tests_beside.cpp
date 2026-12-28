/*******************************************************************************
* djinterp [utility]                                   compress_tests_beside.cpp
*
*   Tests that compress.hpp and filesys's file_stat.hpp share a translation
* unit. Each once declared djinterp::status, the facade as its status type and
* filesys as its snapshot call, so a unit could not include both; the facade's
* type is DPackStatus now. That this unit compiles is half the test; the body
* checks that each name is what its header means by it.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/compress/compress_tests_beside.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./compress_tests.hpp"  // corresponding header
// std
#include <type_traits>  // std::is_same
#include <utility>      // std::declval
// djinterp
#include "../../../../../inc/djinterp/cpp/filesys/file_stat.hpp"  // status,
                                                                  // DFileStatus


NS_DJINTERP
NS_TESTING

/*
tests_compress_beside_filesys
  Confirms the facade and filesys's snapshots in one unit, each with its own
  name.
  Tests the following:
  - DPackStatus is the kernel's enum dj_pack_status, not a second type
  - djinterp::status is filesys's call, which answers a DFileStatus

*/
bool
tests_compress_beside_filesys()
{
    const bool kernel_status  = std::is_same<DPackStatus,
                                             enum dj_pack_status>::value;
    const bool filesys_status =
        std::is_same<decltype(::djinterp::status(std::declval<const DPath&>(),
                                                 std::declval<DError&>())),
                     DFileStatus>::value;

    D_CP_CHECK(kernel_status);
    D_CP_CHECK(filesys_status);

    return true;
}

NS_END  // testing
NS_END  // djinterp
