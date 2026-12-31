/*******************************************************************************
* re_std [core]                                                        version.h
*
* re_std's version.
*   One place states it: the release this tree is working toward, as three
* numbers and a pre-release label, which semantic versioning orders before the
* release it names: 1.0.0-dev comes before 1.0.0-rc.1, which comes before 1.0.0.
* The build reads it from here too - the CMake project takes its VERSION from
* these lines - so a release changes this file and nothing else names a number.
*   Up to 1.0.0 it is djinterp's as well, number and label: re_std was a part of
* djinterp to 0.9.0, and the two are released together until then.
*   RE_STD_VERSION_NUMBER puts the three numbers in one integer that #if can
* compare, and RE_STD_VERSION_AT_LEAST compares it with a version of the
* caller's:
*         #if RE_STD_VERSION_AT_LEAST(0, 9, 1)
*
* HOW TO USE
* ----------
*   Include it, <re_std/version.h>, where the version matters, and compare with
* RE_STD_VERSION_AT_LEAST, or read RE_STD_VERSION_STRING for a report. It needs
* nothing: it defines only macros. No other header includes it, since a file
* includes what it uses.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The release process sets the version
* here.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /include/re_std/version.h
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE VERSION
    -----------
    1.  Its parts
         1.  RE_STD_VERSION_MAJOR
         2.  RE_STD_VERSION_MINOR
         3.  RE_STD_VERSION_PATCH
         4.  RE_STD_VERSION_PRERELEASE
         5.  RE_STD_VERSION_IS_RELEASE
    2.  Its forms
         1.  RE_STD_VERSION_STRING
         2.  RE_STD_VERSION_NUMBER
         3.  RE_STD_VERSION_AT_LEAST
*/

#ifndef RE_STD_VERSION_H
#define RE_STD_VERSION_H 1


//==============================================================================
// 1.  THE VERSION
//==============================================================================
//   The release process changes the five parts and the string together;
// scripts/ci/check_version.py fails a build where they disagree.

// 1.1    Its parts
//------------------------------------------------------------------------------
// 1.1.1
// RE_STD_VERSION_MAJOR
//   constant: the major version: 0 until 1.0.0, then a change that breaks
// the stable API.
#define RE_STD_VERSION_MAJOR        0

// 1.1.2
// RE_STD_VERSION_MINOR
//   constant: the minor version: a release that adds to the API.
#define RE_STD_VERSION_MINOR        9

// 1.1.3
// RE_STD_VERSION_PATCH
//   constant: the patch version: a release that only fixes.
#define RE_STD_VERSION_PATCH        1

// 1.1.4
// RE_STD_VERSION_PRERELEASE
//   constant: the pre-release label, as a string: "dev" while the release is
// being built, "rc.1" and so on for its candidates, and "" for the release.
#define RE_STD_VERSION_PRERELEASE   ""

// 1.1.5
// RE_STD_VERSION_IS_RELEASE
//   constant: 1 for a release, 0 while the label is not empty, so that #if
// can tell the two apart.
#define RE_STD_VERSION_IS_RELEASE   1

// 1.2    Its forms
//------------------------------------------------------------------------------
// 1.2.1
// RE_STD_VERSION_STRING
//   constant: the version as semantic versioning spells it: the three
// numbers, and the label after a hyphen where there is one.
#define RE_STD_VERSION_STRING       "0.9.1"

// 1.2.2
// RE_STD_VERSION_NUMBER
//   constant: the three numbers in one integer, major * 1000000 + minor *
// 1000 + patch (9001 for 0.9.1), long so that it fits where int has 16 bits.
// It leaves the label out: 1.0.0-dev and 1.0.0 compare equal.
#define RE_STD_VERSION_NUMBER                                                  \
    ( ((RE_STD_VERSION_MAJOR) * 1000000L) +                                    \
      ((RE_STD_VERSION_MINOR) * 1000L)    +                                    \
      (RE_STD_VERSION_PATCH) )

// 1.2.3
// RE_STD_VERSION_AT_LEAST
//   macro: 1 when this version's numbers are at least the ones given, 0
// otherwise; usable in #if.
#define RE_STD_VERSION_AT_LEAST(major, minor, patch)                           \
    ( (RE_STD_VERSION_NUMBER) >= ( ((major) * 1000000L) +                      \
                                   ((minor) * 1000L)    +                      \
                                   (patch) ) )


#endif  // RE_STD_VERSION_H
