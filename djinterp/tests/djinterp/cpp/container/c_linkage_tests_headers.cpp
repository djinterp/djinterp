/*******************************************************************************
* djinterp [container]                               c_linkage_tests_headers.cpp
*
* container's C headers, included bare into C++. Each header declares C
* linkage (D_EXTERN_C_BEGIN and _END) itself, so this unit names their
* functions as C names; were one to lose it, the unit would ask for its
* function by a C++ name the C source does not define, and fail to link.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/c_linkage_tests_headers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
// djinterp
#include "c_linkage_tests.hpp"  // D_CK_CHECK, the declaration
#include <djinterp/c/container/array/array.h>               // under test
#include <djinterp/c/container/array/array_common.h>        // under test
#include <djinterp/c/container/array/circular_array.h>      // under test
#include <djinterp/c/container/array/ptr_array.h>           // under test
#include <djinterp/c/container/buffer/buffer_common.h>      // under test
#include <djinterp/c/container/buffer/text_buffer.h>        // under test
#include <djinterp/c/container/map/min_enum_map.h>          // under test
#include <djinterp/c/container/node/linked_node.h>          // under test
#include <djinterp/c/container/registry/registry.h>         // under test
#include <djinterp/c/container/registry/registry_common.h>  // under test
#include <djinterp/c/container/stack/min_stack.h>           // under test
#include <djinterp/c/container/tree/file/file_tree.h>       // under test
#include <djinterp/c/container/vector/ptr_vector.h>         // under test
#include <djinterp/c/container/vector/vector.h>             // under test
#include <djinterp/c/container/vector/vector_common.h>      // under test
#include <djinterp/c/container/array/array_filter.h>        // under test, if on


NS_DJINTERP
NS_TESTING

namespace
{

// ck_fn
//   alias: a function pointer each address is held as, whatever its type.
using ck_fn = void (*)();

// ck_table
//   variable: one function of each header, by address. volatile, so that no
// address is folded away and every one is asked of the linker.
ck_fn volatile const ck_table[] =
{
    reinterpret_cast<ck_fn>(&d_array_new),
    reinterpret_cast<ck_fn>(&d_array_common_init_sized),
    reinterpret_cast<ck_fn>(&d_circular_array_new),
    reinterpret_cast<ck_fn>(&d_ptr_array_new),
    reinterpret_cast<ck_fn>(&d_buffer_common_init_sized),
    reinterpret_cast<ck_fn>(&d_text_buffer_new),
    reinterpret_cast<ck_fn>(&d_min_enum_map_new),
    reinterpret_cast<ck_fn>(&d_linked_node_new),
    reinterpret_cast<ck_fn>(&d_registry_new),
    reinterpret_cast<ck_fn>(&d_registry_strcmp),
    reinterpret_cast<ck_fn>(&d_min_stack_new),
    reinterpret_cast<ck_fn>(&d_file_tree_node_new_file),
    reinterpret_cast<ck_fn>(&d_ptr_vector_new),
    reinterpret_cast<ck_fn>(&d_vector_new),
    reinterpret_cast<ck_fn>(&d_vector_common_init)
};

}   // namespace

/*
tests_c_linkage_container_headers
  container's C headers link from C++ without extern "C".
  Tests the following:
  - the table holds one function of each of the fifteen headers
  - each address is that of its C definition, so none is null
*/
bool tests_c_linkage_container_headers()
{
    const std::size_t count = sizeof(ck_table) / sizeof(ck_table[0]);

    D_CK_CHECK(count == 15u);

    // each address resolved against the header's C source
    for (std::size_t i = 0; i < count; ++i)
    {
        D_CK_CHECK(ck_table[i] != nullptr);
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
