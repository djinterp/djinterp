/*******************************************************************************
* djinterp [test]                                                    test_wrap.c
*
* The C library's own time calls, routed through dtime's time source
* (dtime.h, section 10), so that a test's clock (test_clock.h) reaches code
* that calls them directly. A program links this unit, and its link wraps
* each call with GNU ld's or lld's --wrap, on an ELF system: CMake's
* dtest_wrap_libc (build/cmake/djinterp/dtest_wrap.cmake) does both.
*   Each wrapper asks the calling thread's time source, as dtime's own
* functions do, and hands the call to the C library where none is set or
* the source hands it on: clock_gettime, gettimeofday, time and timespec_get
* read it; nanosleep, clock_nanosleep, usleep and sleep take their sleep from
* it. A wrap reaches the calls the program's own objects and static libraries
* make; the C library's calls inside itself, and a shared library's, stay the
* platform's, as do C++'s std::chrono clocks.
*   Where the unit is not built for an ELF system that shows its POSIX calls,
* it is empty. What a program that links it gets, and how its sources tell
* (D_TEST_WRAPPED_TIME), is test_wrap.h's.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_wrap.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_wrap.h"   // corresponding header
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // SEES_POSIX


// D_INTERNAL_TEST_WRAP
//   constant: 1 where the wrappers are built: an ELF system whose headers
// show its POSIX calls.
#if ( defined(__ELF__) &&                                                      \
      (D_INTERNAL_TEST_SUITE_SEES_POSIX) )
    #define D_INTERNAL_TEST_WRAP 1
#else
    #define D_INTERNAL_TEST_WRAP 0
#endif

#if D_INTERNAL_TEST_WRAP

// std
#include <errno.h>     // errno, EINVAL
#include <sys/time.h>  // struct timeval, gettimeofday
#include <time.h>      // struct timespec, clock_gettime, nanosleep
// djinterp
#include "../../../../../inc/djinterp/c/dtime.h"  // d_time_source

// the C library's own, each of which the link names __real_ for the
// wrapped call
int
D_INTERNAL_TEST_REAL(clock_gettime)(
    clockid_t        _clock_id,
    struct timespec* _tp
);

int
D_INTERNAL_TEST_REAL(gettimeofday)(
    struct timeval* _tv,
    void*           _tz
);

time_t
D_INTERNAL_TEST_REAL(time)(
    time_t* _out
);

int
D_INTERNAL_TEST_REAL(timespec_get)(
    struct timespec* _ts,
    int              _base
);

int
D_INTERNAL_TEST_REAL(nanosleep)(
    const struct timespec* _req,
    struct timespec*       _rem
);

int
D_INTERNAL_TEST_REAL(clock_nanosleep)(
    clockid_t              _clock_id,
    int                    _flags,
    const struct timespec* _req,
    struct timespec*       _rem
);

int
D_INTERNAL_TEST_REAL(usleep)(
    unsigned int _usec
);

unsigned int
D_INTERNAL_TEST_REAL(sleep)(
    unsigned int _seconds
);

// the wrappers, which the link puts in front of each call
int
D_INTERNAL_TEST_WRAPPER(clock_gettime)(
    clockid_t        _clock_id,
    struct timespec* _tp
);

int
D_INTERNAL_TEST_WRAPPER(gettimeofday)(
    struct timeval* _tv,
    void*           _tz
);

time_t
D_INTERNAL_TEST_WRAPPER(time)(
    time_t* _out
);

int
D_INTERNAL_TEST_WRAPPER(timespec_get)(
    struct timespec* _ts,
    int              _base
);

int
D_INTERNAL_TEST_WRAPPER(nanosleep)(
    const struct timespec* _req,
    struct timespec*       _rem
);

int
D_INTERNAL_TEST_WRAPPER(clock_nanosleep)(
    clockid_t              _clock_id,
    int                    _flags,
    const struct timespec* _req,
    struct timespec*       _rem
);

int
D_INTERNAL_TEST_WRAPPER(usleep)(
    unsigned int _usec
);

unsigned int
D_INTERNAL_TEST_WRAPPER(sleep)(
    unsigned int _seconds
);

/**
 * @brief Reads a clock from the calling thread's time source.
 *
 * @param[in]  _clock_id  the clock.
 * @param[out] _tp        receives the time.
 * @return the source's answer, or D_TIME_SOURCE_PASS where there is none.
 */
static
int
d_internal_test_wrap_gettime(
    clockid_t        _clock_id,
    struct timespec* _tp
)
{
    const struct dj_time_source* const source = d_time_source();

    // no source, or none for clocks
    if ( (!source) ||
         (!source->gettime) )
    {
        return D_TIME_SOURCE_PASS;
    }

    return source->gettime(source->context,
                           _clock_id,
                           _tp);
}

/**
 * @brief Takes a sleep from the calling thread's time source.
 *
 * @param[in]  _req  the sleep, in range.
 * @param[out] _rem  the unslept time; may be `NULL`.
 * @return the source's answer, or D_TIME_SOURCE_PASS where there is none.
 */
static
int
d_internal_test_wrap_sleep(
    const struct timespec* _req,
    struct timespec*       _rem
)
{
    const struct dj_time_source* const source = d_time_source();

    // no source, or none for sleeps
    if ( (!source) ||
         (!source->sleep) )
    {
        return D_TIME_SOURCE_PASS;
    }

    return source->sleep(source->context,
                         _req,
                         _rem);
}

/**
 * @brief Whether a sleep's length is one a source may take: whole and in
 *        range.
 *
 * @param[in] _req  the sleep.
 * @return `true` when it is.
 */
static
bool
d_internal_test_wrap_in_range(
    const struct timespec* _req
)
{
    return ( (_req != NULL)        &&
             (_req->tv_sec >= 0)   &&
             (_req->tv_nsec >= 0)  &&
             (_req->tv_nsec < 1000000000L) );
}

/*
D_INTERNAL_TEST_WRAPPER
  clock_gettime: the source's reading, else the C library's.
*/
int
D_INTERNAL_TEST_WRAPPER(clock_gettime)(
    clockid_t        _clock_id,
    struct timespec* _tp
)
{
    // the source's reading, where it gives one
    if (_tp)
    {
        const int result = d_internal_test_wrap_gettime(_clock_id,
                                                        _tp);

        if (result != D_TIME_SOURCE_PASS)
        {
            return result;
        }
    }

    return D_INTERNAL_TEST_REAL(clock_gettime)(_clock_id,
                                               _tp);
}

/*
D_INTERNAL_TEST_WRAPPER
  gettimeofday: the source's CLOCK_REALTIME in microseconds, else the C
library's; a time zone asked for is the C library's to fill.
*/
int
D_INTERNAL_TEST_WRAPPER(gettimeofday)(
    struct timeval* _tv,
    void*           _tz
)
{
    struct timespec ts = {0};

    // the source's calendar, where it gives one and no time zone is asked
    if ( (_tv)   &&
         (!_tz)  &&
         (d_internal_test_wrap_gettime(CLOCK_REALTIME,
                                       &ts) == 0) )
    {
        _tv->tv_sec  = ts.tv_sec;
        _tv->tv_usec = (suseconds_t)(ts.tv_nsec / 1000);

        return 0;
    }

    return D_INTERNAL_TEST_REAL(gettimeofday)(_tv,
                                              _tz);
}

/*
D_INTERNAL_TEST_WRAPPER
  time: the source's CLOCK_REALTIME in whole seconds, else the C library's.
*/
time_t
D_INTERNAL_TEST_WRAPPER(time)(
    time_t* _out
)
{
    struct timespec ts = {0};

    // the source's calendar, where it gives one
    if (d_internal_test_wrap_gettime(CLOCK_REALTIME,
                                     &ts) == 0)
    {
        if (_out)
        {
            *_out = ts.tv_sec;
        }

        return ts.tv_sec;
    }

    return D_INTERNAL_TEST_REAL(time)(_out);
}

/*
D_INTERNAL_TEST_WRAPPER
  timespec_get: the source's CLOCK_REALTIME for TIME_UTC, else the C library's.
*/
int
D_INTERNAL_TEST_WRAPPER(timespec_get)(
    struct timespec* _ts,
    int              _base
)
{
    // the source's calendar, where it gives one
    if ( (_ts) &&
         (_base == TIME_UTC) )
    {
        const int result = d_internal_test_wrap_gettime(CLOCK_REALTIME,
                                                        _ts);

        if (result != D_TIME_SOURCE_PASS)
        {
            return (result == 0) ? _base : 0;
        }
    }

    return D_INTERNAL_TEST_REAL(timespec_get)(_ts,
                                              _base);
}

/*
D_INTERNAL_TEST_WRAPPER
  nanosleep: the source takes a sleep in range where it will, else the C library
sleeps.
*/
int
D_INTERNAL_TEST_WRAPPER(nanosleep)(
    const struct timespec* _req,
    struct timespec*       _rem
)
{
    // the source's sleep, for a request in range
    if (d_internal_test_wrap_in_range(_req))
    {
        const int result = d_internal_test_wrap_sleep(_req,
                                                      _rem);

        if (result != D_TIME_SOURCE_PASS)
        {
            return result;
        }
    }

    return D_INTERNAL_TEST_REAL(nanosleep)(_req,
                                           _rem);
}

/*
D_INTERNAL_TEST_WRAPPER
  clock_nanosleep: a sleep of a length the source takes as nanosleep's; a sleep
to a time, TIMER_ABSTIME, the length from the source's reading of the clock to
it, none where the time has passed. As clock_nanosleep, an error is returned,
not set in errno.
*/
int
D_INTERNAL_TEST_WRAPPER(clock_nanosleep)(
    clockid_t              _clock_id,
    int                    _flags,
    const struct timespec* _req,
    struct timespec*       _rem
)
{
    struct timespec now    = {0};
    struct timespec length = {0};

    // a request out of range, for the C library to refuse
    if (!d_internal_test_wrap_in_range(_req))
    {
        return D_INTERNAL_TEST_REAL(clock_nanosleep)(_clock_id,
                                                     _flags,
                                                     _req,
                                                     _rem);
    }

    length = *_req;

    // to a time: the length from the source's reading to it
    if ((_flags & TIMER_ABSTIME) != 0)
    {
        if (d_internal_test_wrap_gettime(_clock_id,
                                         &now) != 0)
        {
            return D_INTERNAL_TEST_REAL(clock_nanosleep)(_clock_id,
                                                         _flags,
                                                         _req,
                                                         _rem);
        }

        // passed already: no sleep
        if ( (now.tv_sec > _req->tv_sec) ||
             ( (now.tv_sec == _req->tv_sec) &&
               (now.tv_nsec >= _req->tv_nsec) ) )
        {
            return 0;
        }

        length.tv_sec  = _req->tv_sec - now.tv_sec;
        length.tv_nsec = _req->tv_nsec - now.tv_nsec;

        if (length.tv_nsec < 0)
        {
            length.tv_sec  -= 1;
            length.tv_nsec += 1000000000L;
        }
    }

    // the source's sleep
    {
        const int result = d_internal_test_wrap_sleep(&length,
                                                      NULL);

        if (result == 0)
        {
            return 0;
        }

        if (result != D_TIME_SOURCE_PASS)
        {
            return errno;
        }
    }

    return D_INTERNAL_TEST_REAL(clock_nanosleep)(_clock_id,
                                                 _flags,
                                                 _req,
                                                 _rem);
}

/*
D_INTERNAL_TEST_WRAPPER
  usleep: the source takes the sleep where it will, else the C library sleeps.
*/
int
D_INTERNAL_TEST_WRAPPER(usleep)(
    unsigned int _usec
)
{
    const struct timespec ts =
    {
        (time_t)(_usec / 1000000u),
        (long)((_usec % 1000000u) * 1000u)
    };
    const int             result = d_internal_test_wrap_sleep(&ts,
                                                              NULL);

    // the source took it
    if (result != D_TIME_SOURCE_PASS)
    {
        return result;
    }

    return D_INTERNAL_TEST_REAL(usleep)(_usec);
}

/*
D_INTERNAL_TEST_WRAPPER
  sleep: the source takes the sleep where it will, whole, else the C library
sleeps.
*/
unsigned int
D_INTERNAL_TEST_WRAPPER(sleep)(
    unsigned int _seconds
)
{
    const struct timespec ts     = { (time_t)_seconds, 0L };
    const int             result = d_internal_test_wrap_sleep(&ts,
                                                              NULL);

    // the source took it, none of it left
    if (result == 0)
    {
        return 0u;
    }

    return D_INTERNAL_TEST_REAL(sleep)(_seconds);
}


#endif  // D_INTERNAL_TEST_WRAP
