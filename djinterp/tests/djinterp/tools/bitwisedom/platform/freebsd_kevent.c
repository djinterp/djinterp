/*******************************************************************************
* djinterp [tools]                                              freebsd_kevent.c
*
* The kevent example against sys/event.h: the filters, as the
* negative numbers they are, and the flags, compared with the
* platform's own at compile time. Built where the build targets
* FreeBSD.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/bitwisedom/platform/freebsd_kevent.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.10
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdint.h>  // uint16_t
// freebsd
#include <sys/types.h>  // what sys/event.h needs
#include <sys/event.h>  // EVFILT_READ, EV_ADD, ...
// bitwisedom
#include "freebsd_kevent.h"  // the example, as bitwisedom-gen wrote it


// D_INTERNAL_SAME
//   macro: ours is theirs, compared as the 16 unsigned bits both are.
#define D_INTERNAL_SAME(_ours, _theirs)                                        \
    _Static_assert((uint16_t)(_ours) == (uint16_t)(_theirs),                   \
                   #_ours " is " #_theirs)

// D_INTERNAL_SAME_SIGNED
//   macro: ours is theirs, compared as the signed numbers both are.
#define D_INTERNAL_SAME_SIGNED(_ours, _theirs)                                 \
    _Static_assert((long long)(_ours) == (long long)(_theirs),                 \
                   #_ours " is " #_theirs)

// the filters: negative shorts
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_READ, EVFILT_READ);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_WRITE, EVFILT_WRITE);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_AIO, EVFILT_AIO);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_VNODE, EVFILT_VNODE);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_PROC, EVFILT_PROC);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_SIGNAL, EVFILT_SIGNAL);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_TIMER, EVFILT_TIMER);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_PROCDESC, EVFILT_PROCDESC);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_FS, EVFILT_FS);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_LIO, EVFILT_LIO);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_USER, EVFILT_USER);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_SENDFILE, EVFILT_SENDFILE);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_EMPTY, EVFILT_EMPTY);

// FreeBSD 15's jail filters, and the count that includes them
#if defined(EVFILT_JAIL)
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_JAIL, EVFILT_JAIL);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_JAILDESC, EVFILT_JAILDESC);
D_INTERNAL_SAME_SIGNED(FBSD_EVFILT_SYSCOUNT, EVFILT_SYSCOUNT);
#endif

// the flags
D_INTERNAL_SAME(FBSD_EV_ADD, EV_ADD);
D_INTERNAL_SAME(FBSD_EV_DELETE, EV_DELETE);
D_INTERNAL_SAME(FBSD_EV_ENABLE, EV_ENABLE);
D_INTERNAL_SAME(FBSD_EV_DISABLE, EV_DISABLE);
D_INTERNAL_SAME(FBSD_EV_FORCEONESHOT, EV_FORCEONESHOT);
D_INTERNAL_SAME(FBSD_EV_KEEPUDATA, EV_KEEPUDATA);
D_INTERNAL_SAME(FBSD_EV_ONESHOT, EV_ONESHOT);
D_INTERNAL_SAME(FBSD_EV_CLEAR, EV_CLEAR);
D_INTERNAL_SAME(FBSD_EV_RECEIPT, EV_RECEIPT);
D_INTERNAL_SAME(FBSD_EV_DISPATCH, EV_DISPATCH);
D_INTERNAL_SAME(FBSD_EV_SYSFLAGS, EV_SYSFLAGS);
D_INTERNAL_SAME(FBSD_EV_DROP, EV_DROP);
D_INTERNAL_SAME(FBSD_EV_FLAG1, EV_FLAG1);
D_INTERNAL_SAME(FBSD_EV_FLAG2, EV_FLAG2);
D_INTERNAL_SAME(FBSD_EV_EOF, EV_EOF);
D_INTERNAL_SAME(FBSD_EV_ERROR, EV_ERROR);
