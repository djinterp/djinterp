/*******************************************************************************
* djinterp [net]                                                  ftp_security.c
*
* Implementation of the security settings declared in ftp_security.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/ftp/ftp_security.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_security.h"  // corresponding header
// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // d_net_ascii_lower


//==============================================================================
// 2.  SECURITY
//==============================================================================

/*
d_ftp_protection_from_code
  As d_ftp_structure_from_code().
*/
bool
d_ftp_protection_from_code(
    char                    _code,
    enum dj_ftp_protection* _out
)
{
    // parameter validation
    if (!_out)
    {
        return false;
    }

    // PROT's level letters, in either case
    switch (d_net_ascii_lower(_code))
    {
        case 'c':
            *_out = D_FTP_PROTECTION_CLEAR;

            return true;

        case 's':
            *_out = D_FTP_PROTECTION_SAFE;

            return true;

        case 'e':
            *_out = D_FTP_PROTECTION_CONFIDENTIAL;

            return true;

        case 'p':
            *_out = D_FTP_PROTECTION_PRIVATE;

            return true;

        default:
            break;
    }

    return false;
}
