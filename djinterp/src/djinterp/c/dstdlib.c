/*******************************************************************************
* djinterp [core]                                                      dstdlib.c
*
* Definitions for the declarations in `dstdlib.h`.
*   Under the Microsoft runtime (cl and clang-cl), which refuses getenv under
* /sdl, a variable is read with getenv_s and _dupenv_s; on Windows, MinGW
* included, it is set and removed with _putenv_s, so that getenv reads what
* was set; elsewhere getenv, setenv and unsetenv, which POSIX declares to a
* build that asks for them (_XOPEN_SOURCE=700, as the tree's strict builds
* define on Linux). Each platform's calls stand in a static helper of their
* own, chosen once, so that no public function's body is split by the
* platform.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/dstdlib.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.26
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../inc/djinterp/c/dstdlib.h"  // corresponding header
// std
#include <errno.h>   // errno, ERANGE
#include <stdlib.h>  // getenv(_s), _dupenv_s, setenv, unsetenv, _putenv_s,
                     // malloc, free
#include <string.h>  // memcpy, strchr, strlen
// djinterp
#include "../../../inc/djinterp/env/c/env_errno.h"  // EINVAL, ENOENT, ENOMEM


/**
 * @brief Says whether a name can be a variable's.
 *
 * @param[in] _name  the name to test; may be `NULL`.
 * @return nonzero when `_name` is not `NULL`, not empty and holds no `'='`;
 *         0 otherwise.
 */
static
int
d_internal_env_name_ok(
    const char* _name
)
{
    return ( (_name != NULL)     &&
             (_name[0] != '\0')  &&
             (strchr(_name,
                     '=') == NULL) );
}

#if D_ENV_COMPILER_MSVC_FAMILY

/**
 * @brief Reads a variable into the caller's buffer, where its value fits.
 *
 * @param[in]  _name    the variable's name, already checked.
 * @param[out] _buffer  receives the value with its terminator, where it fits;
 *                      its first byte is set to `'\0'` when the second read
 *                      fails.
 * @param[in]  _size    the buffer's size in bytes.
 * @param[out] _length  receives the value's length without its terminator,
 *                      when the variable is set.
 * @return 0 when the variable is set; ENOENT when it is not; EINVAL when the
 *         runtime refuses the query; ERANGE when the value fit but could not
 *         be copied.
 *
 * getenv_s's first call, with no buffer, gives the size the value needs with
 * its terminator, 0 when it is not set; the second copies it only when it
 * fits.
 */
static
int
d_internal_env_read(
    const char* _name,
    char*       _buffer,
    size_t      _size,
    size_t*     _length
)
{
    size_t needed = 0u;

    // the first call asks only how long the value is
    if (getenv_s(&needed,
                 NULL,
                 0u,
                 _name) != 0)
    {
        return EINVAL;
    }

    // a size of 0 is a variable that is not set
    if (needed == 0u)
    {
        return ENOENT;
    }

    *_length = needed - 1u;

    // the second fills the buffer, where the value fits
    if ( (*_length < _size) &&
         (getenv_s(&needed,
                   _buffer,
                   _size,
                   _name) != 0) )
    {
        _buffer[0] = '\0';

        return ERANGE;
    }

    return 0;
}

/**
 * @brief Copies a variable's value into storage the caller frees.
 *
 * @param[in]  _name   the variable's name, already checked.
 * @param[out] _value  receives the copy, which the caller releases with
 *                     free(); left untouched on failure.
 * @return 0 on success; ENOENT when the variable is not set; ENOMEM when the
 *         copy could not be made; EINVAL when the runtime refuses the query.
 *
 * _dupenv_s's copy is free()'d as any other, so it is handed on as it is.
 */
static
int
d_internal_env_dup(
    const char* _name,
    char**      _value
)
{
    char*         copy   = NULL;
    size_t        size   = 0u;
    const errno_t result = _dupenv_s(&copy,
                                     &size,
                                     _name);

    // a copy refused, for room or for the query, frees what it may hold
    if (result != 0)
    {
        free(copy);

        return (result == ENOMEM) ? ENOMEM : EINVAL;
    }

    // no copy is a variable that is not set
    if (copy == NULL)
    {
        return ENOENT;
    }

    *_value = copy;

    return 0;
}

#else

/**
 * @brief Reads a variable into the caller's buffer, where its value fits.
 *
 * @param[in]  _name    the variable's name, already checked.
 * @param[out] _buffer  receives the value with its terminator, where it fits.
 * @param[in]  _size    the buffer's size in bytes.
 * @param[out] _length  receives the value's length without its terminator,
 *                      when the variable is set.
 * @return 0 when the variable is set; ENOENT when it is not.
 *
 * getenv's text is copied at once, before anything else can change the
 * environment it points into.
 */
static
int
d_internal_env_read(
    const char* _name,
    char*       _buffer,
    size_t      _size,
    size_t*     _length
)
{
    const char* const text = getenv(_name);

    // no text is a variable that is not set
    if (text == NULL)
    {
        return ENOENT;
    }

    *_length = strlen(text);

    // the value and its terminator are copied only where both fit
    if (*_length < _size)
    {
        memcpy(_buffer,
               text,
               *_length + 1u);
    }

    return 0;
}

/**
 * @brief Copies a variable's value into storage the caller frees.
 *
 * @param[in]  _name   the variable's name, already checked.
 * @param[out] _value  receives the copy, which the caller releases with
 *                     free(); left untouched on failure.
 * @return 0 on success; ENOENT when the variable is not set; ENOMEM when the
 *         copy could not be made.
 *
 * getenv's text is copied at once, with its terminator.
 */
static
int
d_internal_env_dup(
    const char* _name,
    char**      _value
)
{
    const char* const text = getenv(_name);

    // no text is a variable that is not set
    if (text == NULL)
    {
        return ENOENT;
    }

    const size_t size = strlen(text) + 1u;
    char* const  copy = (char*)malloc(size);

    // no room for the copy
    if (copy == NULL)
    {
        return ENOMEM;
    }

    memcpy(copy,
           text,
           size);
    *_value = copy;

    return 0;
}

#endif  // D_ENV_COMPILER_MSVC_FAMILY

#if defined(_WIN32)

/**
 * @brief Sets a variable to a value that is not empty.
 *
 * @param[in] _name   the variable's name, already checked.
 * @param[in] _value  its value, not `NULL` and not empty.
 * @return 0 on success; ENOMEM when the runtime refuses.
 *
 * _putenv_s, so that getenv reads what was set.
 */
static
int
d_internal_env_set(
    const char* _name,
    const char* _value
)
{
    return (_putenv_s(_name,
                      _value) == 0) ? 0 : ENOMEM;
}

/**
 * @brief Removes a variable.
 *
 * @param[in] _name  the variable's name, already checked.
 * @return 0 on success, the variable set or not; ENOMEM when the runtime
 *         refuses.
 *
 * _putenv_s with a value of "" removes the variable on Windows.
 */
static
int
d_internal_env_unset(
    const char* _name
)
{
    return (_putenv_s(_name,
                      "") == 0) ? 0 : ENOMEM;
}

#else

/**
 * @brief Sets a variable to a value that is not empty.
 *
 * @param[in] _name   the variable's name, already checked.
 * @param[in] _value  its value, not `NULL` and not empty.
 * @return 0 on success; EINVAL when the system refuses the name; ENOMEM for
 *         any other refusal.
 *
 * setenv, overwriting a value already set.
 */
static
int
d_internal_env_set(
    const char* _name,
    const char* _value
)
{
    // set, overwriting
    if (setenv(_name,
               _value,
               1) == 0)
    {
        return 0;
    }

    return (errno == EINVAL) ? EINVAL : ENOMEM;
}

/**
 * @brief Removes a variable.
 *
 * @param[in] _name  the variable's name, already checked.
 * @return 0 on success, the variable set or not; EINVAL when the system
 *         refuses the name; ENOMEM for any other refusal.
 *
 * unsetenv, which does not fail for a variable that is not set.
 */
static
int
d_internal_env_unset(
    const char* _name
)
{
    // removed, or never set
    if (unsetenv(_name) == 0)
    {
        return 0;
    }

    return (errno == EINVAL) ? EINVAL : ENOMEM;
}

#endif  // _WIN32


//==============================================================================
// 1.  THE ENVIRONMENT
//==============================================================================

// 1.1    Reading a variable
//------------------------------------------------------------------------------

/*
d_getenv_copy
  Clears the caller's outputs first, so that every failure leaves them empty,
then hands the read to the platform's helper; a value that is set but longer
than the buffer is ERANGE with its length reported.
*/
int
d_getenv_copy(
    const char* _name,
    char*       _buffer,
    size_t      _size,
    size_t*     _length
)
{
    // no length is reported until the value is read
    if (_length != NULL)
    {
        *_length = 0u;
    }

    // a name the environment cannot hold, or a size with no buffer
    if ( (!d_internal_env_name_ok(_name)) ||
         ( (_buffer == NULL) &&
           (_size != 0u) ) )
    {
        return EINVAL;
    }

    // a buffer reads empty until the value is copied into it
    if (_size != 0u)
    {
        _buffer[0] = '\0';
    }

    size_t    length = 0u;
    const int status = d_internal_env_read(_name,
                                           _buffer,
                                           _size,
                                           &length);

    // not set, or refused by the runtime
    if (status != 0)
    {
        return status;
    }

    // the length is reported whether or not the value fit
    if (_length != NULL)
    {
        *_length = length;
    }

    return (length < _size) ? 0 : ERANGE;
}

/*
d_getenv_dup
  Clears the caller's pointer first, so that every failure leaves it NULL,
then hands the copy to the platform's helper.
*/
int
d_getenv_dup(
    const char* _name,
    char**      _value
)
{
    // no copy is handed back until one is made
    if (_value != NULL)
    {
        *_value = NULL;
    }

    // a name the environment cannot hold, or nowhere to put the copy
    if ( (!d_internal_env_name_ok(_name)) ||
         (_value == NULL) )
    {
        return EINVAL;
    }

    return d_internal_env_dup(_name,
                              _value);
}

// 1.2    Setting and removing a variable
//------------------------------------------------------------------------------

/*
d_setenv
  A value of "" removes the variable, as _putenv_s must on Windows, so that a
program reads the same environment on every platform; any other value is set
by the platform's helper.
*/
int
d_setenv(
    const char* _name,
    const char* _value
)
{
    // a name the environment cannot hold, or no value
    if ( (!d_internal_env_name_ok(_name)) ||
         (_value == NULL) )
    {
        return EINVAL;
    }

    // an empty value removes the variable
    if (_value[0] == '\0')
    {
        return d_unsetenv(_name);
    }

    return d_internal_env_set(_name,
                              _value);
}

/*
d_unsetenv
  The platform's helper removes the variable; neither platform fails for a
variable that is not set.
*/
int
d_unsetenv(
    const char* _name
)
{
    // a name the environment cannot hold
    if (!d_internal_env_name_ok(_name))
    {
        return EINVAL;
    }

    return d_internal_env_unset(_name);
}
