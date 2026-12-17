/*******************************************************************************
* djinterp [meta]                                                 write_only.hpp
*
* The write_only access-capability tag: append, never read back.
*   A write_only handle grants modification but not observation of element
* values - a sink. It is the corner of the access lattice (see read_write.hpp)
* opposite read_only.
*   The intended write_only contract is append-only: a holder may push data in
* (push_back / insert-at-end / emplace / clear) but may not read element values
* back out, and may not perform the position-dependent edits (random insert,
* erase) that would require observing the contents first. Container metadata
* that reveals no element value - size(), empty() - remains observable; reading
* an element does not. This contract is realised by the write_only_container
* wrapper, which holds its container privately and forwards only the append
* surface plus that value-free metadata.
*   An access capability is an overlay, orthogonal to the intrinsic mutability
* grade (mutable_container_traits.hpp): write_only is not a grade - the
* underlying container is whatever it is - it is a restriction on the handle.
*   The tag is self-describing through `can_read` / `can_write`.
*   Portability. C++11 baseline.
*
* HOW TO USE
* ----------
*   Include it and parameterise a container access wrapper with write_only; read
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
* path:      /inc/djinterp/cpp/meta/write_only.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_META_WRITE_ONLY_HPP
#define DJINTERP_META_WRITE_ONLY_HPP 1

// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// DWriteOnly
//   tag: the access capability granting modification only (an append-only
// sink).
struct DWriteOnly
{
    static D_CONSTEXPR_VAR bool can_read  = false;
    static D_CONSTEXPR_VAR bool can_write = true;

    // name
    //   function: the capability's stable spelling.
    static
    D_CONSTEXPR
    const char* name() D_NOEXCEPT
    {
        return "write_only";
    }
};

// old name, until 0.9.0-rc.1
typedef DWriteOnly write_only;

NS_END  // djinterp

#endif  // DJINTERP_META_WRITE_ONLY_HPP
