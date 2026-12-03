/*******************************************************************************
* djinterp [c][wasm]                                                     ctype.c
*
* ASCII character classes, as the C locale has them.
*
*
* path:      /src/djinterp/modules/wasm/c/libc/ctype.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#include <ctype.h>  // corresponding header


int isdigit(int _c)  { return (_c >= '0') && (_c <= '9'); }
int isupper(int _c)  { return (_c >= 'A') && (_c <= 'Z'); }
int islower(int _c)  { return (_c >= 'a') && (_c <= 'z'); }
int isalpha(int _c)  { return isupper(_c) || islower(_c); }
int isalnum(int _c)  { return isalpha(_c) || isdigit(_c); }
int isprint(int _c)  { return (_c >= 0x20) && (_c < 0x7f); }
int isgraph(int _c)  { return (_c > 0x20) && (_c < 0x7f); }
int iscntrl(int _c)  { return ((_c >= 0) && (_c < 0x20)) || (_c == 0x7f); }
int isblank(int _c)  { return (_c == ' ') || (_c == '\t'); }
int toupper(int _c)  { return islower(_c) ? (_c - 'a' + 'A') : _c; }
int tolower(int _c)  { return isupper(_c) ? (_c - 'A' + 'a') : _c; }

int
isxdigit(int _c)
{
    return isdigit(_c)                   ||
           ( (_c >= 'a') && (_c <= 'f') ) ||
           ( (_c >= 'A') && (_c <= 'F') );
}

int
isspace(int _c)
{
    return (_c == ' ')  ||
           (_c == '\t') ||
           (_c == '\n') ||
           (_c == '\v') ||
           (_c == '\f') ||
           (_c == '\r');
}

int
ispunct(int _c)
{
    return isprint(_c) && !isalnum(_c) && (_c != ' ');
}
