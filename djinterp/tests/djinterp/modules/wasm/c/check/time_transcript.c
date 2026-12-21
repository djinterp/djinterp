/*******************************************************************************
* djinterp [wasm]                                              time_transcript.c
*
* The calendar's transcript: built natively and for wasm32, as
* libc_transcript.c is, and compared byte for byte by libc.sh. The native
* run has TZ=UTC, so that its local time is the module's.
*   Every day from 1601-01-01 to 9999-12-31, at a second that moves through
* the day, goes through localtime_r, strftime (every conversion of C's but
* %Z's name, which a native gmtime spells GMT), timegm and mktime back, and
* asctime; a hash of each century's text is printed, so that a difference
* names its century. Then cases printed whole: the edges of years, leap days
* and ISO weeks, instants before 1970, fields out of range, and a buffer too
* small.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/time_transcript.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <stddef.h>  // size_t
#include <stdint.h>  // uint64_t
#include <stdio.h>   // printf
#include <string.h>  // strlen
#include <time.h>    // the calendar


// D_CHECK_TIME_FORMAT
//   constant: every strftime conversion, each instant is written with.
#define D_CHECK_TIME_FORMAT                                                    \
    "%a %A %b %B %C %d %D %e %F %g %G %h %H %I %j %m %M %n %p %r %R %S %t %T " \
    "%u %U %V %w %W %x %X %y %Y %z %% %c %Ec %EY %Od %OH"

/**
 * @brief FNV-1a, 64 bits, over a text.
 *
 * @param[in] _hash  the hash so far.
 * @param[in] _text  the text.
 * @return the hash with the text folded in.
 *
 * FNV-1a, 64 bits, over a text.
 */
static
uint64_t
d_check_time_hash(
    uint64_t    _hash,
    const char* _text
)
{
    for (; *_text != '\0'; ++_text)
    {
        _hash ^= (unsigned char)*_text;
        _hash *= 0x100000001b3ull;
    }

    return _hash;
}

/**
 * @brief One instant's text.
 *
 * @param[in]  _t     the instant.
 * @param[out] _out   receives the text.
 * @param[in]  _size  its size in bytes.
 *
 * One instant's text: its fields, strftime's, asctime's, and the instant timegm
 * and mktime give back.
 */
static
void
d_check_time_text(
    time_t _t,
    char*  _out,
    size_t _size
)
{
    struct tm tm = {0};
    char      formatted[512];

    if (localtime_r(&_t,
                    &tm) == NULL)
    {
        snprintf(_out,
                 _size,
                 "%lld: no date\n",
                 (long long)_t);

        return;
    }

    const size_t n     = strftime(formatted, sizeof(formatted),
                                  D_CHECK_TIME_FORMAT, &tm);
    struct tm    again = tm;
    struct tm    local = tm;
    const time_t back  = timegm(&again);

    local.tm_isdst = 0;

    const time_t local_back = mktime(&local);

    snprintf(_out, _size,
             "%lld: %d-%d-%d %d:%d:%d wday %d yday %d | %zu [%s] | %s"
             " | back %d %d\n",
             (long long)_t, tm.tm_year, tm.tm_mon, tm.tm_mday, tm.tm_hour,
             tm.tm_min, tm.tm_sec, tm.tm_wday, tm.tm_yday, n, formatted,
             asctime(&tm), back == _t, local_back == _t);

    return;
}

static
void
d_check_time_sweep(void)
{
    struct tm first = { 0 };
    struct tm last  = { 0 };

    first.tm_year = 1601 - 1900;
    first.tm_mday = 1;
    last.tm_year  = 9999 - 1900;
    last.tm_mon   = 11;
    last.tm_mday  = 31;

    const long long from = (long long)timegm(&first) / 86400;
    const long long to   = (long long)timegm(&last) / 86400;
    uint64_t        hash = 0xcbf29ce484222325ull;
    uint64_t        all  = hash;
    int             century = 16;
    long long       count   = 0;

    printf("== every day, %lld to %lld\n",
           from,
           to);

    for (long long day = from; day <= to; ++day)
    {
        const time_t t = (time_t)(day * 86400 +
                                  ((day * 7919) % 86400 + 86400) % 86400);
        char         text[1024];
        struct tm    tm;

        localtime_r(&t,
                    &tm);

        if ((tm.tm_year + 1900) / 100 != century)
        {
            printf("century %d: %016llx\n", century,
                   (unsigned long long)hash);
            hash    = 0xcbf29ce484222325ull;
            century = (tm.tm_year + 1900) / 100;
        }

        d_check_time_text(t,
                          text,
                          sizeof(text));
        hash = d_check_time_hash(hash,
                                 text);
        all  = d_check_time_hash(all,
                                 text);
        ++count;
    }

    printf("century %d: %016llx\n",
           century,
           (unsigned long long)hash);
    printf("%lld days, all: %016llx\n",
           count,
           (unsigned long long)all);

    return;
}

static
void
d_check_time_cases(void)
{
    const long long instants[] = {
        0, -1, 86399, 86400, -86400, -86401, 951782400, 951868799,
        951868800, 1078012800, 4107456000LL, -2208988800LL, -11644473600LL,
        253402300799LL, 1104451200, 1104537600, 1230681600, 1230768000,
        1262217600, 1293753600, 1609372800, 1609459200, 1640995199,
        2147483647, 2147483648LL, -2147483648LL
    };

    printf("== instants\n");

    for (size_t i = 0; i < sizeof(instants) / sizeof(instants[0]); ++i)
    {
        char text[1024];

        d_check_time_text((time_t)instants[i],
                          text,
                          sizeof(text));
        fputs(text,
              stdout);
    }

    // fields out of range, each normalized
    const int fields[][6] = {
        { 2024, 12, 1, 0, 0, 0 },   { 2024, -1, 1, 0, 0, 0 },
        { 2024, 1, 0, 0, 0, 0 },    { 2024, 2, 30, 0, 0, 0 },
        { 2023, 1, 29, 0, 0, 0 },   { 2024, 0, -1, 25, 61, -1 },
        { 2000, 0, 366, 0, 0, 0 },  { 1999, 0, 1, -1, 0, 0 },
        { 2024, 0, 1, 0, 0, 86400 }, { 1969, 11, 31, 23, 59, 60 },
        { 2024, -25, 1, 0, 0, 0 },  { 2024, 0, 1000, 0, -10000, 0 }
    };

    printf("== fields out of range\n");

    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        struct tm tm = { 0 };

        tm.tm_year = fields[i][0] - 1900;
        tm.tm_mon  = fields[i][1];
        tm.tm_mday = fields[i][2];
        tm.tm_hour = fields[i][3];
        tm.tm_min  = fields[i][4];
        tm.tm_sec  = fields[i][5];

        const time_t t = timegm(&tm);

        printf("%d %d %d %d %d %d -> %lld: %d-%d-%d %d:%d:%d wday %d yday %d\n",
               fields[i][0], fields[i][1], fields[i][2], fields[i][3],
               fields[i][4], fields[i][5], (long long)t, tm.tm_year,
               tm.tm_mon, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec,
               tm.tm_wday, tm.tm_yday);
    }

    // a buffer too small, and one just large enough
    struct tm    tm;
    const time_t t = 1700000000;
    char         small[11];

    gmtime_r(&t,
             &tm);
    printf("== buffers\n");
    printf("too small %zu\n",
           strftime(small,
                    10,
                    "%Y-%m-%d",
                    &tm));
    printf("enough %zu [%s]\n", strftime(small,
                                         11,
                                         "%Y-%m-%d",
                                         &tm),
           small);
    printf("empty %zu\n",
           strftime(small,
                    sizeof(small),
                    "",
                    &tm));

    // gmtime's fields beside localtime's
    struct tm g;
    struct tm l;

    gmtime_r(&t,
             &g);
    localtime_r(&t,
                &l);
    printf("gmtime and localtime agree %d\n",
           (g.tm_year == l.tm_year) && (g.tm_mon == l.tm_mon)    &&
           (g.tm_mday == l.tm_mday) && (g.tm_hour == l.tm_hour)  &&
           (g.tm_min == l.tm_min) && (g.tm_sec == l.tm_sec)      &&
           (g.tm_wday == l.tm_wday) && (g.tm_yday == l.tm_yday)  &&
           (g.tm_isdst == l.tm_isdst));
    printf("ctime %s",
           ctime(&t));
    printf("difftime %.1f\n",
           difftime((time_t)100,
                    (time_t)-50));

    return;
}

int
main(void)
{
    d_check_time_cases();
    d_check_time_sweep();
    printf("== end\n");

    return 0;
}
