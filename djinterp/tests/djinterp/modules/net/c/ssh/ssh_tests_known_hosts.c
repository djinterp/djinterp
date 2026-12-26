/*******************************************************************************
* djinterp [net]                                         ssh_tests_known_hosts.c
*
* Tests of ssh_known_hosts.h: which hosts a known_hosts line names, what its
* key says of the one a server presented, and how a key is recorded.
*   Each check writes the file it is about, a new one in the directory
* c/filesys gives for temporary files, and removes it. The answers expected are
* OpenSSH's own - ssh-keygen -F gave them, and ssh-keygen -H made the hashed
* lines - but for a host recorded with a key of another type, which is CHANGED
* here (ssh_known_hosts.h, 1.1.1).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ssh/ssh_tests_known_hosts.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./ssh_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // FILE, fclose, fread, fwrite, snprintf
#include <string.h>   // memcmp, memcpy, memset, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_close_fd
#include "../../../../../../inc/djinterp/c/filesys/file_dir.h"   // d_dir_entry_path
#include "../../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../../inc/djinterp/c/filesys/file_ops.h"   // d_file_remove
#include "../../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_dir_temp, d_file_temp_create
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_known_hosts.h"  // d_ssh_known_hosts_*
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


// D_INTERNAL_TESTS_SSH_KEY_A
//   constant: a line's type and key for the key every check presents.
#define D_INTERNAL_TESTS_SSH_KEY_A                                             \
    "ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAI"                                    \
    "AECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8g"

// D_INTERNAL_TESTS_SSH_KEY_B
//   constant: another key of the same type.
#define D_INTERNAL_TESTS_SSH_KEY_B                                             \
    "ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAI"                                    \
    "CEiIyQlJicoKSorLC0uLzAxMjM0NTY3ODk6Ozw9Pj9A"

// D_INTERNAL_TESTS_SSH_KEY_RSA
//   constant: a key of another type.
#define D_INTERNAL_TESTS_SSH_KEY_RSA                                           \
    "ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAAAIQ"                                   \
    "DBAgMEBQYHCAkKCwwNDg8QERITFBUWFxgZGhscHR4fIA=="

// D_INTERNAL_TESTS_SSH_HASHED
//   constant: the hosts field ssh-keygen -H made of host.example.
#define D_INTERNAL_TESTS_SSH_HASHED                                            \
    "|1|XTi89dkagD+qYJ33EousBCSSQuo=|O/PN1oltol8kbhkrPmSveyyqHRs="

// D_INTERNAL_TESTS_SSH_HASHED_PORT
//   constant: the one it made of [host.example]:2222.
#define D_INTERNAL_TESTS_SSH_HASHED_PORT                                       \
    "|1|Xl0pADRk03YmxQU+MqIYuVUdowU=|UksfQ78qN2d8Qs7NWQsX8SnWQLE="

// file-local sizes
enum
{
    D_INTERNAL_TESTS_SSH_PATH_MAX = 1024,  // longest temporary path
    D_INTERNAL_TESTS_SSH_BLOB     = 51     // an Ed25519 key's blob
};

// dj_tests_ssh_hosts_row
//   struct: a line's hosts field, a host, and what looking it up says.
struct dj_tests_ssh_hosts_row
{
    const char*            hosts;
    const char*            host;
    unsigned int           port;
    enum dj_ssh_host_match match;
};

// dj_tests_ssh_verdict_row
//   struct: what a file is, its text, and what it says of host.example and
// its key.
struct dj_tests_ssh_verdict_row
{
    const char*            what;
    const char*            text;
    enum dj_ssh_host_match match;
};

/**
 * @brief The blob of D_INTERNAL_TESTS_SSH_KEY_A, the key every check presents.
 *
 * @param[out] _blob  receives its D_INTERNAL_TESTS_SSH_BLOB bytes.
 */
static
void
d_tests_ssh_key_blob(
    unsigned char* _blob
)
{
    static const char HEAD[] = "\0\0\0\013ssh-ed25519\0\0\0\040";

    memcpy(_blob,
           HEAD,
           sizeof(HEAD) - 1u);

    // the key itself: the bytes 1 to 32
    for (unsigned char i = 0u; i < 32u; ++i)
    {
        _blob[sizeof(HEAD) - 1u + i] = (unsigned char)(i + 1u);
    }

    return;
}

/**
 * @brief Claims a new file in the directory for temporary files, and writes a
 *        text to it.
 *
 * @param[out] _path  receives the path, of D_INTERNAL_TESTS_SSH_PATH_MAX
 *                    bytes; empty on failure.
 * @param[in]  _text  the text.
 * @param[in]  _size  its length.
 * @return true when written; false otherwise.
 */
static
bool
d_tests_ssh_hosts_file(
    char*       _path,
    const char* _text,
    size_t      _size
)
{
    char base[D_INTERNAL_TESTS_SSH_PATH_MAX] = { 0 };

    _path[0] = '\0';

    if ( (d_dir_temp(base,
                     sizeof(base)) == NULL)  ||
         (d_dir_entry_path(_path,
                           D_INTERNAL_TESTS_SSH_PATH_MAX,
                           base,
                           "djsshXXXXXX") == NULL) )
    {
        return false;
    }

    const int descriptor = d_file_temp_create(_path);

    if (descriptor < 0)
    {
        _path[0] = '\0';

        return false;
    }

    (void)d_file_close_fd(descriptor);

    FILE* const stream = d_file_open_stream(_path,
                                            "wb");

    if (!stream)
    {
        return false;
    }

    const size_t written = fwrite(_text,
                                  1u,
                                  _size,
                                  stream);

    return ( (fclose(stream) == 0) &&
             (written == _size) );
}

/**
 * @brief Whether a file holds a text and nothing else.
 *
 * @param[in] _path  the file.
 * @param[in] _text  the text.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_ssh_hosts_holds(
    const char* _path,
    const char* _text
)
{
    char        read[1024] = { 0 };
    FILE* const stream     = d_file_open_stream(_path,
                                                "rb");

    if (!stream)
    {
        return false;
    }

    const size_t got = fread(read,
                             1u,
                             sizeof(read) - 1u,
                             stream);

    return ( (fclose(stream) == 0)   &&
             (got == strlen(_text))  &&
             (memcmp(read,
                     _text,
                     got) == 0) );
}

/**
 * @brief What a file of a text says of a host and the key every check presents.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its length.
 * @param[in] _host  the host.
 * @param[in] _port  its port.
 * @param[in] _want  the verdict expected.
 * @return true when the file read and the verdict was `_want`; false otherwise.
 */
static
bool
d_tests_ssh_hosts_say(
    const char*            _text,
    size_t                 _size,
    const char*            _host,
    unsigned int           _port,
    enum dj_ssh_host_match _want
)
{
    char                   path[D_INTERNAL_TESTS_SSH_PATH_MAX] = { 0 };
    unsigned char          blob[D_INTERNAL_TESTS_SSH_BLOB]     = { 0 };
    enum dj_ssh_host_match match                               =
        (_want == D_SSH_HOST_KNOWN) ? D_SSH_HOST_UNKNOWN : D_SSH_HOST_KNOWN;

    d_tests_ssh_key_blob(blob);

    const bool said =
        ( (d_tests_ssh_hosts_file(path,
                                  _text,
                                  _size))                &&
          (d_ssh_known_hosts_check(path,
                                   _host,
                                   _port,
                                   blob,
                                   sizeof(blob),
                                   &match) == D_SSH_OK)  &&
          (match == _want) );

    if (path[0] != '\0')
    {
        (void)d_file_remove(path);
    }

    return said;
}

/*
d_tests_ssh_known_hosts_names
  Hosts a line names.
  Tests the following:
  - a name alone and in a comma list, without regard to case, and only whole
  - '*' for any run and '?' for one character; a name after '!' takes the host
    out of the line wherever it stands, and names nothing by itself
  - a port other than 22 as [host]:port, a plain name being port 22's alone
  - a hashed name, of either form, and one that is no hash naming nothing
*/
bool
d_tests_ssh_known_hosts_names(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_ssh_hosts_row ROWS[] =
    {
        { "host.example",         "host.example",  22u,   D_SSH_HOST_KNOWN },
        { "HOST.Example",         "host.EXAMPLE",  22u,   D_SSH_HOST_KNOWN },
        { "a,host.example,b",     "host.example",  22u,   D_SSH_HOST_KNOWN },
        { "host.example",         "host.exampl",   22u,   D_SSH_HOST_UNKNOWN },
        { "host.example",         "host.examples", 22u,   D_SSH_HOST_UNKNOWN },
        { "::1",                  "::1",           22u,   D_SSH_HOST_KNOWN },
        { "*.example",            "host.example",  22u,   D_SSH_HOST_KNOWN },
        { "*.example",            "example",       22u,   D_SSH_HOST_UNKNOWN },
        { "*o*.ex*e",             "host.example",  22u,   D_SSH_HOST_KNOWN },
        { "ho?t.example",         "host.example",  22u,   D_SSH_HOST_KNOWN },
        { "host?.example",        "host.example",  22u,   D_SSH_HOST_UNKNOWN },
        { "*,!host.example",      "host.example",  22u,   D_SSH_HOST_UNKNOWN },
        { "!host.example,*",      "host.example",  22u,   D_SSH_HOST_UNKNOWN },
        { "*,!host.example",      "other.example", 22u,   D_SSH_HOST_KNOWN },
        { "!other.example",       "host.example",  22u,   D_SSH_HOST_UNKNOWN },
        { "host.example",         "host.example",  2222u, D_SSH_HOST_UNKNOWN },
        { "[host.example]:2222",  "host.example",  2222u, D_SSH_HOST_KNOWN },
        { "[host.example]:2222",  "host.example",  22u,   D_SSH_HOST_UNKNOWN },
        { "[host.example]:2222",  "host.example",  2223u, D_SSH_HOST_UNKNOWN },
        { "[*.example]:2222",     "host.example",  2222u, D_SSH_HOST_KNOWN },
        { "*",                    "host.example",  2222u, D_SSH_HOST_KNOWN },
        { D_INTERNAL_TESTS_SSH_HASHED,
                                  "Host.example",  22u,   D_SSH_HOST_KNOWN },
        { D_INTERNAL_TESTS_SSH_HASHED,
                                  "host.example",  2222u, D_SSH_HOST_UNKNOWN },
        { D_INTERNAL_TESTS_SSH_HASHED,
                                  "other.example", 22u,   D_SSH_HOST_UNKNOWN },
        { D_INTERNAL_TESTS_SSH_HASHED_PORT,
                                  "host.example",  2222u, D_SSH_HOST_KNOWN },
        { "|1|host|example",      "host.example",  22u,   D_SSH_HOST_UNKNOWN },
        { "|2|host.example",      "host.example",  22u,   D_SSH_HOST_UNKNOWN }
    };
    char text[256] = { 0 };
    bool result    = true;

    // a line of each hosts field, with the key presented
    for (size_t i = 0u; i < (sizeof(ROWS) / sizeof(ROWS[0])); ++i)
    {
        const int length = snprintf(text,
                                    sizeof(text),
                                    "%s %s\n",
                                    ROWS[i].hosts,
                                    D_INTERNAL_TESTS_SSH_KEY_A);

        result = D_TESTS_NET_ASSERT(
                     (length > 0) &&
                         d_tests_ssh_hosts_say(text,
                                               (size_t)length,
                                               ROWS[i].host,
                                               ROWS[i].port,
                                               ROWS[i].match),
                     "known hosts' names",
                     ROWS[i].hosts,
                     _suite) && result;
    }

    return result;
}

/*
d_tests_ssh_known_hosts_verdicts
  Verdicts on a key.
  Tests the following:
  - no line for the host is UNKNOWN; one with another key, of the same type or
    of another, is CHANGED; and one with the key KNOWN, wherever it stands
  - @revoked on the key outranks a line that records it, before it or after,
    but only for the hosts it names, and says nothing of another key
  - @cert-authority, an unknown marker, a comment, a blank line, a type that is
    not the key's own, a key that is no base64, and a line cut short are passed
  - blanks before a line and between its fields, a comment after it, CR LF, and
    a last line with no end
*/
bool
d_tests_ssh_known_hosts_verdicts(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_ssh_verdict_row ROWS[] =
    {
        { "an empty file",
          "",
          D_SSH_HOST_UNKNOWN },
        { "the key",
          "host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_KNOWN },
        { "another key",
          "host.example " D_INTERNAL_TESTS_SSH_KEY_B "\n",
          D_SSH_HOST_CHANGED },
        { "a key of another type",
          "host.example " D_INTERNAL_TESTS_SSH_KEY_RSA "\n",
          D_SSH_HOST_CHANGED },
        { "another host's key",
          "other.example " D_INTERNAL_TESTS_SSH_KEY_B "\n",
          D_SSH_HOST_UNKNOWN },
        { "another key, then the key",
          "host.example " D_INTERNAL_TESTS_SSH_KEY_B "\n"
          "host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_KNOWN },
        { "the key revoked",
          "@revoked host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_REVOKED },
        { "the key, then revoked",
          "host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n"
          "@revoked * " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_REVOKED },
        { "the key revoked, then recorded",
          "@revoked * " D_INTERNAL_TESTS_SSH_KEY_A "\n"
          "host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_REVOKED },
        { "the key revoked for another host",
          "@revoked other.example " D_INTERNAL_TESTS_SSH_KEY_A "\n"
          "host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_KNOWN },
        { "another key revoked",
          "@revoked host.example " D_INTERNAL_TESTS_SSH_KEY_B "\n",
          D_SSH_HOST_UNKNOWN },
        { "an authority's key",
          "@cert-authority * " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_UNKNOWN },
        { "a marker unheard of",
          "@marked host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n",
          D_SSH_HOST_UNKNOWN },
        { "a comment and blank lines",
          "#host.example " D_INTERNAL_TESTS_SSH_KEY_A "\n\n \t\n",
          D_SSH_HOST_UNKNOWN },
        { "a type not the key's own",
          "host.example ssh-rsa AAAAC3NzaC1lZDI1NTE5AAAA"
          "IAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8g\n",
          D_SSH_HOST_UNKNOWN },
        { "a key that is no base64",
          "host.example ssh-ed25519 A*A=\n",
          D_SSH_HOST_UNKNOWN },
        { "a type and no key",
          "host.example ssh-ed25519\n",
          D_SSH_HOST_UNKNOWN },
        { "a host and nothing more",
          "host.example\n",
          D_SSH_HOST_UNKNOWN },
        { "blanks, a comment and CR LF",
          " \t host.example  " D_INTERNAL_TESTS_SSH_KEY_A
          "\ta comment\r\n",
          D_SSH_HOST_KNOWN },
        { "CR LF, and a line after it",
          "host.example\t" D_INTERNAL_TESTS_SSH_KEY_A "\r\n"
          "other.example " D_INTERNAL_TESTS_SSH_KEY_B,
          D_SSH_HOST_KNOWN },
        { "a last line with no end",
          "host.example " D_INTERNAL_TESTS_SSH_KEY_A,
          D_SSH_HOST_KNOWN }
    };
    bool result = true;

    // each file whole, asked of the one host
    for (size_t i = 0u; i < (sizeof(ROWS) / sizeof(ROWS[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(d_tests_ssh_hosts_say(ROWS[i].text,
                                                          strlen(ROWS[i].text),
                                                          "host.example",
                                                          22u,
                                                          ROWS[i].match),
                                    "known hosts' verdicts",
                                    ROWS[i].what,
                                    _suite) && result;
    }

    return result;
}

/**
 * @brief What looking the key up in a file answers, and the verdict it leaves.
 *
 * @param[in] _path   the file.
 * @param[in] _host   the host.
 * @param[in] _port   its port.
 * @param[in] _want   the status expected.
 * @return true when the status was `_want` and the verdict UNKNOWN; false
 *         otherwise.
 */
static
bool
d_tests_ssh_hosts_answer(
    const char*       _path,
    const char*       _host,
    unsigned int      _port,
    enum dj_ssh_error _want
)
{
    unsigned char          blob[D_INTERNAL_TESTS_SSH_BLOB] = { 0 };
    enum dj_ssh_host_match match                           = D_SSH_HOST_KNOWN;

    d_tests_ssh_key_blob(blob);

    return ( (d_ssh_known_hosts_check(_path,
                                      _host,
                                      _port,
                                      blob,
                                      sizeof(blob),
                                      &match) == _want) &&
             (match == D_SSH_HOST_UNKNOWN) );
}

/**
 * @brief What a file whose first line is of a length, its host's own second,
 *        answers.
 *
 * @param[in] _length  the first line's length, a comment's.
 * @param[in] _want    the status expected: D_SSH_OK means the second line is
 *                     read too.
 * @return true when it was; false otherwise.
 */
static
bool
d_tests_ssh_hosts_long(
    size_t            _length,
    enum dj_ssh_error _want
)
{
    static char            text[20000]                         = { 0 };
    static const char      LINE[]                              =
        "\nhost.example " D_INTERNAL_TESTS_SSH_KEY_A "\n";
    char                   path[D_INTERNAL_TESTS_SSH_PATH_MAX] = { 0 };
    unsigned char          blob[D_INTERNAL_TESTS_SSH_BLOB]     = { 0 };
    enum dj_ssh_host_match match                               =
        D_SSH_HOST_REVOKED;

    d_tests_ssh_key_blob(blob);
    memset(text,
           '#',
           _length);
    memcpy(text + _length,
           LINE,
           sizeof(LINE) - 1u);

    const bool answered =
        ( (d_tests_ssh_hosts_file(path,
                                  text,
                                  _length + sizeof(LINE) - 1u))  &&
          (d_ssh_known_hosts_check(path,
                                   "host.example",
                                   22u,
                                   blob,
                                   sizeof(blob),
                                   &match) == _want)             &&
          (match == ((_want == D_SSH_OK) ? D_SSH_HOST_KNOWN
                                         : D_SSH_HOST_UNKNOWN)) );

    if (path[0] != '\0')
    {
        (void)d_file_remove(path);
    }

    return answered;
}

/*
d_tests_ssh_known_hosts_refusals
  Files and hosts refused.
  Tests the following:
  - a file that is not there records nothing; one with a line of more than
    16 KiB is an error, whatever follows it, and one of 16 KiB is read
  - a host with a blank or a character a line reserves, an empty one, and one
    longer than any name are malformed; no path, no host, no key, no verdict
    to write and no port are invalid arguments
  - every failure leaves the verdict UNKNOWN
*/
bool
d_tests_ssh_known_hosts_refusals(
    struct dj_test_suite* _suite
)
{
    static const char* const HOSTS[] =
    {
        "", "a b", "a,b", "*", "h?st", "!host", "[host]", "a|b", "a#b",
        "@revoked", "caf\303\251"
    };
    static const char        NONE[]   = "djinterp-no-such-directory/known_hosts";
    unsigned char            blob[1]  = { 0u };
    char                     far[300] = { 0 };
    enum dj_ssh_host_match   match    = D_SSH_HOST_KNOWN;
    bool                     result   = true;

    memset(far,
           'a',
           sizeof(far) - 1u);

    result = D_TESTS_NET_ASSERT(d_tests_ssh_hosts_answer(NONE,
                                                         "host.example",
                                                         22u,
                                                         D_SSH_OK),
                                "known hosts' refusals",
                                "a file that is not there records nothing",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_tests_ssh_hosts_long(16384u,
                                         D_SSH_OK)) &&
                     (d_tests_ssh_hosts_long(16385u,
                                             D_SSH_ERROR_KNOWN_HOSTS)),
                 "known hosts' refusals",
                 "a line of 16 KiB is read, and one longer is an error",
                 _suite) && result;

    // a host that could be read as something else than its name
    for (size_t i = 0u; i < (sizeof(HOSTS) / sizeof(HOSTS[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_tests_ssh_hosts_answer(NONE,
                                              HOSTS[i],
                                              22u,
                                              D_SSH_ERROR_MALFORMED),
                     "known hosts' refusals",
                     "no host's name",
                     _suite) && result;
    }

    result = D_TESTS_NET_ASSERT(
                 (d_tests_ssh_hosts_answer(NONE,
                                           far,
                                           22u,
                                           D_SSH_ERROR_MALFORMED))             &&
                     (d_tests_ssh_hosts_answer(NONE,
                                               "h",
                                               0u,
                                               D_SSH_ERROR_INVALID_ARGUMENT))  &&
                     (d_tests_ssh_hosts_answer(NONE,
                                               "h",
                                               65536u,
                                               D_SSH_ERROR_INVALID_ARGUMENT))  &&
                     (d_tests_ssh_hosts_answer(NULL,
                                               "h",
                                               22u,
                                               D_SSH_ERROR_INVALID_ARGUMENT))  &&
                     (d_tests_ssh_hosts_answer(NONE,
                                               NULL,
                                               22u,
                                               D_SSH_ERROR_INVALID_ARGUMENT)),
                 "known hosts' refusals",
                 "too long a name, no such port, and no path or host",
                 _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_ssh_known_hosts_check(NONE,
                                          "h",
                                          22u,
                                          blob,
                                          0u,
                                          &match) ==
                      D_SSH_ERROR_INVALID_ARGUMENT)  &&
                     (match == D_SSH_HOST_UNKNOWN)   &&
                     (d_ssh_known_hosts_check(NONE,
                                              "h",
                                              22u,
                                              blob,
                                              sizeof(blob),
                                              NULL) ==
                          D_SSH_ERROR_INVALID_ARGUMENT),
                 "known hosts' refusals",
                 "an empty key, and nowhere to write the verdict",
                 _suite) && result;

    return result;
}

/**
 * @brief Whether recording a host in a file as a name in clear leaves it with a
 *        text and nothing else.
 *
 * @param[in] _before  what the file holds first.
 * @param[in] _host    the host.
 * @param[in] _port    its port.
 * @param[in] _after   what it should hold then.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_ssh_hosts_added(
    const char*  _before,
    const char*  _host,
    unsigned int _port,
    const char*  _after
)
{
    char          path[D_INTERNAL_TESTS_SSH_PATH_MAX] = { 0 };
    unsigned char blob[D_INTERNAL_TESTS_SSH_BLOB]     = { 0 };

    d_tests_ssh_key_blob(blob);

    const bool added = ( (d_tests_ssh_hosts_file(path,
                                                 _before,
                                                 strlen(_before)))   &&
                         (d_ssh_known_hosts_add(path,
                                                _host,
                                                _port,
                                                blob,
                                                sizeof(blob),
                                                false) == D_SSH_OK)  &&
                         (d_tests_ssh_hosts_holds(path,
                                                  _after)) );

    if (path[0] != '\0')
    {
        (void)d_file_remove(path);
    }

    return added;
}

/**
 * @brief Whether a host recorded hashed, in a file that is made for it, is
 *        found again, no other is, and its name cannot be read there.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_tests_ssh_hosts_hashed(void)
{
    char          path[D_INTERNAL_TESTS_SSH_PATH_MAX] = { 0 };
    unsigned char blob[D_INTERNAL_TESTS_SSH_BLOB]     = { 0 };
    char          text[256]                           = { 0 };

    d_tests_ssh_key_blob(blob);

    // claimed for its name, and gone again before it is recorded in
    if ( (!d_tests_ssh_hosts_file(path,
                                  "",
                                  0u)) ||
         (d_file_remove(path) != 0) )
    {
        return false;
    }

    enum dj_ssh_host_match known = D_SSH_HOST_UNKNOWN;
    enum dj_ssh_host_match other = D_SSH_HOST_KNOWN;
    bool                   held  = ( (d_ssh_known_hosts_add(
                                          path,
                                          "host.example",
                                          2222u,
                                          blob,
                                          sizeof(blob),
                                          true) == D_SSH_OK)      &&
                                     (d_ssh_known_hosts_check(
                                          path,
                                          "host.example",
                                          2222u,
                                          blob,
                                          sizeof(blob),
                                          &known) == D_SSH_OK)    &&
                                     (d_ssh_known_hosts_check(
                                          path,
                                          "host.example",
                                          22u,
                                          blob,
                                          sizeof(blob),
                                          &other) == D_SSH_OK)    &&
                                     (known == D_SSH_HOST_KNOWN)  &&
                                     (other == D_SSH_HOST_UNKNOWN) );
    FILE* const            stream = d_file_open_stream(path,
                                                       "rb");
    size_t                 got    = 0u;

    // the text itself: a hash, with the name nowhere in it
    if (stream)
    {
        got = fread(text,
                    1u,
                    sizeof(text) - 1u,
                    stream);
        (void)fclose(stream);
    }

    held = ( (held)              &&
             (got > 0u)          &&
             (strncmp(text,
                      "|1|",
                      3u) == 0)  &&
             (strstr(text,
                     "host.example") == NULL) );
    (void)d_file_remove(path);

    return held;
}

/*
d_tests_ssh_known_hosts_added
  Recording a key.
  Tests the following:
  - a line of the host, lowercased, the key's type and the key, after what the
    file held, on a line of its own even where the last one had no end; with
    another port as [host]:port
  - hashed, the host is found again, and is not to be read in the file, which
    is made when it is not there
  - a key that is none, a host that is no name, and a file that cannot be made
    are refused; each verdict has its name
*/
bool
d_tests_ssh_known_hosts_added(
    struct dj_test_suite* _suite
)
{
    static const char NONE[]  = "djinterp-no-such-directory/known_hosts";
    unsigned char     blob[D_INTERNAL_TESTS_SSH_BLOB] = { 0 };
    bool              result  = true;

    d_tests_ssh_key_blob(blob);

    result = D_TESTS_NET_ASSERT(
                 (d_tests_ssh_hosts_added("",
                                          "Host.Example",
                                          22u,
                                          "host.example "
                                          D_INTERNAL_TESTS_SSH_KEY_A "\n"))  &&
                     (d_tests_ssh_hosts_added("# mine\n",
                                              "host.example",
                                              2222u,
                                              "# mine\n[host.example]:2222 "
                                              D_INTERNAL_TESTS_SSH_KEY_A
                                              "\n"))                         &&
                     (d_tests_ssh_hosts_added("# mine",
                                              "::1",
                                              22u,
                                              "# mine\n::1 "
                                              D_INTERNAL_TESTS_SSH_KEY_A
                                              "\n")),
                 "a key recorded",
                 "in clear, on a line of its own after what was there",
                 _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_ssh_hosts_hashed(),
                                "a key recorded",
                                "hashed, found again and not to be read",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_ssh_known_hosts_add(NONE,
                                        "host.example",
                                        22u,
                                        blob,
                                        3u,
                                        false) == D_SSH_ERROR_MALFORMED)      &&
                     (d_ssh_known_hosts_add(NONE,
                                            "host,example",
                                            22u,
                                            blob,
                                            sizeof(blob),
                                            false) == D_SSH_ERROR_MALFORMED)  &&
                     (d_ssh_known_hosts_add(NONE,
                                            "host.example",
                                            22u,
                                            blob,
                                            sizeof(blob),
                                            false) ==
                          D_SSH_ERROR_KNOWN_HOSTS)                            &&
                     (d_ssh_known_hosts_add(NULL,
                                            "host.example",
                                            22u,
                                            blob,
                                            sizeof(blob),
                                            false) ==
                          D_SSH_ERROR_INVALID_ARGUMENT),
                 "a key recorded",
                 "no key, no host's name, no such directory, and no path",
                 _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (strcmp(d_ssh_host_match_string(D_SSH_HOST_KNOWN),
                         "known") == 0)        &&
                     (strcmp(d_ssh_host_match_string(D_SSH_HOST_UNKNOWN),
                             "unknown") == 0)  &&
                     (strcmp(d_ssh_host_match_string(D_SSH_HOST_CHANGED),
                             "changed") == 0)  &&
                     (strcmp(d_ssh_host_match_string(D_SSH_HOST_REVOKED),
                             "revoked") == 0),
                 "a key recorded",
                 "each verdict's name",
                 _suite) && result;

    return result;
}
