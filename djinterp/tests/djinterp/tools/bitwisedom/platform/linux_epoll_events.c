/*******************************************************************************
* djinterp [tools]                                          linux_epoll_events.c
*
* The epoll example against sys/epoll.h: every event and mode,
* compared with the platform's own at compile time. Built where the
* build targets Linux.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/bitwisedom/platform/linux_epoll_events.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.10
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdint.h>  // uint32_t
// linux
#include <sys/epoll.h>  // EPOLLIN, ...
// bitwisedom
#include "linux_epoll_events.h"  // the example, as bitwisedom-gen wrote it


// D_INTERNAL_SAME
//   macro: ours is theirs, compared as the 32 unsigned bits both are.
#define D_INTERNAL_SAME(_ours, _theirs)                                        \
    _Static_assert((uint32_t)(_ours) == (uint32_t)(_theirs),                   \
                   #_ours " is " #_theirs)

// every event, and every mode
D_INTERNAL_SAME(LINUX_EPOLLIN, EPOLLIN);
D_INTERNAL_SAME(LINUX_EPOLLPRI, EPOLLPRI);
D_INTERNAL_SAME(LINUX_EPOLLOUT, EPOLLOUT);
D_INTERNAL_SAME(LINUX_EPOLLERR, EPOLLERR);
D_INTERNAL_SAME(LINUX_EPOLLHUP, EPOLLHUP);
D_INTERNAL_SAME(LINUX_EPOLLRDNORM, EPOLLRDNORM);
D_INTERNAL_SAME(LINUX_EPOLLRDBAND, EPOLLRDBAND);
D_INTERNAL_SAME(LINUX_EPOLLWRNORM, EPOLLWRNORM);
D_INTERNAL_SAME(LINUX_EPOLLWRBAND, EPOLLWRBAND);
D_INTERNAL_SAME(LINUX_EPOLLMSG, EPOLLMSG);
D_INTERNAL_SAME(LINUX_EPOLLRDHUP, EPOLLRDHUP);
D_INTERNAL_SAME(LINUX_EPOLLWAKEUP, EPOLLWAKEUP);
D_INTERNAL_SAME(LINUX_EPOLLONESHOT, EPOLLONESHOT);
D_INTERNAL_SAME(LINUX_EPOLLET, EPOLLET);

// EPOLLEXCLUSIVE arrived with Linux 4.5
#if defined(EPOLLEXCLUSIVE)
D_INTERNAL_SAME(LINUX_EPOLLEXCLUSIVE, EPOLLEXCLUSIVE);


#endif
