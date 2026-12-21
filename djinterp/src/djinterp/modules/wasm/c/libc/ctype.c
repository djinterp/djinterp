/*******************************************************************************
* djinterp [wasm]                                                        ctype.c
*
* ASCII character classes, as the C locale has them.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/ctype.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <ctype.h>  // corresponding header


/*
isdigit
  As C's isdigit.
*/
int
isdigit(
    int _c
)
{
    return ( (_c >= '0') &&
             (_c <= '9') );
}

/*
isupper
  As C's isupper.
*/
int
isupper(
    int _c
)
{
    return ( (_c >= 'A') &&
             (_c <= 'Z') );
}

/*
islower
  As C's islower.
*/
int
islower(
    int _c
)
{
    return ( (_c >= 'a') &&
             (_c <= 'z') );
}

/*
isalpha
  As C's isalpha.
*/
int
isalpha(
    int _c
)
{
    return ( (isupper(_c)) ||
             (islower(_c)) );
}

/*
isalnum
  As C's isalnum.
*/
int
isalnum(
    int _c
)
{
    return ( (isalpha(_c)) ||
             (isdigit(_c)) );
}

/*
isprint
  As C's isprint.
*/
int
isprint(
    int _c
)
{
    return ( (_c >= 0x20) &&
             (_c < 0x7f) );
}

/*
isgraph
  As C's isgraph.
*/
int
isgraph(
    int _c
)
{
    return ( (_c > 0x20) &&
             (_c < 0x7f) );
}

/*
iscntrl
  As C's iscntrl.
*/
int
iscntrl(
    int _c
)
{
    return ( ( (_c >= 0) &&
               (_c < 0x20) ) ||
             (_c == 0x7f) );
}

/*
isblank
  As C's isblank.
*/
int
isblank(
    int _c
)
{
    return ( (_c == ' ') ||
             (_c == '\t') );
}

/*
toupper
  As C's toupper.
*/
int
toupper(
    int _c
)
{
    return islower(_c) ? (_c - 'a' + 'A') : _c;
}

/*
tolower
  As C's tolower.
*/
int
tolower(
    int _c
)
{
    return isupper(_c) ? (_c - 'A' + 'a') : _c;
}

/*
isxdigit
  As C's isxdigit.
*/
int
isxdigit(
    int _c
)
{
    return ( (isdigit(_c))    ||
             ( (_c >= 'a') &&
               (_c <= 'f') )  ||
             ( (_c >= 'A') &&
               (_c <= 'F') ) );
}

/*
isspace
  As C's isspace.
*/
int
isspace(
    int _c
)
{
    return (_c == ' ')   ||
           (_c == '\t')  ||
           (_c == '\n')  ||
           (_c == '\v')  ||
           (_c == '\f')  ||
           (_c == '\r');
}

/*
ispunct
  As C's ispunct.
*/
int
ispunct(
    int _c
)
{
    return ( (isprint(_c))   &&
             (!isalnum(_c))  &&
             (_c != ' ') );
}
