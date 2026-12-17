/*******************************************************************************
* djinterp [meta]                                                  read_only.hpp
*
* The read_only access-capability tag: observe, never modify.
*   A read_only handle grants observation but not modification. It is a corner
* of the access lattice headed by read_write (see read_write.hpp): read_only and
* write_only are the two incomparable single-capability handles below the full
* one.
*   An access capability is an overlay, orthogonal to a container's intrinsic
* mutability grade (mutable_container_traits.hpp): a read_only handle to a fully
* mutable container still forbids mutation through that handle, regardless of
* what the underlying type could do. The read_only_container wrapper enforces
* this by holding its container privately and forwarding only the const surface.
*   The tag is self-describing through `can_read` / `can_write`.
*   Portability. C++11 baseline.
*
* HOW TO USE
* ----------
*   Include it and parameterise a container access wrapper with read_only; read
* its can_read and can_write bits.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level.
*
*
* path:      /inc/djinterp/cpp/meta/read_only.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_META_READ_ONLY_HPP
#define DJINTERP_META_READ_ONLY_HPP 1

// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// DReadOnly
//   tag: the access capability granting observation only.
struct DReadOnly
{
    static D_CONSTEXPR_VAR bool can_read  = true;
    static D_CONSTEXPR_VAR bool can_write = false;

    // name
    //   function: the capability's stable spelling.
    static
    D_CONSTEXPR
    const char* name() D_NOEXCEPT
    {
        return "read_only";
    }
};

// old name, until 0.9.0-rc.1
typedef DReadOnly read_only;

NS_END  // djinterp

#endif  // DJINTERP_META_READ_ONLY_HPP
