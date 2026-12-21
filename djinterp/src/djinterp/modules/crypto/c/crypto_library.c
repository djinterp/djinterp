/*******************************************************************************
* djinterp [crypto]                                             crypto_library.c
*
*   The system tools' table, and the way their libraries are opened
* (crypto_internal.h, 2.1 and 2.2). The table lists every tool the module
* knows, those of the operating system first, with whether this build
* includes each, so that a report can say why one is missing.
*   On POSIX systems a library is opened with dlopen(RTLD_NOW | RTLD_LOCAL),
* so its symbols are bound at once and stay out of the program's namespace.
* On Windows LoadLibraryExW is told where to look: for a bare name the
* program's own directory and System32, for a path its own directory and
* System32, and never the PATH or the working directory, where a planted DLL
* would be found first.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_library.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset, strchr
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/env/env_crypto.h"  // D_ENV_CRYPTO_*

#if (D_ENV_CRYPTO_LOADER == D_ENV_CRYPTO_LOADER_DLOPEN)
    // posix
    #include <dlfcn.h>  // dlopen, dlsym, dlclose
#elif (D_ENV_CRYPTO_LOADER == D_ENV_CRYPTO_LOADER_WINDOWS)
    // windows
    #include <windows.h>  // LoadLibraryExW, GetProcAddress, FreeLibrary,
                          // MultiByteToWideChar
#endif


D_STATIC_ASSERT(sizeof(void (*)(void)) == sizeof(void*),
                "a function's address fits an object pointer's storage");

/*
D_INTERNAL_CRYPTO_TOOLS
  Every tool, the operating system's own first; a tool the build leaves out
is listed with compiled 0.
*/
static const struct dj_crypto_internal_tool D_INTERNAL_CRYPTO_TOOLS[] =
{
    { "cng",
      D_ENV_CRYPTO_HAS_CNG,
      d_crypto_internal_cng_open,
      d_crypto_internal_cng_close },
    { "commoncrypto",
      D_ENV_CRYPTO_HAS_COMMONCRYPTO,
      d_crypto_internal_commoncrypto_open,
      d_crypto_internal_commoncrypto_close },
    { "openssl",
      D_ENV_CRYPTO_HAS_OPENSSL,
      d_crypto_internal_openssl_open,
      d_crypto_internal_openssl_close },
    { "libsodium",
      D_ENV_CRYPTO_HAS_SODIUM,
      d_crypto_internal_sodium_open,
      d_crypto_internal_sodium_close }
};

/*
d_crypto_internal_tools
  The table and its length.
*/
const struct dj_crypto_internal_tool*
d_crypto_internal_tools(
    size_t* _count
)
{
    if (_count)
    {
        *_count = sizeof(D_INTERNAL_CRYPTO_TOOLS) /
                  sizeof(D_INTERNAL_CRYPTO_TOOLS[0]);
    }

    return D_INTERNAL_CRYPTO_TOOLS;
}

#if (D_ENV_CRYPTO_LOADER == D_ENV_CRYPTO_LOADER_DLOPEN)

/*
d_crypto_internal_library_open
  Each name in turn, with dlopen.
*/
int
d_crypto_internal_library_open(
    const char* const* _names,
    size_t             _count,
    void**             _handle
)
{
    size_t i;

    if ( (!_names) ||
         (!_handle) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    *_handle = NULL;

    for (i = 0; i < _count; ++i)
    {
        void* handle = dlopen(_names[i], RTLD_NOW | RTLD_LOCAL);

        if (handle)
        {
            *_handle = handle;

            return D_CRYPTO_STATUS_OK;
        }
    }

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

/*
d_crypto_internal_library_symbol
  dlsym's address, copied into the function pointer's storage.
*/
int
d_crypto_internal_library_symbol(
    void*       _handle,
    const char* _name,
    void*       _function,
    size_t      _size
)
{
    if ( (!_function) ||
         (_size != sizeof(void*)) )
    {
        return 0;
    }

    memset(_function, 0, _size);

    if ( (!_handle) ||
         (!_name) )
    {
        return 0;
    }

    void* address = dlsym(_handle, _name);

    if (!address)
    {
        return 0;
    }

    memcpy(_function, &address, _size);

    return 1;
}

/*
d_crypto_internal_library_close
  dlclose.
*/
void
d_crypto_internal_library_close(
    void* _handle
)
{
    if (_handle)
    {
        (void)dlclose(_handle);
    }

    return;
}

#elif (D_ENV_CRYPTO_LOADER == D_ENV_CRYPTO_LOADER_WINDOWS)

/**
 * @brief Opens one library by its UTF-8 name, looking only where it should.
 *
 * @param[in] _name  the name, or a full path.
 * @return the module, or NULL.
 */
static HMODULE
d_internal_crypto_library_load(
    const char* _name
)
{
    wchar_t     wide[1024];
    const DWORD where = ( (strchr(_name, '\\') != NULL) ||
                          (strchr(_name, '/') != NULL) )
                            ? ( LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                                LOAD_LIBRARY_SEARCH_SYSTEM32 )
                            : ( LOAD_LIBRARY_SEARCH_APPLICATION_DIR |
                                LOAD_LIBRARY_SEARCH_SYSTEM32 );

    if (MultiByteToWideChar(CP_UTF8,
                            MB_ERR_INVALID_CHARS,
                            _name,
                            -1,
                            wide,
                            (int)(sizeof(wide) / sizeof(wide[0]))) == 0)
    {
        return NULL;
    }

    return LoadLibraryExW(wide, NULL, where);
}

/*
d_crypto_internal_library_open
  Each name in turn, with LoadLibraryExW.
*/
int
d_crypto_internal_library_open(
    const char* const* _names,
    size_t             _count,
    void**             _handle
)
{
    size_t i;

    if ( (!_names) ||
         (!_handle) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    *_handle = NULL;

    for (i = 0; i < _count; ++i)
    {
        HMODULE module = d_internal_crypto_library_load(_names[i]);

        if (module)
        {
            *_handle = (void*)module;

            return D_CRYPTO_STATUS_OK;
        }
    }

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

/*
d_crypto_internal_library_symbol
  GetProcAddress's address, copied into the function pointer's storage.
*/
int
d_crypto_internal_library_symbol(
    void*       _handle,
    const char* _name,
    void*       _function,
    size_t      _size
)
{
    if ( (!_function) ||
         (_size != sizeof(FARPROC)) )
    {
        return 0;
    }

    memset(_function, 0, _size);

    if ( (!_handle) ||
         (!_name) )
    {
        return 0;
    }

    FARPROC address = GetProcAddress((HMODULE)_handle, _name);

    if (!address)
    {
        return 0;
    }

    memcpy(_function, &address, _size);

    return 1;
}

/*
d_crypto_internal_library_close
  FreeLibrary.
*/
void
d_crypto_internal_library_close(
    void* _handle
)
{
    if (_handle)
    {
        (void)FreeLibrary((HMODULE)_handle);
    }

    return;
}

#else

/*
d_crypto_internal_library_open
  No library can be opened here.
*/
int
d_crypto_internal_library_open(
    const char* const* _names,
    size_t             _count,
    void**             _handle
)
{
    (void)_names;
    (void)_count;

    if (_handle)
    {
        *_handle = NULL;
    }

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

/*
d_crypto_internal_library_symbol
  Nothing to find.
*/
int
d_crypto_internal_library_symbol(
    void*       _handle,
    const char* _name,
    void*       _function,
    size_t      _size
)
{
    (void)_handle;
    (void)_name;

    if (_function)
    {
        memset(_function, 0, _size);
    }

    return 0;
}

/*
d_crypto_internal_library_close
  Nothing to close.
*/
void
d_crypto_internal_library_close(
    void* _handle
)
{
    (void)_handle;

    return;
}


#endif
