/*******************************************************************************
* djinterp [tools]                                           macos_macho_flags.c
*
* The Mach-O example against mach-o/loader.h: every header flag,
* compared with the platform's own at compile time. Built where the
* build targets macOS.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/bitwisedom/platform/macos_macho_flags.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.10
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdint.h>  // uint32_t
// macos
#include <mach-o/loader.h>  // MH_NOUNDEFS, ...
// bitwisedom
#include "macos_macho_flags.h"  // the example, as bitwisedom-gen wrote it


// D_INTERNAL_SAME
//   macro: ours is theirs, compared as the 32 unsigned bits both are.
#define D_INTERNAL_SAME(_ours, _theirs)                                        \
    _Static_assert((uint32_t)(_ours) == (uint32_t)(_theirs),                   \
                   #_ours " is " #_theirs)

// every flag; the newest only where the SDK has them
D_INTERNAL_SAME(MACHO_MH_NOUNDEFS, MH_NOUNDEFS);
D_INTERNAL_SAME(MACHO_MH_INCRLINK, MH_INCRLINK);
D_INTERNAL_SAME(MACHO_MH_DYLDLINK, MH_DYLDLINK);
D_INTERNAL_SAME(MACHO_MH_BINDATLOAD, MH_BINDATLOAD);
D_INTERNAL_SAME(MACHO_MH_PREBOUND, MH_PREBOUND);
D_INTERNAL_SAME(MACHO_MH_SPLIT_SEGS, MH_SPLIT_SEGS);
D_INTERNAL_SAME(MACHO_MH_LAZY_INIT, MH_LAZY_INIT);
D_INTERNAL_SAME(MACHO_MH_TWOLEVEL, MH_TWOLEVEL);
D_INTERNAL_SAME(MACHO_MH_FORCE_FLAT, MH_FORCE_FLAT);
D_INTERNAL_SAME(MACHO_MH_NOMULTIDEFS, MH_NOMULTIDEFS);
D_INTERNAL_SAME(MACHO_MH_NOFIXPREBINDING, MH_NOFIXPREBINDING);
D_INTERNAL_SAME(MACHO_MH_PREBINDABLE, MH_PREBINDABLE);
D_INTERNAL_SAME(MACHO_MH_ALLMODSBOUND, MH_ALLMODSBOUND);
D_INTERNAL_SAME(MACHO_MH_SUBSECTIONS_VIA_SYMBOLS, MH_SUBSECTIONS_VIA_SYMBOLS);
D_INTERNAL_SAME(MACHO_MH_CANONICAL, MH_CANONICAL);
D_INTERNAL_SAME(MACHO_MH_WEAK_DEFINES, MH_WEAK_DEFINES);
D_INTERNAL_SAME(MACHO_MH_BINDS_TO_WEAK, MH_BINDS_TO_WEAK);
D_INTERNAL_SAME(MACHO_MH_ALLOW_STACK_EXECUTION, MH_ALLOW_STACK_EXECUTION);
D_INTERNAL_SAME(MACHO_MH_ROOT_SAFE, MH_ROOT_SAFE);
D_INTERNAL_SAME(MACHO_MH_SETUID_SAFE, MH_SETUID_SAFE);
D_INTERNAL_SAME(MACHO_MH_NO_REEXPORTED_DYLIBS, MH_NO_REEXPORTED_DYLIBS);
D_INTERNAL_SAME(MACHO_MH_PIE, MH_PIE);
D_INTERNAL_SAME(MACHO_MH_DEAD_STRIPPABLE_DYLIB, MH_DEAD_STRIPPABLE_DYLIB);
D_INTERNAL_SAME(MACHO_MH_HAS_TLV_DESCRIPTORS, MH_HAS_TLV_DESCRIPTORS);
D_INTERNAL_SAME(MACHO_MH_NO_HEAP_EXECUTION, MH_NO_HEAP_EXECUTION);
#if defined(MH_APP_EXTENSION_SAFE)
D_INTERNAL_SAME(MACHO_MH_APP_EXTENSION_SAFE, MH_APP_EXTENSION_SAFE);
#endif
#if defined(MH_NLIST_OUTOFSYNC_WITH_DYLDINFO)
D_INTERNAL_SAME(MACHO_MH_NLIST_OUTOFSYNC_WITH_DYLDINFO, MH_NLIST_OUTOFSYNC_WITH_DYLDINFO);
#endif
#if defined(MH_SIM_SUPPORT)
D_INTERNAL_SAME(MACHO_MH_SIM_SUPPORT, MH_SIM_SUPPORT);
#endif
#if defined(MH_DYLIB_IN_CACHE)
D_INTERNAL_SAME(MACHO_MH_DYLIB_IN_CACHE, MH_DYLIB_IN_CACHE);
#endif

// the typical files
D_INTERNAL_SAME(MACHO_EXECUTABLE, MH_NOUNDEFS | MH_DYLDLINK | MH_TWOLEVEL | MH_PIE);
D_INTERNAL_SAME(MACHO_DYLIB, MH_NOUNDEFS | MH_DYLDLINK | MH_TWOLEVEL | MH_NO_REEXPORTED_DYLIBS);
