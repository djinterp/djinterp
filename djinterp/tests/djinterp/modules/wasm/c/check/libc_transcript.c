/*******************************************************************************
* djinterp [wasm]                                              libc_transcript.c
*
* The small C library's transcript: the same program built natively, against
* the platform's C library, and for wasm32, against the small one, prints
* what each function gave, and libc.sh compares the two byte for byte. The
* native library is the reference: where C leaves a result to the
* implementation, the case is left out, and what C requires is printed.
*   It reads two environment variables, which libc.sh sets in both runs:
* D_WASM_CHECK_LONG, 5,000 'x's, so that getenv is held to a long value;
* and D_WASM_CHECK_FILE, the name of a file to read (natively in the
* folder it runs in, and in a module the host's).
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/libc_transcript.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <ctype.h>   // the classes
#include <errno.h>   // errno and its names
#include <stddef.h>  // size_t, NULL
#include <stdint.h>  // uintptr_t, intmax_t
#include <stdio.h>   // printf, snprintf, the streams
#include <stdlib.h>  // malloc, strtol, getenv, ...
#include <string.h>  // strlen, memcmp, ...


// D_CHECK_FORMAT
//   macro: one snprintf case: its format, its text, and its count.
#define D_CHECK_FORMAT(...)                                                    \
    do                                                                         \
    {                                                                          \
        char buffer[160];                                                      \
        const int n = snprintf(buffer, sizeof(buffer), __VA_ARGS__);          \
                                                                               \
        printf("%-28s [%s] %d\n", #__VA_ARGS__, buffer, n);                    \
    } while (0)

/**
 * @brief An errno value's name, as the transcript prints it.
 *
 * @param[in] _value  the value.
 * @return its name.
 *
 * Errno, by name: no code may depend on its number.
 */
static
const char*
d_check_errno_name(
    int _value
)
{
    return (_value == 0)       ? "0"
         : (_value == EDOM)    ? "EDOM"
         : (_value == EILSEQ)  ? "EILSEQ"
         : (_value == EINVAL)  ? "EINVAL"
         : (_value == ENOMEM)  ? "ENOMEM"
         : (_value == ERANGE)  ? "ERANGE"
         : (_value == EBADF)   ? "EBADF"
         : (_value == ENOENT)  ? "ENOENT"
         : (_value == ENOSPC)  ? "ENOSPC"
         : (_value == ENOSYS)  ? "ENOSYS"
         : (_value == EROFS)   ? "EROFS"
                               : "another";
}

static
void
d_check_formatting(void)
{
    printf("== formatting\n");

    D_CHECK_FORMAT("%d|%i|%u",
                   42,
                   -42,
                   42u);
    D_CHECK_FORMAT("%5d|%-5d|%05d",
                   42,
                   42,
                   42);
    D_CHECK_FORMAT("%+d|% d|%+d",
                   7,
                   7,
                   -7);
    D_CHECK_FORMAT("%.3d|%8.3d|%-8.3d|",
                   7,
                   -7,
                   7);
    D_CHECK_FORMAT("%08.3d|%.0d|%.0d|",
                   7,
                   0,
                   1);
    D_CHECK_FORMAT("%x|%X|%#x|%#X",
                   255u,
                   255u,
                   255u,
                   255u);
    D_CHECK_FORMAT("%o|%#o|%#o|%#.0o",
                   8u,
                   8u,
                   0u,
                   0u);
    D_CHECK_FORMAT("%#x|%#08x|%#-8x|",
                   0u,
                   26u,
                   26u);
    D_CHECK_FORMAT("%hhd|%hd|%hhu",
                   300,
                   70000,
                   300);
    D_CHECK_FORMAT("%ld|%lu|%lx",
                   -123456789L,
                   123456789UL,
                   0xabcdefUL);
    D_CHECK_FORMAT("%lld|%llu", -9223372036854775807LL - 1,
                   18446744073709551615ULL);
    D_CHECK_FORMAT("%zu|%jd|%td",
                   (size_t)99,
                   (intmax_t)-5,
                   (ptrdiff_t)-6);
    D_CHECK_FORMAT("%*d|%-*d|%.*d",
                   6,
                   1,
                   6,
                   2,
                   4,
                   3);
    D_CHECK_FORMAT("%*d|",
                   -6,
                   1);
    D_CHECK_FORMAT("%s|%10s|%-10s|",
                   "abc",
                   "abc",
                   "abc");
    D_CHECK_FORMAT("%.2s|%10.2s|%.*s",
                   "abcdef",
                   "abcdef",
                   3,
                   "abcdef");
    D_CHECK_FORMAT("%c|%3c|%-3c|",
                   'a',
                   'b',
                   'c');
    D_CHECK_FORMAT("100%%|");
    D_CHECK_FORMAT("%f|%.0f|%.3f",
                   3.25,
                   2.5,
                   -0.0005);
    D_CHECK_FORMAT("%e|%.2E|%.0e",
                   12345.678,
                   0.000123,
                   5e10);
    D_CHECK_FORMAT("%g|%g|%g|%g",
                   100000.0,
                   1000000.0,
                   0.0001,
                   0.00001);
    D_CHECK_FORMAT("%#g|%#.3g|%.3g",
                   1.0,
                   2.0,
                   2.0);
    D_CHECK_FORMAT("%010.3f|%-10.2f|%+.1f",
                   -3.14159,
                   2.5,
                   0.05);
    D_CHECK_FORMAT("% f|%+e",
                   1.0,
                   1.0);
    D_CHECK_FORMAT("%f|%F|%e|%G", 1.0 / 0.0, -1.0 / 0.0, 1.0 / 0.0,
                   -1.0 / 0.0);
    D_CHECK_FORMAT("%08f|%-8f|",
                   1.0 / 0.0,
                   -1.0 / 0.0);
    D_CHECK_FORMAT("%.17g|%.17g",
                   0.1,
                   1e300);
    D_CHECK_FORMAT("%.40f",
                   0.1);
    D_CHECK_FORMAT("%.0f|%.0f|%.0f|%.0f",
                   0.5,
                   1.5,
                   2.5,
                   3.5);
    D_CHECK_FORMAT("%f",
                   1e300);

    // a precision past any buffer of digits
    char wide[400];
    int  n = snprintf(wide,
                      sizeof(wide),
                      "%.120d|%.150f",
                      7,
                      1.0 / 3.0);

    printf("%-28s [%s] %d\n",
           "wide precisions",
           wide,
           n);

    // what a short buffer holds, and what is counted
    char small[8];

    memset(small,
           '#',
           sizeof(small));
    n = snprintf(small,
                 5,
                 "%s",
                 "abcdefgh");
    printf("%-28s [%s] %d %c\n",
           "five of eight",
           small,
           n,
           small[5]);

    n = snprintf(NULL,
                 0,
                 "%d-%s",
                 12345,
                 "xyz");
    printf("%-28s %d\n",
           "counted, none written",
           n);

    memset(small,
           '#',
           sizeof(small));
    n = snprintf(small,
                 1,
                 "abc");
    printf("%-28s [%s] %d\n",
           "room for the NUL alone",
           small,
           n);

    return;
}

static
void
d_check_strings(void)
{
    char        text[32];
    const char* s = "hello, world";

    printf("== strings\n");
    printf("strlen %zu %zu\n",
           strlen(s),
           strlen(""));
    printf("strcmp %d %d %d\n", strcmp("abc",
                                       "abd") < 0,
           strcmp("abd",
                  "abc") > 0, strcmp("abc",
                                     "abc") == 0);
    printf("strcmp high %d\n",
           strcmp("a\xff",
                  "a\x01") > 0);
    printf("strncmp %d %d\n", strncmp("abcx",
                                      "abcy",
                                      3) == 0,
           strncmp("ab",
                   "abc",
                   5) < 0);
    printf("strchr %td %d %td\n", strchr(s,
                                         'o') - s, strchr(s,
                                                          'z') == NULL,
           strchr(s,
                  '\0') - s);
    printf("strrchr %td\n",
           strrchr(s,
                   'o') - s);
    printf("strstr %td %td %d\n", strstr(s,
                                         "world") - s, strstr(s,
                                                              "") - s,
           strstr(s,
                  "worlds") == NULL);
    printf("strspn %zu strcspn %zu\n",
           strspn(s,
                  "hel"),
           strcspn(s,
                   ", "));
    printf("strpbrk %td %d\n", strpbrk(s,
                                       " ,") - s,
           strpbrk(s,
                   "xyz") == NULL);
    printf("memchr %td %d\n", (const char*)memchr(s,
                                                  'w',
                                                  12) - s,
           memchr(s,
                  'w',
                  5) == NULL);
    printf("memcmp %d %d\n", memcmp("ab\x80",
                                    "ab\x01",
                                    3) > 0,
           memcmp("abc",
                  "abc",
                  3) == 0);

    strcpy(text,
           "0123456789");
    memmove(text + 2,
            text,
            6);
    printf("memmove up [%s]\n",
           text);
    memmove(text,
            text + 4,
            5);
    printf("memmove down [%s]\n",
           text);

    memset(text,
           'z',
           sizeof(text));
    strncpy(text,
            "ab",
            5);
    printf("strncpy %d %d %d %c\n", text[2] == '\0', text[3] == '\0',
           text[4] == '\0', text[5]);

    return;
}

static
void
d_check_classes(void)
{
    printf("== classes\n");

    for (int c = 0; c < 128; ++c)
    {
        const int bits = (isdigit(c) ? 1 : 0) | (isxdigit(c) ? 2 : 0) |
                         (isalpha(c) ? 4 : 0) | (isalnum(c) ? 8 : 0) |
                         (isspace(c) ? 16 : 0) | (isupper(c) ? 32 : 0) |
                         (islower(c) ? 64 : 0) | (isprint(c) ? 128 : 0) |
                         (ispunct(c) ? 256 : 0) | (isgraph(c) ? 512 : 0) |
                         (iscntrl(c) ? 1024 : 0) | (isblank(c) ? 2048 : 0);

        printf("%03x%c",
               bits,
               ((c % 16) == 15) ? '\n' : ' ');
    }

    printf("toupper %c%c%c tolower %c%c%c\n", toupper('a'), toupper('Z'),
           toupper('1'), tolower('A'), tolower('z'), tolower('!'));

    return;
}

/**
 * @brief Prints what strtoll and strtoull make of a text.
 *
 * @param[in] _text  the text.
 * @param[in] _base  the base.
 */
static
void
d_check_one_integer(
    const char* _text,
    int         _base
)
{
    char* end = NULL;

    errno = 0;
    const long long ll = strtoll(_text,
                                 &end,
                                 _base);
    const int       e1 = errno;
    const long      ending1 = (long)(end - _text);

    errno = 0;
    const unsigned long long ull = strtoull(_text,
                                            &end,
                                            _base);
    const int                e2  = errno;

    printf("%-26s base %2d: %lld %td %s | %llu %td %s\n", _text, _base, ll,
           (ptrdiff_t)ending1, d_check_errno_name(e1), ull,
           end - _text, d_check_errno_name(e2));

    return;
}

static
void
d_check_numbers(void)
{
    printf("== numbers\n");

    d_check_one_integer("42",
                        10);
    d_check_one_integer("  -17xyz",
                        10);
    d_check_one_integer("+0x1fz",
                        16);
    d_check_one_integer("0x1f",
                        0);
    d_check_one_integer("0755",
                        0);
    d_check_one_integer("0x",
                        16);
    d_check_one_integer("zz",
                        36);
    d_check_one_integer("",
                        10);
    d_check_one_integer("-",
                        10);
    d_check_one_integer("9223372036854775807",
                        10);
    d_check_one_integer("9223372036854775808",
                        10);
    d_check_one_integer("-9223372036854775808",
                        10);
    d_check_one_integer("-9223372036854775809",
                        10);
    d_check_one_integer("18446744073709551615",
                        10);
    d_check_one_integer("18446744073709551616",
                        10);
    d_check_one_integer("-1",
                        10);

    const char* reals[] = { "3.25", "  -0.1e-3x", "1e400", "1e-400", "0x1.8p1",
                            "inf", "-Infinity", "nan", ".5", "5.", "abc" };

    for (size_t i = 0; i < sizeof(reals) / sizeof(reals[0]); ++i)
    {
        char* end = NULL;

        errno = 0;
        const double v = strtod(reals[i],
                                &end);

        printf("strtod %-26s %.17g %td %s\n", reals[i], v, end - reals[i],
               d_check_errno_name(errno));
    }

    printf("abs %d %d labs %ld\n",
           abs(-5),
           abs(5),
           labs(-7L));

    return;
}

static
void
d_check_memory(void)
{
    printf("== memory\n");

    // blocks freed and taken again, their contents kept
    char* blocks[64];

    for (int i = 0; i < 64; ++i)
    {
        blocks[i] = (char*)malloc((size_t)(i * 37 + 1));
        memset(blocks[i],
               'a' + (i % 26),
               (size_t)(i * 37 + 1));
    }

    for (int i = 0; i < 64; i += 2)
    {
        free(blocks[i]);
    }

    int kept = 1;

    for (int i = 1; i < 64; i += 2)
    {
        for (int j = 0; j < i * 37 + 1; ++j)
        {
            kept = kept && (blocks[i][j] == 'a' + (i % 26));
        }
    }

    printf("kept after frees %d\n",
           kept);

    char* grown = (char*)malloc(10);

    memcpy(grown,
           "abcdefghi",
           10);
    grown = (char*)realloc(grown,
                           100000);
    printf("realloc kept [%s]\n",
           grown);
    free(grown);

    for (int i = 1; i < 64; i += 2)
    {
        free(blocks[i]);
    }

    unsigned char* zeros = (unsigned char*)calloc(1000,
                                                  3);
    int            all   = 1;

    for (int i = 0; i < 3000; ++i)
    {
        all = all && (zeros[i] == 0u);
    }

    printf("calloc zeros %d\n",
           all);
    free(zeros);

    // aligned blocks, freed and taken again
    const size_t alignments[] = { 1, 16, 32, 64, 256, 4096, 65536 };

    for (size_t i = 0; i < sizeof(alignments) / sizeof(alignments[0]); ++i)
    {
        void* a = aligned_alloc(alignments[i],
                                alignments[i] * 3u);
        void* b = malloc(24);

        printf("aligned_alloc %6zu: %d\n", alignments[i],
               (a != NULL) && (((uintptr_t)a % alignments[i]) == 0u));
        memset(a,
               1,
               alignments[i] * 3u);
        free(a);
        free(b);
    }

    // sizes no block can hold, each with errno read after the call (an
    // argument list's order is the compiler's)
    volatile size_t most    = (size_t)-1;
    void*           refused = NULL;

    errno   = 0;
    refused = malloc(most);
    printf("malloc(SIZE_MAX) %d %s\n", refused == NULL,
           d_check_errno_name(errno));
    errno   = 0;
    refused = malloc(most - 8u);
    printf("malloc(SIZE_MAX - 8) %d %s\n", refused == NULL,
           d_check_errno_name(errno));
    errno   = 0;
    refused = calloc(most / 2u,
                     4u);
    printf("calloc wraps %d %s\n", refused == NULL,
           d_check_errno_name(errno));
    errno   = 0;
    refused = aligned_alloc(3,
                            8);
    printf("aligned_alloc(3) %d %s\n", refused == NULL,
           d_check_errno_name(errno));

    return;
}

static
void
d_check_environment(void)
{
    const char* value = getenv("D_WASM_CHECK_LONG");
    const char* again = getenv("D_WASM_CHECK_UNSET");
    int         all   = (value != NULL);

    printf("== environment\n");

    for (size_t i = 0; all && (value[i] != '\0'); ++i)
    {
        all = (value[i] == 'x');
    }

    printf("long value %zu, all x %d\n", (value != NULL) ? strlen(value) : 0u,
           all);
    printf("unset %d\n",
           again == NULL);

    return;
}

static
void
d_check_streams(void)
{
    printf("== streams\n");

    int r1 = fputc('A',
                   stdout);
    int r2 = putc('B',
                  stdout);
    int r3 = putchar('\n');

    printf("fputc %d putc %d putchar %d\n",
           r1,
           r2,
           r3);
    printf("fputs %d\n",
           fputs("a line from fputs\n",
                 stdout) >= 0);
    printf("puts %d\n",
           puts("a line from puts") >= 0);
    printf("fwrite %zu\n",
           fwrite("abcdef",
                  2,
                  3,
                  stdout));
    printf("\nfwrite none %zu\n",
           fwrite("abc",
                  0,
                  3,
                  stdout));
    printf("fflush %d ferror %d\n",
           fflush(stdout),
           ferror(stdout));
    printf("fprintf %d\n",
           fprintf(stdout,
                   "%s-%d|",
                   "x",
                   5));
    printf("\nprintf counts %d\n",
           printf("%s",
                  ""));

    // a text longer than any buffer the stream holds
    char long_text[3000];

    memset(long_text,
           'y',
           sizeof(long_text) - 1u);
    long_text[sizeof(long_text) - 1u] = '\0';
    printf("long printf %d\n",
           printf("%s\n",
                  long_text));

    fprintf(stderr,
            "to standard error %d\n",
            7);

    return;
}

/**
 * @brief qsort's comparison by key alone.
 *
 * @param[in] _a  the first element.
 * @param[in] _b  the second.
 * @return less than, equal to or greater than 0, as the first key is below, at
 *         or above the second.
 *
 * By key; equal keys are not compared further, so that a stable sort's order
 * and any other's can differ only among equals.
 */
static
int
d_check_by_key(
    const void* _a,
    const void* _b
)
{
    const unsigned a = ((const unsigned*)_a)[0];
    const unsigned b = ((const unsigned*)_b)[0];

    return (a > b) - (a < b);
}

static
void
d_check_sorting(void)
{
    static unsigned records[3001][2];
    unsigned        state  = 12345u;
    unsigned        hash   = 0u;  // 32 bits in both builds
    int             sorted = 1;

    printf("== sorting\n");

    // unique keys: a multiplier the count is prime to
    for (unsigned i = 0; i < 3001u; ++i)
    {
        records[i][0] = (i * 1543u) % 3001u;
        state         = state * 1103515245u + 12345u;
        records[i][1] = state >> 8;
    }

    qsort(records,
          3001u,
          sizeof(records[0]),
          d_check_by_key);

    for (unsigned i = 0; i < 3001u; ++i)
    {
        sorted = sorted && (records[i][0] == i);
        hash   = hash * 31u + records[i][1];
    }

    printf("qsort sorted %d, payloads %u\n",
           sorted,
           hash % 1000003u);

    const unsigned present[2] = { 1500u, 0u };
    const unsigned absent[2]  = { 3001u, 0u };
    const unsigned (*found)[2] = (const unsigned (*)[2])bsearch(
        present, records, 3001u, sizeof(records[0]), d_check_by_key);

    printf("bsearch found %u, absent %d, empty %d\n",
           (found != NULL) ? (*found)[0] : 0u,
           bsearch(absent, records, 3001u, sizeof(records[0]),
                   d_check_by_key) == NULL,
           bsearch(present, records, 0u, sizeof(records[0]),
                   d_check_by_key) == NULL);

    qsort(records,
          1u,
          sizeof(records[0]),
          d_check_by_key);
    qsort(records,
          0u,
          sizeof(records[0]),
          d_check_by_key);

    char text[64];
    int  n = sprintf(text,
                     "%s-%05d-%.2f",
                     "sprintf",
                     42,
                     2.5);

    printf("sprintf [%s] %d\n",
           text,
           n);

    return;
}

static
void
d_check_files(void)
{
    const char* name = getenv("D_WASM_CHECK_FILE");
    FILE*       file = (name != NULL) ? fopen(name,
                                              "rb") : NULL;
    char        line[64];
    char        block[700];
    long        count = 0;
    int         c     = 0;

    printf("== files\n");

    if (file == NULL)
    {
        printf("no file to read\n");

        return;
    }

    // a byte at a time, through every read-ahead buffer
    unsigned sum = 0u;  // 32 bits in both builds

    while ((c = fgetc(file)) != EOF)
    {
        sum = sum * 33u + (unsigned)c;
        ++count;
    }

    printf("fgetc %ld bytes, sum %u, feof %d ferror %d\n", count,
           sum % 1000003u, feof(file) != 0, ferror(file) != 0);

    // each call its own statement: an argument list's order is the
    // compiler's
    long place = 0;
    int  r1    = 0;
    int  r2    = 0;

    rewind(file);
    place = ftell(file);
    printf("rewound: feof %d ftell %ld\n",
           feof(file) != 0,
           place);

    for (int i = 0; i < 3; ++i)
    {
        const char* got_line = fgets(line,
                                     sizeof(line),
                                     file);

        printf("fgets [%s]",
               got_line);
    }

    const char* part = fgets(line,
                             8,
                             file);

    printf("short fgets [%s]\n",
           part);
    place = ftell(file);
    printf("ftell %ld\n",
           place);

    const int got = fgetc(file);

    r1    = ungetc(got,
                   file) == got;
    r2    = fgetc(file) == got;
    place = ftell(file);
    printf("ungetc %d, again %d, ftell %ld\n",
           r1,
           r2,
           place);
    r1    = ungetc(got,
                   file) == got;
    place = ftell(file);
    printf("ungetc then ftell: %d %ld\n",
           r1,
           place);

    const size_t read = fread(block,
                              1,
                              sizeof(block),
                              file);

    place = ftell(file);
    printf("fread %zu, from '%c', ftell %ld\n",
           read,
           block[0],
           place);
    r1    = fseek(file,
                  100L,
                  SEEK_SET);
    place = ftell(file);
    printf("fseek set %d ftell %ld\n",
           r1,
           place);
    r1    = fseek(file,
                  -40L,
                  SEEK_CUR);
    place = ftell(file);
    printf("fseek cur %d ftell %ld\n",
           r1,
           place);
    r1    = fseek(file,
                  -10L,
                  SEEK_END);
    place = ftell(file);
    printf("fseek end %d ftell %ld\n",
           r1,
           place);
    part = fgets(line,
                 sizeof(line),
                 file);
    printf("the last ten [%s]\n",
           part);
    r1 = fgets(line,
               sizeof(line),
               file) == NULL;
    printf("past the end: fgets %d feof %d\n",
           r1,
           feof(file) != 0);
    r1 = fseek(file,
               100000L,
               SEEK_SET);
    r2 = fgetc(file) == EOF;
    printf("fseek past the end %d, fgetc %d\n",
           r1,
           r2);
    r1 = fseek(file,
               -1L,
               SEEK_SET) != 0;
    printf("fseek before the start %d\n",
           r1);
    printf("fclose %d\n",
           fclose(file));

    errno = 0;

    FILE* missing = fopen("d_wasm_check_no_such_file",
                          "r");
    const int missing_errno = errno;

    printf("missing: %d %s\n", missing == NULL,
           d_check_errno_name(missing_errno));

    return;
}

int
main(void)
{
    d_check_formatting();
    d_check_strings();
    d_check_classes();
    d_check_numbers();
    d_check_memory();
    d_check_environment();
    d_check_streams();
    d_check_sorting();
    d_check_files();
    printf("== end\n");

    return 0;
}
