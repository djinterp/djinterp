/*******************************************************************************
* djinterp [tools]                                                        crlf.h
*
* CRLF line ends, kept by the table written again.
*
*
* path:      /tests/dawk/toc/data/before/crlf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Limits
         1.  D_TOC_MIN
         2.  D_TOC_MAX
    2.  Names
         1.  D_TOC_NAME
              1.  D_TOC_NAME_SHORT
2.  OPERATIONS
    ----------
    1.  Reading
         1.  d_toc_read
*/

#ifndef TOC_CRLF_H
#define TOC_CRLF_H 1

//==============================================================================
// 1.  CONSTANTS
//==============================================================================


// 1.1    Limits
//------------------------------------------------------------------------------
// 1.1.1
// D_TOC_MIN
//   constant: a fixture's d_toc_min.
#define D_TOC_MIN 1

// 1.1.2
// D_TOC_MAX
//   constant: a fixture's d_toc_max.
#define D_TOC_MAX 1

// 1.2    Names
//------------------------------------------------------------------------------
// 1.2.1
// D_TOC_NAME
//   constant: a fixture's d_toc_name.
#define D_TOC_NAME 1

// 1.2.1.1
// D_TOC_NAME_SHORT
//   constant: the short one.
#define D_TOC_NAME_SHORT 1

//==============================================================================
// 2.  OPERATIONS
//==============================================================================


// 2.1    Reading
//------------------------------------------------------------------------------
// 2.1.1
// d_toc_read
//   function: a fixture's d_toc_read.
int d_toc_read;

#endif  // TOC_CRLF_H
