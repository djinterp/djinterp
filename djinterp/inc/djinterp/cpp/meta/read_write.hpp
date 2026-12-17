/*******************************************************************************
* djinterp [meta]                                                 read_write.hpp
*
* The read_write access-capability tag: observe and modify.
*   A read_write handle grants both observation and modification. It is the top
* of the small access lattice
*               read_write          (read + write)
*               /        \
*       read_only       write_only  (read only)  (write only)
*   whose three named corners parameterise the container access wrappers. An
* access capability is an overlay: it constrains what a holder may do through a
* given handle, and is orthogonal to a container's intrinsic mutability grade
* (mutable_container_traits.hpp) - the grade says what the underlying type can
* do, the capability says what this handle is permitted to do.
*   Each tag is self-describing through two constexpr bits, `can_read` and
* `can_write`; consumers (the wrappers) read those directly rather than through
* a predicate, so the tag carries no dependency beyond the core.
*   Portability. C++11 baseline.
*
* HOW TO USE
* ----------
*   Include it and parameterise a container access wrapper with read_write; read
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
* path:      /inc/djinterp/cpp/meta/read_write.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_META_READ_WRITE_HPP
#define DJINTERP_META_READ_WRITE_HPP 1

// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// DReadWrite
//   tag: the access capability granting observation AND modification.
struct DReadWrite
{
    static D_CONSTEXPR_VAR bool can_read  = true;
    static D_CONSTEXPR_VAR bool can_write = true;

    // name
    //   function: the capability's stable spelling (a function, not a data
    // member, so taking the name never requires an out-of-line definition).
    static
    D_CONSTEXPR
    const char* name() D_NOEXCEPT
    {
        return "read_write";
    }
};

// old name, until 0.9.0-rc.1
typedef DReadWrite read_write;

NS_END  // djinterp

#endif  // DJINTERP_META_READ_WRITE_HPP
