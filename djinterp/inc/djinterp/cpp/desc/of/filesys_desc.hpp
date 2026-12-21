/*******************************************************************************
* djinterp [desc]                                               filesys_desc.hpp
*
*   The C++ face of desc's describers of filesys's types
* (desc/of/filesys_desc.h): units<T> and type_name<T> for a file's status and
* a directory entry at each width filesys builds, and for a filesys notice, so
* describe(status) is the status's description. Built where the C describers
* are (D_CFG_DESC_OF_FILESYS); from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(status) is a struct dj_stat_t's description at
* desc.ring; describe(notice, D_DESC_RING_SENTENCE) is a notice's sentence.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_FILESYS (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/filesys_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  filesys's types
         1.  units<dj_stat64_t>
         2.  units<dj_dirent64_t>
         3.  units<dj_stat32_t>
         4.  units<dj_dirent32_t>
         5.  units<dj_file_notice>
*/

#ifndef DJINTERP_DESC_OF_FILESYS_DESC_HPP
#define DJINTERP_DESC_OF_FILESYS_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                      // D_DESC_OF_UNITS
#include "../../../c/desc/of/filesys_desc.h"  // the describers

#if D_INTERNAL_DESC_OF_FILESYS


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    filesys's types
//------------------------------------------------------------------------------
#if D_FILE_64_IS_AVAILABLE
// 1.1.1
// units<dj_stat64_t>
//   trait: a 64-bit status's units and name, from its C description.
D_DESC_OF_UNITS(dj_stat64_t);

// 1.1.2
// units<dj_dirent64_t>
//   trait: a 64-bit directory entry's units and name, from its C description.
D_DESC_OF_UNITS(dj_dirent64_t);
#endif

// 1.1.3
// units<dj_stat32_t>
//   trait: a 32-bit status's units and name, from its C description.
D_DESC_OF_UNITS(dj_stat32_t);

// 1.1.4
// units<dj_dirent32_t>
//   trait: a 32-bit directory entry's units and name, from its C description.
D_DESC_OF_UNITS(dj_dirent32_t);

// 1.1.5
// units<dj_file_notice>
//   trait: a notice's units and name, from its C description.
D_DESC_OF_UNITS(dj_file_notice);

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_FILESYS


#endif  // DJINTERP_DESC_OF_FILESYS_DESC_HPP
