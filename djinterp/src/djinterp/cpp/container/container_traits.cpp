/*******************************************************************************
* djinterp [container]                                      container_traits.cpp
*
* Compiles traits/container_traits.hpp on its own.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/cpp/container/container_traits.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
#include "../../../../inc/djinterp/cpp/container/traits/container_traits.hpp"  // corresponding header


#endif  // floor, for now
