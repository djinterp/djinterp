/*******************************************************************************
* djinterp [jit]                                                           jit.c
*
* djinterp portable JIT core - implementation (jit.h).
*   Executable-memory lifecycle, the emit primitives, and diagnostics. The
* memory backend is chosen at compile time from env/jit/env_jit.h: this file
* carries a POSIX (mmap/mprotect) path, a Windows (VirtualAlloc/VirtualProtect)
* path, and an Apple MAP_JIT path, selected by D_ENV_JIT_BACKEND.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit.h"  // corresponding header

// std / platform - the backend headers for the selected memory API
#include <stdio.h>  // printf, for d_jit_print_info
#if (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_WIN32_VIRTUALALLOC)
    // windows
    #include <windows.h>  // VirtualAlloc, VirtualProtect, VirtualFree
#elif ( (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_POSIX_MMAP) ||               \
        (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_APPLE_MAP_JIT) )
    // posix
    #include <sys/mman.h>  // mmap, mprotect, munmap
    #include <unistd.h>    // sysconf, for the page size
    #if (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_APPLE_MAP_JIT)
        // apple - per-thread W^X toggle for MAP_JIT regions
        #include <pthread.h>                // pthread_jit_write_protect_np
        #include <libkern/OSCacheControl.h> // sys_icache_invalidate
    #endif
#endif


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief The OS's page, or allocation, granularity.
 *
 * @return the granularity in bytes, or 4096 as a safe fallback when no
 *         backend is compiled in.
 */
static
size_t
d_jit_internal_page_size(void)
{
#if (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_WIN32_VIRTUALALLOC)
    SYSTEM_INFO si;  // filled before it is read

    GetSystemInfo(&si);

    return (size_t)si.dwPageSize;
#elif ( (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_POSIX_MMAP) ||               \
        (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_APPLE_MAP_JIT) )
    long v = sysconf(_SC_PAGESIZE);

    return (v > 0) ? (size_t)v : (size_t)4096;
#else
    return (size_t)4096;
#endif
}

/**
 * @brief Rounds a size up to a whole number of pages.
 *
 * @param[in] _n     the size, in bytes; 0 counts as 1.
 * @param[in] _page  the page size, a power of two.
 * @return the smallest multiple of the page size that holds the size.
 */
static
size_t
d_jit_internal_round_up(
    size_t _n,
    size_t _page
)
{
    if (_n == 0)
    {
        _n = 1;
    }

    return (_n + _page - 1) & ~(_page - 1);
}


//==============================================================================
// 2.  CODE-BUFFER LIFECYCLE
//==============================================================================

/*
d_jit_buffer_init
  Rounds the capacity up to the page size and maps it with the backend env_jit.h
selected: VirtualAlloc read-write, mmap read-write, or on Apple mmap with
MAP_JIT and the thread's write window opened. With no backend the buffer stays
zeroed and the call fails.
*/
int
d_jit_buffer_init(
    dj_jit_buffer* _buf,
    size_t         _capacity
)
{
    if (_buf == NULL)
    {
        return -1;
    }

    _buf->code      = NULL;
    _buf->size      = 0;
    _buf->capacity  = 0;
    _buf->finalized = 0;

#if !D_ENV_JIT_CAN_ALLOCATE_EXEC
    // no executable memory: no backend, or JIT prohibited - which an App
    // Store build for iOS, iPadOS, tvOS, watchOS or visionOS declares with
    // D_ENV_JIT_PROHIBITED, the store forbidding JIT there
    (void)_capacity;

    return -1;
#else
    const size_t page = d_jit_internal_page_size();

    _capacity = d_jit_internal_round_up(_capacity,
                                        page);

#if (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_WIN32_VIRTUALALLOC)
    _buf->code = (unsigned char*)VirtualAlloc(NULL,
                                              _capacity,
                                              MEM_COMMIT | MEM_RESERVE,
                                              PAGE_READWRITE);
    if (_buf->code == NULL)
    {
        return -1;
    }

#elif (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_APPLE_MAP_JIT)
    _buf->code = (unsigned char*)mmap(NULL,
                                      _capacity,
                                      PROT_READ | PROT_WRITE | PROT_EXEC,
                                      MAP_PRIVATE | MAP_ANONYMOUS | MAP_JIT,
                                      -1,
                                      0);
    if (_buf->code == MAP_FAILED)
    {
        _buf->code = NULL;

        return -1;
    }

    // MAP_JIT regions start execute-protected; open the write window
    pthread_jit_write_protect_np(0);

#else  // D_ENV_JIT_BACKEND_POSIX_MMAP
    _buf->code = (unsigned char*)mmap(NULL,
                                      _capacity,
                                      PROT_READ | PROT_WRITE,
                                      MAP_PRIVATE | MAP_ANONYMOUS,
                                      -1,
                                      0);
    if (_buf->code == MAP_FAILED)
    {
        _buf->code = NULL;

        return -1;
    }
#endif

    _buf->capacity = _capacity;

    return 0;
#endif  // D_ENV_JIT_CAN_ALLOCATE_EXEC
}

/*
d_jit_emit
  Refuses a null, unmapped or finalized buffer and a run past the capacity
before it copies anything, so a failed call leaves the buffer as it was.
*/
int
d_jit_emit(
    dj_jit_buffer* _buf,
    const void*    _bytes,
    size_t         _n
)
{
    if ( (_buf == NULL)        ||
         (_buf->code == NULL)  ||
         (_buf->finalized) )
    {
        return -1;
    }

    if (_n > _buf->capacity - _buf->size)
    {
        return -1;
    }

    if (_n != 0)
    {
        const unsigned char* src = (const unsigned char*)_bytes;
        size_t i = 0;
        for (i = 0; i < _n; ++i)
        {
            _buf->code[_buf->size + i] = src[i];
        }
        _buf->size += _n;
    }

    return 0;
}

/*
d_jit_emit_u8
  As d_jit_emit(_buf, &_v, 1).
*/
int
d_jit_emit_u8(
    dj_jit_buffer* _buf,
    uint8_t        _v
)
{
    return d_jit_emit(_buf,
                      &_v,
                      1);
}

/*
d_jit_emit_u16
  Splits the value into its bytes, least significant first, and appends them in
one d_jit_emit.
*/
int
d_jit_emit_u16(
    dj_jit_buffer* _buf,
    uint16_t       _v
)
{
    unsigned char b[2];  // filled before it is read

    for (int i = 0; i < 2; ++i)
    {
        b[i] = (unsigned char)((_v >> (8 * i)) & 0xFF);
    }

    return d_jit_emit(_buf,
                      b,
                      2);
}

/*
d_jit_emit_u32
  Splits the value into its bytes, least significant first, and appends them in
one d_jit_emit.
*/
int
d_jit_emit_u32(
    dj_jit_buffer* _buf,
    uint32_t       _v
)
{
    unsigned char b[4];  // filled before it is read

    for (int i = 0; i < 4; ++i)
    {
        b[i] = (unsigned char)((_v >> (8 * i)) & 0xFF);
    }

    return d_jit_emit(_buf,
                      b,
                      4);
}

/*
d_jit_emit_u64
  Splits the value into its bytes, least significant first, and appends them in
one d_jit_emit.
*/
int
d_jit_emit_u64(
    dj_jit_buffer* _buf,
    uint64_t       _v
)
{
    unsigned char b[8];  // filled before it is read

    for (int i = 0; i < 8; ++i)
    {
        b[i] = (unsigned char)((_v >> (8 * i)) & 0xFF);
    }

    return d_jit_emit(_buf,
                      b,
                      8);
}

/*
d_jit_buffer_finalize
  Makes the pages executable - VirtualProtect or mprotect to read-execute, or on
Apple the thread's write protection turned back on and its instruction cache
invalidated - then flushes the instruction cache over what was emitted. A
finalized buffer's code is returned again; without a backend the call returns
NULL.
*/
void*
d_jit_buffer_finalize(
    dj_jit_buffer* _buf
)
{
    if ( (_buf == NULL) ||
         (_buf->code == NULL) )
    {
        return NULL;
    }

    if (_buf->finalized)
    {
        return _buf->code;
    }

#if (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_WIN32_VIRTUALALLOC)
    {
        DWORD old = 0;
        if (!VirtualProtect(_buf->code,
                            _buf->capacity,
                            PAGE_EXECUTE_READ,
                            &old))
        {
            return NULL;
        }
    }
#elif (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_APPLE_MAP_JIT)
    // close the write window, then make the new code visible to I-fetch
    pthread_jit_write_protect_np(1);
    sys_icache_invalidate(_buf->code,
                          _buf->size);
#elif (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_POSIX_MMAP)
    if (mprotect(_buf->code,
                 _buf->capacity,
                 PROT_READ | PROT_EXEC) != 0)
    {
        return NULL;
    }
#else
    return NULL;  // no backend compiled in
#endif

    D_JIT_CLEAR_CACHE(_buf->code,
                      _buf->code + _buf->size);
    _buf->finalized = 1;

    return _buf->code;
}

/*
d_jit_buffer_release
  Unmaps the memory with the call that mapped it, then zeroes the fields, so a
second release finds nothing to free.
*/
void
d_jit_buffer_release(
    dj_jit_buffer* _buf
)
{
    if ( (_buf == NULL) ||
         (_buf->code == NULL) )
    {
        return;
    }
#if (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_WIN32_VIRTUALALLOC)
    VirtualFree(_buf->code,
                0,
                MEM_RELEASE);
#elif ( (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_POSIX_MMAP) ||               \
        (D_ENV_JIT_BACKEND == D_ENV_JIT_BACKEND_APPLE_MAP_JIT) )
    munmap(_buf->code,
           _buf->capacity);
#endif

    _buf->code      = NULL;
    _buf->size      = 0;
    _buf->capacity  = 0;
    _buf->finalized = 0;

    return;
}


//==============================================================================
// 3.  DIAGNOSTICS
//==============================================================================

/*
d_jit_backend_name
  The name env_jit.h gives the backend it chose.
*/
const char*
d_jit_backend_name(void)
{
    return D_ENV_JIT_BACKEND_NAME;
}

/*
d_jit_print_info
  One printf a line: the backend's name, then each of env_jit.h's verdicts as
a number.
*/
void
d_jit_print_info(void)
{
    printf("djinterp JIT environment\n");
    printf("  backend            : %s\n",
           D_ENV_JIT_BACKEND_NAME);
    printf("  available          : %d\n",
           (int)D_ENV_JIT_AVAILABLE);
    printf("  can allocate exec  : %d\n",
           (int)D_ENV_JIT_CAN_ALLOCATE_EXEC);
    printf("  jit prohibited     : %d\n",
           (int)D_ENV_JIT_PROHIBITED);
    printf("  requires W^X       : %d\n",
           (int)D_ENV_JIT_REQUIRES_WX);
    printf("  needs icache flush : %d\n",
           (int)D_ENV_JIT_NEEDS_ICACHE_FLUSH);
    printf("  has encoder        : %d\n",
           (int)D_ENV_JIT_HAS_ENCODER);

    return;
}


//==============================================================================
// 4.  LABELS + BACK-PATCHING
//==============================================================================

/*
d_jit_label_init
  Unbound, offset 0, no references.
*/
void
d_jit_label_init(
    dj_jit_label* _label
)
{
    if (_label == NULL)
    {
        return;
    }

    _label->bound  = 0;
    _label->offset = 0;
    _label->n_refs = 0;

    return;
}

/*
d_jit_buffer_patch
  Checks the range against the bytes already emitted, not the capacity, and
writes the value least significant byte first.
*/
int
d_jit_buffer_patch(
    dj_jit_buffer* _buf,
    size_t         _at,
    uint32_t       _value,
    unsigned       _size
)
{
    unsigned i = 0;
    if ( (_buf == NULL)        ||
         (_buf->code == NULL)  ||
         (_buf->finalized) )
    {
        return -1;
    }

    if ( (_size != 1)  &&
         (_size != 2)  &&
         (_size != 4) )
    {
        return -1;
    }

    if ( (_at > _buf->size) ||
         (_size > _buf->size - _at) )
    {
        return -1;
    }

    for (i = 0; i < _size; ++i)
    {
        _buf->code[_at + i] = (unsigned char)((_value >> (8 * i)) & 0xFF);
    }

    return 0;
}

/*
d_jit_buffer_read_u32
  Assembles the word from its bytes, least significant first, so the host's byte
order does not matter.
*/
int
d_jit_buffer_read_u32(
    dj_jit_buffer* _buf,
    size_t         _at,
    uint32_t*      _out
)
{
    if ( (_buf == NULL)        ||
         (_buf->code == NULL)  ||
         (_out == NULL) )
    {
        return -1;
    }

    if ( (_at > _buf->size) ||
         (4 > _buf->size - _at) )
    {
        return -1;
    }

    *_out =  (uint32_t)_buf->code[_at]
          | ((uint32_t)_buf->code[_at + 1] << 8)
          | ((uint32_t)_buf->code[_at + 2] << 16)
          | ((uint32_t)_buf->code[_at + 3] << 24);

    return 0;
}

/*
d_jit_label_bind
  Records the cursor as the target, then applies each recorded reference's
relocation in turn; the first that fails stops it, and the label stays bound.
*/
int
d_jit_label_bind(
    dj_jit_buffer* _buf,
    dj_jit_label*  _label
)
{
    unsigned i = 0;
    if ( (_buf == NULL) ||
         (_label == NULL) )
    {
        return -1;
    }

    _label->offset = _buf->size;
    _label->bound  = 1;
    for (i = 0; i < _label->n_refs; ++i)
    {
        if (_label->ref_fn[i](_buf, _label->ref_at[i],
                              _label->offset) != 0)
        {
            return -1;
        }
    }
    _label->n_refs = 0;

    return 0;
}

/*
d_jit_label_reference
  A bound label is patched at once; an unbound one records the offset and the
relocation, up to D_JIT_LABEL_MAX_REFS of them.
*/
int
d_jit_label_reference(
    dj_jit_buffer*  _buf,
    dj_jit_label*   _label,
    size_t          _at,
    dj_jit_reloc_fn _reloc
)
{
    if ( (_buf == NULL)    ||
         (_label == NULL)  ||
         (_reloc == NULL) )
    {
        return -1;
    }

    if (_label->bound)
    {
        return _reloc(_buf,
                      _at,
                      _label->offset);
    }

    if (_label->n_refs >= D_JIT_LABEL_MAX_REFS)
    {
        return -1;
    }

    _label->ref_at[_label->n_refs] = _at;
    _label->ref_fn[_label->n_refs] = _reloc;
    _label->n_refs++;

    return 0;
}
