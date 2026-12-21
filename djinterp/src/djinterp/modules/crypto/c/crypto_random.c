/*******************************************************************************
* djinterp [crypto]                                              crypto_random.c
*
*   The operating system's random bytes (crypto_internal.h, 3.1): one
* implementation for each source env_crypto.h can choose, selected at the
* function level. Each reads until the buffer is full, retries a call a
* signal interrupted, and reports any other failure rather than return
* fewer bytes than asked for.
*   The device is opened as a character device and checked to be one, so
* that a file planted at /dev/urandom (in a chroot, say) is refused. On
* Linux, getrandom blocks until the kernel's pool is first seeded, as key
* generation needs; a kernel without it is served from the device.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_random.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <errno.h>   // errno, EINTR, ENOSYS
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/env/env_crypto.h"  // D_ENV_CRYPTO_RANDOM

#if defined(_WIN32)
    // windows
    #include <windows.h>  // ULONG, NTSTATUS
    #include <bcrypt.h>   // BCryptGenRandom
#elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_ARC4RANDOM)
    // posix
    #include <stdlib.h>  // arc4random_buf
#elif (D_ENV_CRYPTO_RANDOM != D_ENV_CRYPTO_RANDOM_NONE)
    // posix
    #include <fcntl.h>     // open, O_RDONLY, O_CLOEXEC
    #include <sys/stat.h>  // fstat, S_ISCHR
    #include <unistd.h>    // read, close
    #if (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_GETRANDOM)
        #include <sys/random.h>  // getrandom
    #endif
    #if (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_RESOLVED)
        #include <dlfcn.h>   // dlopen, dlsym
        #include <string.h>  // memcpy
    #endif
#endif

#if defined(_WIN32)


/*
d_crypto_internal_os_random
  BCryptGenRandom with the system's preferred generator, a ULONG's worth at
a time.
*/
int
d_crypto_internal_os_random(
    unsigned char* _out,
    size_t         _size
)
{
    size_t done = 0;

    while (done < _size)
    {
        const size_t   left  = _size - done;
        const ULONG    take  = (left > 0x7FFFFFFFu) ? 0x7FFFFFFFu
                                                    : (ULONG)left;
        const NTSTATUS status =
            BCryptGenRandom(NULL, _out + done, take,
                            BCRYPT_USE_SYSTEM_PREFERRED_RNG);

        if (!BCRYPT_SUCCESS(status))
        {
            return D_CRYPTO_STATUS_SYSTEM;
        }

        done += (size_t)take;
    }

    return D_CRYPTO_STATUS_OK;
}

#else

#if ( (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_GETRANDOM)  ||               \
      (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_RESOLVED)   ||               \
      (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_DEVICE) )

/**
 * @brief Fills a buffer from /dev/urandom.
 *
 * @param[out] _out   the buffer.
 * @param[in]  _size  its size.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_SYSTEM where the device
 *         cannot be opened, is not a character device, or fails to read.
 */
static int
d_internal_random_device(
    unsigned char* _out,
    size_t         _size
)
{
    int fd = -1;

    // open, retrying a signal
    do
    {
        fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    }
    while ( (fd < 0) &&
            (errno == EINTR) );

    if (fd < 0)
    {
        return D_CRYPTO_STATUS_SYSTEM;
    }

    struct stat info;

    // a device, not a file someone put there
    if ( (fstat(fd, &info) != 0) ||
         (!S_ISCHR(info.st_mode)) )
    {
        (void)close(fd);

        return D_CRYPTO_STATUS_SYSTEM;
    }

    size_t done = 0;

    while (done < _size)
    {
        const ssize_t got = read(fd, _out + done, _size - done);

        if (got < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            (void)close(fd);

            return D_CRYPTO_STATUS_SYSTEM;
        }

        // the device never ends; an end is a failure
        if (got == 0)
        {
            (void)close(fd);

            return D_CRYPTO_STATUS_SYSTEM;
        }

        done += (size_t)got;
    }

    (void)close(fd);

    return D_CRYPTO_STATUS_OK;
}

#endif

#if (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_GETRANDOM)

/*
d_crypto_internal_os_random
  getrandom(2) with no flags: it blocks only until the pool is first
seeded. A kernel that lacks it (ENOSYS) is served from the device.
*/
int
d_crypto_internal_os_random(
    unsigned char* _out,
    size_t         _size
)
{
    size_t done = 0;

    while (done < _size)
    {
        const ssize_t got = getrandom(_out + done, _size - done, 0);

        if (got < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            if (errno == ENOSYS)
            {
                return d_internal_random_device(_out + done, _size - done);
            }

            return D_CRYPTO_STATUS_SYSTEM;
        }

        done += (size_t)got;
    }

    return D_CRYPTO_STATUS_OK;
}

#elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_RESOLVED)

/**
 * @brief Fills a buffer with getentropy, 256 bytes at a time, its limit.
 *
 * @param[in]  _function  getentropy's address.
 * @param[out] _out       the buffer.
 * @param[in]  _size      its size.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_random_getentropy(
    int          (*_function)(void*, size_t),
    unsigned char* _out,
    size_t         _size
)
{
    size_t done = 0;

    while (done < _size)
    {
        const size_t take = ((_size - done) < 256u) ? (_size - done) : 256u;

        if (_function(_out + done, take) != 0)
        {
            return D_CRYPTO_STATUS_SYSTEM;
        }

        done += take;
    }

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_internal_os_random
  getentropy, then arc4random_buf, found in the program's own C library at
run time, so that no feature-test macro decides whether either is
declared; the device where neither is there.
*/
int
d_crypto_internal_os_random(
    unsigned char* _out,
    size_t         _size
)
{
    void* self = dlopen(NULL, RTLD_NOW);

    if (!self)
    {
        return d_internal_random_device(_out, _size);
    }

    int  (*entropy)(void*, size_t) = NULL;
    void (*arc4)(void*, size_t)    = NULL;
    void*  address                 = dlsym(self, "getentropy");
    int    status                  = D_CRYPTO_STATUS_OK;

    if (address)
    {
        memcpy(&entropy, &address, sizeof(entropy));
        status = d_internal_random_getentropy(entropy, _out, _size);
    }
    else
    {
        address = dlsym(self, "arc4random_buf");

        if (address)
        {
            memcpy(&arc4, &address, sizeof(arc4));
            arc4(_out, _size);
        }
        else
        {
            status = d_internal_random_device(_out, _size);
        }
    }

    (void)dlclose(self);

    return status;
}

#elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_DEVICE)

/*
d_crypto_internal_os_random
  The device alone.
*/
int
d_crypto_internal_os_random(
    unsigned char* _out,
    size_t         _size
)
{
    return d_internal_random_device(_out, _size);
}

#elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_ARC4RANDOM)

/*
d_crypto_internal_os_random
  arc4random_buf cannot fail.
*/
int
d_crypto_internal_os_random(
    unsigned char* _out,
    size_t         _size
)
{
    arc4random_buf(_out, _size);

    return D_CRYPTO_STATUS_OK;
}

#else

/*
d_crypto_internal_os_random
  No source: nothing to give.
*/
int
d_crypto_internal_os_random(
    unsigned char* _out,
    size_t         _size
)
{
    (void)_out;
    (void)_size;

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

#endif


#endif
