/*******************************************************************************
* djinterp [c][wasm]                                                      time.h
*
* Time for a wasm32 build: C11's <time.h>, and POSIX's clock_gettime,
* clock_getres, timegm, tzset and the reentrant conversions.
*   The calendar is proleptic Gregorian over a 64-bit time_t, computed here,
* so one instant has one date in every host. The zone is UTC, always:
* localtime is gmtime, mktime is timegm, and no date is ever in daylight
* time. strftime writes the C locale's names and forms.
*   The clocks are the host's (d_host_clock): CLOCK_REALTIME, the time since
* 1970-01-01 00:00 UTC, and CLOCK_MONOTONIC, a count from an unspecified
* start. A host with no clock makes time() and clock() give -1, and
* clock_gettime and timespec_get fail with ENOSYS. No clock is ever fed to a
* hash.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <time.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None.
*
*
* path:      /inc/djinterp/modules/wasm/c/libc/time.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.11.30
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_TIME_H
#define DJINTERP_C_WASM_LIBC_TIME_H 1

#include <stddef.h>  // size_t, NULL


#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

typedef long long time_t;   // seconds since 1970-01-01 00:00 UTC
typedef long long clock_t;  // CLOCKS_PER_SEC a second
typedef int       clockid_t;

// CLOCKS_PER_SEC
//   constant: clock()'s ticks in a second.
#define CLOCKS_PER_SEC  ((clock_t)1000000)

// TIME_UTC
//   constant: timespec_get's base, UTC.
#define TIME_UTC        1

// CLOCK_REALTIME
//   constant: the wall clock, for clock_gettime.
#define CLOCK_REALTIME  0

// CLOCK_MONOTONIC
//   constant: a clock that never goes back, for clock_gettime.
#define CLOCK_MONOTONIC 1

struct tm
{
    int tm_sec;    // 0 to 60
    int tm_min;    // 0 to 59
    int tm_hour;   // 0 to 23
    int tm_mday;   // 1 to 31
    int tm_mon;    // 0 to 11
    int tm_year;   // the year less 1900
    int tm_wday;   // 0 to 6, Sunday 0
    int tm_yday;   // 0 to 365
    int tm_isdst;  // always 0: UTC has no daylight time
};

struct timespec
{
    time_t tv_sec;
    long   tv_nsec;
};

// the clocks
time_t
time(
    time_t* _timer
);
clock_t
clock(void);
int
timespec_get(
    struct timespec* _ts,
    int              _base
);
int
clock_gettime(
    clockid_t        _clock,
    struct timespec* _ts
);
int
clock_getres(
    clockid_t        _clock,
    struct timespec* _res
);
double
difftime(
    time_t _end,
    time_t _start
);

// the calendar
struct tm*
gmtime(
    const time_t* _timer
);
struct tm*
gmtime_r(
    const time_t* _timer,
    struct tm*    _result
);
struct tm*
localtime(
    const time_t* _timer
);
struct tm*
localtime_r(
    const time_t* _timer,
    struct tm*    _result
);
time_t
timegm(
    struct tm* _tm
);
time_t
mktime(
    struct tm* _tm
);
void
tzset(void);

// as text
size_t
strftime(
    char*            _buffer,
    size_t           _capacity,
    const char*      _format,
    const struct tm* _tm
);
char*
asctime(
    const struct tm* _tm
);
char*
asctime_r(
    const struct tm* _tm,
    char*            _buffer
);
char*
ctime(
    const time_t* _timer
);
char*
ctime_r(
    const time_t* _timer,
    char*         _buffer
);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // DJINTERP_C_WASM_LIBC_TIME_H
