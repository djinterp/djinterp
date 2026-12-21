/*******************************************************************************
* djinterp [wasm]                                                         time.h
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
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99 <--> C23
* path:      /inc/djinterp/modules/wasm/c/libc/time.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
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
/**
 * @brief As C's: the real time, in seconds since 1970-01-01 00:00 UTC.
 *
 * @param[out] _timer  receives it too; may be `NULL`.
 * @return the time, or -1 when the host has no clock.
 */
time_t
time(
    time_t* _timer
);

/**
 * @brief The time since the first call, from the monotonic clock: a module's
 *        processor time is not its host's to give.
 *
 * @return the time in CLOCKS_PER_SEC units, or -1 when the host has no clock.
 */
clock_t
clock(void);

/**
 * @brief As C's: the real time, to the nanosecond.
 *
 * @param[out] _ts    receives the time.
 * @param[in]  _base  TIME_UTC.
 * @return `_base`, or 0 when it cannot be read.
 */
int
timespec_get(
    struct timespec* _ts,
    int              _base
);

/**
 * @brief As C's: reads a clock.
 *
 * @param[in]  _clock  CLOCK_REALTIME or CLOCK_MONOTONIC.
 * @param[out] _ts     receives the time.
 * @return 0, or -1 with errno set.
 */
int
clock_gettime(
    clockid_t        _clock,
    struct timespec* _ts
);

/**
 * @brief As C's: the unit the host counts a clock in; the clock may move in
 *        coarser steps.
 *
 * @param[in]  _clock  CLOCK_REALTIME or CLOCK_MONOTONIC.
 * @param[out] _res    receives the unit; may be `NULL`.
 * @return 0, or -1 with errno set.
 */
int
clock_getres(
    clockid_t        _clock,
    struct timespec* _res
);

/**
 * @brief As C's: the seconds from one time to another.
 *
 * @param[in] _end    the later time.
 * @param[in] _start  the earlier time.
 * @return `_end` - `_start`, as a double.
 */
double
difftime(
    time_t _end,
    time_t _start
);

// the calendar
/**
 * @brief As C's: a time broken down in UTC, held until the next call.
 *
 * @param[in] _timer  the time.
 * @return the broken-down time, or `NULL` when its year does not fit an int.
 */
struct tm*
gmtime(
    const time_t* _timer
);

/**
 * @brief As C's: a time broken down in UTC, into the caller's.
 *
 * @param[in]  _timer   the time.
 * @param[out] _result  receives the broken-down time.
 * @return `_result`, or `NULL` when the year does not fit an int.
 */
struct tm*
gmtime_r(
    const time_t* _timer,
    struct tm*    _result
);

/**
 * @brief As C's, in UTC always: gmtime.
 *
 * @param[in] _timer  the time.
 * @return the broken-down time, or `NULL` when its year does not fit an int.
 */
struct tm*
localtime(
    const time_t* _timer
);

/**
 * @brief As C's, in UTC always: gmtime_r.
 *
 * @param[in]  _timer   the time.
 * @param[out] _result  receives the broken-down time.
 * @return `_result`, or `NULL` when the year does not fit an int.
 */
struct tm*
localtime_r(
    const time_t* _timer,
    struct tm*    _result
);

/**
 * @brief The instant a broken-down UTC time names, its fields taken as they are
 *        and then written back in range.
 *
 * @param[in,out] _tm  the broken-down time; out of range or not.
 * @return the time, or -1 with EOVERFLOW and `_tm` unchanged when its year does
 *         not fit an int.
 */
time_t
timegm(
    struct tm* _tm
);

/**
 * @brief As C's, in UTC always: timegm, tm_isdst read as 0.
 *
 * @param[in,out] _tm  the broken-down time; out of range or not.
 * @return the time, or -1 with EOVERFLOW and `_tm` unchanged when its year does
 *         not fit an int.
 */
time_t
mktime(
    struct tm* _tm
);

/**
 * @brief Nothing: the zone is UTC, always.
 */
void
tzset(void);

// as text
/**
 * @brief As C's, in the C locale: formats a broken-down time.
 *
 * @param[out] _buffer    receives the text and its NUL.
 * @param[in]  _capacity  `_buffer`'s size in bytes.
 * @param[in]  _format    the format.
 * @param[in]  _tm        the broken-down time.
 * @return the length written, without the NUL, or 0 when it does not fit.
 */
size_t
strftime(
    char*            _buffer,
    size_t           _capacity,
    const char*      _format,
    const struct tm* _tm
);

/**
 * @brief As C's: a broken-down time in C's own form, held until the next call.
 *
 * @param[in] _tm  the broken-down time.
 * @return the text, "Sun Sep 16 01:03:52 1973\n", or `NULL` with EOVERFLOW for
 *         a year past four digits.
 */
char*
asctime(
    const struct tm* _tm
);

/**
 * @brief As C's: a broken-down time in C's own form, into the caller's 26
 *        bytes.
 *
 * @param[in]  _tm      the broken-down time.
 * @param[out] _buffer  receives the text: 26 bytes.
 * @return `_buffer`, or `NULL` with EOVERFLOW for a year past four digits.
 */
char*
asctime_r(
    const struct tm* _tm,
    char*            _buffer
);

/**
 * @brief As C's: asctime of the time in UTC.
 *
 * @param[in] _timer  the time.
 * @return the text, held until the next call, or `NULL`.
 */
char*
ctime(
    const time_t* _timer
);

/**
 * @brief As C's: asctime_r of the time in UTC.
 *
 * @param[in]  _timer   the time.
 * @param[out] _buffer  receives the text: 26 bytes.
 * @return `_buffer`, or `NULL`.
 */
char*
ctime_r(
    const time_t* _timer,
    char*         _buffer
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_TIME_H
