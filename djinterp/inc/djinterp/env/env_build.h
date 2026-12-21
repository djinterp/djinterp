/*******************************************************************************
* djinterp [env]                                                     env_build.h
*
* djinterp build-configuration detection.
*   Compile-time detection of Debug vs. Release builds, exposing the
* D_ENV_BUILD_* interface.
*   It includes its own configuration, cfg_env_build.h, and reads no other env
* section, so it gives the same answers whether a unit includes it directly or
* through env.h.
*
* HOW TO USE
* ----------
*   Include env.h, or this header alone, and read D_ENV_BUILD_* in #if.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_ENV_BUILD_ENABLED (cfg_env_build.h): 0 skips detection, for a build
* that pre-defines its answer.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/env/env_build.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.03.27
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_ENV_BUILD_H
#define DJINTERP_ENV_BUILD_H 1

// djinterp
#include "../config/env/cfg_env_build.h"  // D_CFG_ENV_BUILD_ENABLED


// D_ENV_BUILD_DEBUG / D_ENV_BUILD_RELEASE / D_ENV_BUILD_TYPE
//   constant: exactly one of D_ENV_BUILD_DEBUG and D_ENV_BUILD_RELEASE is
// defined, to 1, and D_ENV_BUILD_TYPE names it ("Debug" or "Release"). With
// detection disabled, the D_ENV_DETECTED_BUILD_* overrides decide, and neither
// is defined if neither override is.
#if D_CFG_IS_ON(D_CFG_ENV_BUILD_ENABLED)
    // automatic detection
    // note: !defined(NDEBUG) means builds that define neither DEBUG nor
    // NDEBUG will be classified as Debug. If this is too aggressive for
    // your build system, consider requiring an affirmative debug signal.
    #if ( defined(DEBUG)   ||                                                  \
          defined(_DEBUG)  ||                                                  \
          !defined(NDEBUG) )
        #define D_ENV_BUILD_DEBUG   1
        // D_ENV_BUILD_TYPE
        //   constant: the build's type, "Debug" or "Release".
        #define D_ENV_BUILD_TYPE    "Debug"
    #else
        // D_ENV_BUILD_RELEASE
        //   feature: 1 for a release build, 0 for a debug one.
        #define D_ENV_BUILD_RELEASE 1
        // D_ENV_BUILD_TYPE
        //   constant: the build's type, "Debug" or "Release".
        #define D_ENV_BUILD_TYPE    "Release"
    #endif
#else
    // manual detection
    #ifdef D_ENV_DETECTED_BUILD_DEBUG
        #define D_ENV_BUILD_DEBUG   1
        // D_ENV_BUILD_TYPE
        //   constant: the build's type, "Debug" or "Release".
        #define D_ENV_BUILD_TYPE    "Debug"
    #elif defined(D_ENV_DETECTED_BUILD_RELEASE)
        // D_ENV_BUILD_RELEASE
        //   feature: 1 for a release build, 0 for a debug one.
        #define D_ENV_BUILD_RELEASE 1
        // D_ENV_BUILD_TYPE
        //   constant: the build's type, "Debug" or "Release".
        #define D_ENV_BUILD_TYPE    "Release"
    #endif  // D_ENV_DETECTED_BUILD_DEBUG
#endif  // D_CFG_ENV_BUILD_ENABLED


#endif  // DJINTERP_ENV_BUILD_H
