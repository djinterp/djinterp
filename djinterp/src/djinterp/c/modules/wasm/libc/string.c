/*******************************************************************************
* djinterp [c][wasm]                                                    string.c
*
* The <string.h> functions. memcpy, memmove and memset lower to
* bulk-memory instructions; the rest are loops over bytes.
*
*
* path:      /src/djinterp/c/modules/wasm/libc/string.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#include <string.h>  // corresponding header
#include <stddef.h>  // size_t, NULL


void*
memcpy(void* _dst, const void* _src, size_t _size)
{
    __builtin_memcpy(_dst, _src, _size);

    return _dst;
}

void*
memmove(void* _dst, const void* _src, size_t _size)
{
    __builtin_memmove(_dst, _src, _size);

    return _dst;
}

void*
memset(void* _dst, int _byte, size_t _size)
{
    __builtin_memset(_dst, _byte, _size);

    return _dst;
}

int
memcmp(const void* _a, const void* _b, size_t _size)
{
    const unsigned char* a = (const unsigned char*)_a;
    const unsigned char* b = (const unsigned char*)_b;

    for (size_t i = 0; i < _size; ++i)
    {
        if (a[i] != b[i])
        {
            return (int)a[i] - (int)b[i];
        }
    }

    return 0;
}

void*
memchr(const void* _block, int _byte, size_t _size)
{
    const unsigned char* p = (const unsigned char*)_block;

    for (size_t i = 0; i < _size; ++i)
    {
        if (p[i] == (unsigned char)_byte)
        {
            return (void*)(p + i);
        }
    }

    return NULL;
}

size_t
strlen(const char* _text)
{
    size_t n = 0;

    while (_text[n] != '\0')
    {
        ++n;
    }

    return n;
}

int
strcmp(const char* _a, const char* _b)
{
    while ( (*_a != '\0') &&
            (*_a == *_b) )
    {
        ++_a;
        ++_b;
    }

    return (int)(unsigned char)*_a - (int)(unsigned char)*_b;
}

int
strncmp(const char* _a, const char* _b, size_t _size)
{
    for (size_t i = 0; i < _size; ++i)
    {
        if ( (_a[i] != _b[i]) ||
             (_a[i] == '\0') )
        {
            return (int)(unsigned char)_a[i] - (int)(unsigned char)_b[i];
        }
    }

    return 0;
}

char*
strchr(const char* _text, int _c)
{
    for (;; ++_text)
    {
        if (*_text == (char)_c)
        {
            return (char*)_text;
        }

        if (*_text == '\0')
        {
            return NULL;
        }
    }
}

char*
strrchr(const char* _text, int _c)
{
    const char* found = NULL;

    for (;; ++_text)
    {
        if (*_text == (char)_c)
        {
            found = _text;
        }

        if (*_text == '\0')
        {
            return (char*)found;
        }
    }
}

char*
strstr(const char* _text, const char* _part)
{
    const size_t n = strlen(_part);

    for (; *_text != '\0'; ++_text)
    {
        if (strncmp(_text, _part, n) == 0)
        {
            return (char*)_text;
        }
    }

    return (n == 0) ? (char*)_text : NULL;
}

size_t
strspn(const char* _text, const char* _set)
{
    size_t n = 0;

    while ( (_text[n] != '\0') &&
            (strchr(_set, _text[n]) != NULL) )
    {
        ++n;
    }

    return n;
}

size_t
strcspn(const char* _text, const char* _set)
{
    size_t n = 0;

    while ( (_text[n] != '\0') &&
            (strchr(_set, _text[n]) == NULL) )
    {
        ++n;
    }

    return n;
}

char*
strcpy(char* _dst, const char* _src)
{
    memcpy(_dst, _src, strlen(_src) + 1u);

    return _dst;
}

char*
strncpy(char* _dst, const char* _src, size_t _size)
{
    size_t i = 0;

    for (; (i < _size) && (_src[i] != '\0'); ++i)
    {
        _dst[i] = _src[i];
    }

    for (; i < _size; ++i)
    {
        _dst[i] = '\0';
    }

    return _dst;
}

char*
strpbrk(const char* _text, const char* _set)
{
    _text += strcspn(_text, _set);

    return (*_text != '\0') ? (char*)_text : NULL;
}
