/*******************************************************************************
* djinterp [jit]                                                           jit.h
*
* djinterp portable JIT core (executable-memory + code buffer):
*   The architecture-independent half of the djinterp JIT. It turns the
* compile-time answers from env/jit/env_jit.h into runtime machinery: a code
* buffer backed by W^X-toggleable executable memory, primitive byte/word emit
* operations, a finalize step that flips the pages to read-execute (and flushes
* the instruction cache where the target needs it), plus a few diagnostics.
*
*   The per-architecture instruction encoders (jit_x64.h / jit_x86.h) build on
* this: they emit their opcode bytes into a dj_jit_buffer through the primitives
* declared here. This header holds nothing architecture-specific.
*
*   Backend: d_jit_buffer_init obtains memory via the backend env_jit selected
* (POSIX mmap+mprotect, Windows VirtualAlloc+VirtualProtect, or Apple MAP_JIT);
* callers never name a backend. If D_ENV_JIT_CAN_ALLOCATE_EXEC is 0, init fails
* cleanly.
*   App Store note: the App Store forbids JIT to general apps on iOS, iPadOS,
* tvOS, watchOS and visionOS. Nothing here detects that; a build for those
* stores pre-defines D_ENV_JIT_PROHIBITED as 1, which turns init into a clean
* failure, as it does on any platform without executable memory.
*
*   Requires:  djinterp.h (qualifier kit + scalar types) and env/jit/env_jit.h
*              (backend, policy, and cache-coherency detection).
*
* HOW TO USE
* ----------
*   d_jit_buffer_init reserves the memory; the emitters, here and in the
* encoders, append to it; d_jit_buffer_finalize makes it executable and returns
* where it starts, for D_JIT_FUNC_PTR to cast to the function it holds;
* d_jit_buffer_release gives the memory back. A label (d_jit_label_init) names a
* branch target that d_jit_label_bind fixes, forward or back.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_JIT_LABEL_MAX_REFS, the forward references a label holds (16 by default).
* D_JIT_CLEAR_CACHE and D_JIT_FUNC_PTR may be pre-defined; env_jit.h's
* detection, D_ENV_JIT_PROHIBITED among it, decides whether init can succeed.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/jit/c/jit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INSTRUCTION-CACHE FLUSH
    -----------------------
2.  FUNCTION-POINTER CAST
    ---------------------
3.  CODE BUFFER + RUNTIME API
    -------------------------
4.  LABELS + BACK-PATCHING
    ----------------------
*/

#ifndef DJINTERP_C_JIT_H
#define DJINTERP_C_JIT_H 1

// std
#include <stddef.h>      // for size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "../env/env_jit.h"       // the backend, policy and cache flags
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t to uint64_t,
                                                   // RE_STD_HAS_INT64


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  INSTRUCTION-CACHE FLUSH
//==============================================================================
//   Relocated here from env_jit.h: the cache-flush OPERATION belongs with the
// code that emits, while env_jit.h keeps only the DETECTION flags it derives
// from (D_ENV_JIT_HAS_BUILTIN_CLEAR_CACHE / D_ENV_JIT_NEEDS_ICACHE_FLUSH).

// D_JIT_CLEAR_CACHE
//   macro: portable instruction-cache flush over the byte range [begin, end).
// Expands to the compiler builtin when available and to a harmless no-op
// otherwise (including on MSVC, where the Windows API call belongs at the
// point of use). d_jit_buffer_finalize calls it for you; it is exposed for
// callers that manage their own executable memory.
#ifndef D_JIT_CLEAR_CACHE
    #if D_ENV_JIT_HAS_BUILTIN_CLEAR_CACHE
        #define D_JIT_CLEAR_CACHE(begin, end)                                \
            __builtin___clear_cache((char*)(begin), (char*)(end))
    #else
        #define D_JIT_CLEAR_CACHE(begin, end)                                \
            ( (void)(begin), (void)(end) )
    #endif
#endif  // D_JIT_CLEAR_CACHE


//==============================================================================
// 2.  FUNCTION-POINTER CAST
//==============================================================================
// D_JIT_FUNC_PTR
//   macro: cast a finalized code pointer to a function-pointer type. ISO C
// only conditionally supports object/function pointer casts; POSIX requires
// them (dlsym depends on it), so the one necessary cast is isolated here
// rather than sprinkled through calling code.
#ifndef D_JIT_FUNC_PTR
    #define D_JIT_FUNC_PTR(fn_type, code_ptr)  ((fn_type)(code_ptr))
#endif  // D_JIT_FUNC_PTR


//==============================================================================
// 3.  CODE BUFFER + RUNTIME API
//==============================================================================

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// dj_jit_buffer
//   type: a growable region of executable-capable memory plus a write cursor.
//   fields:
//     code      - base of the mapping; writable until finalize, then RX.
//     size      - bytes emitted so far (the write cursor).
//     capacity  - bytes reserved (rounded up to a page by init).
//     finalized - 0 while writable, 1 after d_jit_buffer_finalize.
typedef struct dj_jit_buffer
{
    unsigned char* code;
    size_t         size;
    size_t         capacity;
    int            finalized;
} dj_jit_buffer;

/**
 * @brief Reserves at least _capacity bytes of writable, executable-capable
 *        memory (page-rounded) and initialises _buf to an empty, non-finalized
 *        buffer.
 *
 * @param[out] _buf       the buffer to set up.
 * @param[in]  _capacity  the bytes wanted, rounded up to a page.
 * @return 0 on success, or -1 on failure (allocation refused, or the platform
 *         cannot allocate executable memory - see D_ENV_JIT_CAN_ALLOCATE_EXEC,
 *         and for App Store targets, D_ENV_JIT_PROHIBITED).
 */
D_NODISCARD
int
d_jit_buffer_init(
    dj_jit_buffer* _buf,
    size_t         _capacity
);

/**
 * @brief Appends _n raw bytes to _buf, advancing the cursor.
 *
 * @note Checked against capacity; fails if the buffer is finalized.
 *
 * @param[in,out] _buf    the buffer to append to.
 * @param[in]     _bytes  the bytes to append.
 * @param[in]     _n      how many bytes.
 * @return 0 on success, or -1 on overflow or if already finalized.
 */
D_NODISCARD
int
d_jit_emit(
    dj_jit_buffer* _buf,
    const void*    _bytes,
    size_t         _n
);

/**
 * @brief Appends a single byte.
 *
 * @param[in,out] _buf  the buffer to append to.
 * @param[in]     _b    the byte.
 * @return 0 on success, or -1 if the buffer is unmapped, finalized or full, as
 *         d_jit_emit.
 */
D_NODISCARD
int
d_jit_emit_u8(
    dj_jit_buffer* _buf,
    uint8_t        _b
);

/**
 * @brief Appends a 16-bit value little-endian (x86 byte order).
 *
 * @param[in,out] _buf  the buffer to append to.
 * @param[in]     _v    the value.
 * @return 0 on success, or -1 if the buffer is unmapped, finalized or full, as
 *         d_jit_emit.
 */
D_NODISCARD
int
d_jit_emit_u16(
    dj_jit_buffer* _buf,
    uint16_t       _v
);

/**
 * @brief Appends a 32-bit value little-endian (disp32 / imm32).
 *
 * @param[in,out] _buf  the buffer to append to.
 * @param[in]     _v    the value.
 * @return 0 on success, or -1 if the buffer is unmapped, finalized or full, as
 *         d_jit_emit.
 */
D_NODISCARD
int
d_jit_emit_u32(
    dj_jit_buffer* _buf,
    uint32_t       _v
);

/**
 * @brief Appends a 64-bit value little-endian (imm64 for movabs).
 *
 * @param[in,out] _buf  the buffer to append to.
 * @param[in]     _v    the value.
 * @return 0 on success, or -1 if the buffer is unmapped, finalized or full, as
 *         d_jit_emit.
 */
D_NODISCARD
int
d_jit_emit_u64(
    dj_jit_buffer* _buf,
    uint64_t       _v
);

/**
 * @brief Flips the buffer's pages from read-write to read-execute, flushes the
 *        instruction cache over the emitted range, and marks it finalized.
 *
 * @note After this the code may be called (cast it with D_JIT_FUNC_PTR); no
 *       further emit is permitted.
 *
 * @param[in,out] _buf  the buffer to make executable.
 * @return a pointer to the executable code (== _buf->code) on success, or NULL
 *         if protection failed.
 */
D_NODISCARD
void*
d_jit_buffer_finalize(
    dj_jit_buffer* _buf
);

/**
 * @brief Releases the buffer's memory (munmap / VirtualFree) and zeroes its
 *        fields.
 *
 * @note Safe on a zeroed or already-released buffer.
 *
 * @param[in,out] _buf  the buffer to release.
 */
void
d_jit_buffer_release(
    dj_jit_buffer* _buf
);

/**
 * @brief Returns the name of the executable-memory backend in use (relocated
 *        from env_jit.h).
 *
 * @return a static string such as "mmap" or "VirtualAlloc".
 */
const char*
d_jit_backend_name(void);

/**
 * @brief Prints the detected JIT environment (backend, availability, W^X
 *        policy, cache behaviour, encoder) to stdout.
 *
 * @note Diagnostics / build check.
 */
void
d_jit_print_info(void);

D_EXTERN_C_END


//==============================================================================
// 4.  LABELS + BACK-PATCHING
//==============================================================================
//   Relative branches need a displacement that often is not known when the
// branch is emitted (a forward jump targets code that comes later). A label is
// a branch target: emit jumps to it at any time, bind it once its position is
// reached, and the forward references are patched automatically. Backward
// references (label already bound) are patched immediately. This machinery is
// architecture-neutral - each encoder emits its own opcode plus a zero
// displacement placeholder, then records the placeholder with
// d_jit_label_reference.

// D_JIT_LABEL_MAX_REFS
//   constant: the most forward (not-yet-bound) references one label may hold
// before it is bound. Backward references resolve immediately and never count
// against this. Pre-definable.
#ifndef D_JIT_LABEL_MAX_REFS
    #define D_JIT_LABEL_MAX_REFS 16
#endif  // D_JIT_LABEL_MAX_REFS

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// dj_jit_reloc_fn
//   type: patches one branch reference. Given the buffer, the byte offset _at
// recorded for the reference, and the resolved _target offset, it writes the
// correct displacement into the already-emitted code. Each architecture
// supplies its own (rel8 / rel32 byte fields for x86, the scaled branch
// immediates packed into the instruction word for ARM), which is what keeps
// this label facility architecture-neutral.
//   returns: 0 on success; -1 if the displacement is out of range/misaligned.
typedef int (*dj_jit_reloc_fn)(dj_jit_buffer* _buf, size_t _at, size_t _target);

// dj_jit_label
//   type: a branch target and its pending forward references.
//   fields:
//     bound   - 1 once the target offset is fixed by d_jit_label_bind.
//     offset  - the target byte offset in the buffer (valid once bound).
//     ref_at  - byte offset recorded for each pending reference.
//     ref_fn  - the relocation that patches each pending reference.
//     n_refs  - number of pending forward references.
typedef struct dj_jit_label
{
    int            bound;
    size_t         offset;
    size_t         ref_at[D_JIT_LABEL_MAX_REFS];
    dj_jit_reloc_fn ref_fn[D_JIT_LABEL_MAX_REFS];
    unsigned       n_refs;
} dj_jit_label;

/**
 * @brief Initialises _label to unbound with no references.
 *
 * @param[out] _label  the label to set up.
 */
void
d_jit_label_init(
    dj_jit_label* _label
);

/**
 * @brief Overwrites _size bytes (1, 2, or 4) already emitted at offset _at with
 *        _value, little-endian.
 *
 * @note Used to back-patch displacements and immediates before finalize.
 *
 * @param[in,out] _buf    the buffer to patch.
 * @param[in]     _at     the byte offset in the buffer.
 * @param[in]     _value  the value to write.
 * @param[in]     _size   how many bytes to write: 1, 2 or 4.
 * @return 0 on success, or -1 if the range is out of bounds, _size is invalid,
 *         or the buffer is finalized.
 */
D_NODISCARD
int
d_jit_buffer_patch(
    dj_jit_buffer* _buf,
    size_t         _at,
    uint32_t       _value,
    unsigned       _size
);

/**
 * @brief Reads the 4 little-endian bytes already emitted at _at into *_out -
 *        for read-modify-write patching of a fixed-width instruction word.
 *
 * @param[in]  _buf  the buffer to read.
 * @param[in]  _at   the byte offset in the buffer.
 * @param[out] _out  receives the word.
 * @return 0 on success, or -1 if the range is out of bounds.
 */
D_NODISCARD
int
d_jit_buffer_read_u32(
    dj_jit_buffer* _buf,
    size_t         _at,
    uint32_t*      _out
);

/**
 * @brief Fixes _label's target to the current cursor and applies each pending
 *        forward reference through its recorded relocation.
 *
 * @note Call once per label.
 *
 * @param[in,out] _buf    the buffer that holds the branches.
 * @param[in,out] _label  the label.
 * @return 0 on success, or -1 if a relocation reports an out-of-range or
 *         misaligned displacement.
 */
D_NODISCARD
int
d_jit_label_bind(
    dj_jit_buffer* _buf,
    dj_jit_label*  _label
);

/**
 * @brief Registers a reference to _label at byte offset _at, patched by the
 *        relocation _reloc.
 *
 * @note Emit the branch (opcode plus a zero displacement placeholder) first,
 *       then call this with the recorded offset.
 * @note If the label is already bound _reloc is applied now; otherwise it is
 *       recorded and applied by d_jit_label_bind.
 *
 * @param[in,out] _buf    the buffer that holds the branches.
 * @param[in,out] _label  the label.
 * @param[in]     _at     the byte offset in the buffer.
 * @param[in]     _reloc  the relocation that patches the reference.
 * @return 0 on success, or -1 on a relocation error or if the table is full.
 */
D_NODISCARD
int
d_jit_label_reference(
    dj_jit_buffer*  _buf,
    dj_jit_label*   _label,
    size_t          _at,
    dj_jit_reloc_fn _reloc
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_H
