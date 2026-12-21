/*******************************************************************************
* djinterp [dynload]                                         dynload_tests_sig.c
*
*   Signatures: written and read back; every other spelling refused before
* its signature is looked at; no change of any byte, and no cut, ever
* accepted; made by a signer elsewhere, through prepare and attach; and
* versions, read strictly and compared.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/dynload_tests_sig.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, memcpy, memset, strlen, strstr
// djinterp
#include "./dynload_tests.h"  // the suite


/**
 * @brief Writes a signature over made-up fields.
 *
 * @param[out] _text    room for D_CFG_DYNLOAD_SIGNATURE_MAX bytes.
 * @param[out] _length  the text's length.
 * @param[out] _sig     the fields written.
 * @return true when written.
 */
static bool
d_tests_dynload_sig_example(
    char*                  _text,
    size_t*                _length,
    struct dj_dynload_sig* _sig
)
{
    unsigned char seed[32];

    memset(seed, 0x33, sizeof(seed));
    memset(_sig, 0, sizeof(*_sig));
    (void)snprintf(_sig->name, sizeof(_sig->name), "example");
    (void)snprintf(_sig->version, sizeof(_sig->version), "10.0.7");
    (void)snprintf(_sig->platform, sizeof(_sig->platform), "%s",
                   D_ENV_DYNLOAD_PLATFORM);
    _sig->abi  = D_DYNLOAD_ABI;
    _sig->size = 15880u;
    (void)d_crypto_hash(NULL, D_CRYPTO_ALG_SHA512, "module", 6, _sig->digest,
                        sizeof(_sig->digest));

    return d_dynload_sig_write(NULL, _sig, seed, _text,
                               D_CFG_DYNLOAD_SIGNATURE_MAX, _length) ==
           D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Tells whether a text is accepted: read, and verified.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length.
 * @return true when both succeed.
 */
static bool
d_tests_dynload_sig_accepted(
    const char* _text,
    size_t      _length
)
{
    struct dj_dynload_sig sig;

    return (d_dynload_sig_parse(_text, _length, &sig) ==
            D_DYNLOAD_STATUS_OK) &&
           (d_dynload_sig_verify(NULL, _text, _length, &sig) ==
            D_DYNLOAD_STATUS_OK);
}

/*
d_tests_dynload_sig_round_trip
  Tests the following:
  - a written signature is nine lines, the magic first, and reads back
    with the fields written, the key the seed's
  - it verifies, and its signed part ends where the signature line begins
  - fields that are not the text's are INVALID to verify
  - writing refuses fields out of shape and room too small
*/
bool
d_tests_dynload_sig_round_trip(
    struct dj_test_suite* _suite
)
{
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    size_t                length = 0;
    struct dj_dynload_sig written;
    struct dj_dynload_sig read;
    struct dj_dynload_sig bad;
    unsigned char         seed[32];
    unsigned char         key[32];
    size_t                lines = 0;
    size_t                i;
    bool                  result = true;

    d_test_suite_test(_suite, "sig_round_trip");
    d_test_suite_describe(_suite, "written, read back, verified");

    result = D_TEST_CHECK_MSG(_suite, "written",
                              d_tests_dynload_sig_example(text, &length,
                                                          &written),
                              "a signature is written") && result;

    for (i = 0; i < length; ++i)
    {
        lines += (text[i] == '\n') ? 1u : 0u;
    }

    memset(seed, 0x33, sizeof(seed));
    (void)d_crypto_ed25519_public(seed, key);

    result = D_TEST_CHECK_MSG(_suite, "shape",
                              (lines == 9u)  &&
                              (memcmp(text, D_DYNLOAD_SIG_MAGIC "\n",
                                      strlen(D_DYNLOAD_SIG_MAGIC) + 1u) ==
                               0)            &&
                              (strstr(text, "\nversion: 10.0.7\n") != NULL),
                              "nine lines, the magic first") && result;
    result = D_TEST_CHECK_MSG(_suite, "read_back",
                              (d_dynload_sig_parse(text, length, &read) ==
                               D_DYNLOAD_STATUS_OK)                         &&
                              (memcmp(&read, &written, sizeof(read)) == 0)  &&
                              (memcmp(read.key, key, 32) == 0)              &&
                              (read.version_parts[0] == 10u)                &&
                              (read.version_parts[2] == 7u),
                              "the fields read are the ones written")    &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "verifies",
                              (d_dynload_sig_verify(NULL, text, length,
                                                    &read) ==
                               D_DYNLOAD_STATUS_OK) &&
                              (memcmp(text + read.signed_length,
                                      "signature: ", 11) == 0),
                              "it verifies over all but its last line")  &&
             result;

    memcpy(&bad, &read, sizeof(bad));
    bad.size += 1u;
    result = D_TEST_CHECK_MSG(_suite, "other_fields",
                              d_dynload_sig_verify(NULL, text, length,
                                                   &bad) ==
                                  D_DYNLOAD_STATUS_INVALID,
                              "fields not the text's are refused") && result;

    memcpy(&bad, &written, sizeof(bad));
    (void)snprintf(bad.name, sizeof(bad.name), "Example");
    result = D_TEST_CHECK_MSG(_suite, "write_shape",
                              d_dynload_sig_write(NULL, &bad, seed, text,
                                                  sizeof(text), &length) ==
                                  D_DYNLOAD_STATUS_MALFORMED,
                              "a name out of shape is not written") && result;

    memcpy(&bad, &written, sizeof(bad));
    (void)snprintf(bad.version, sizeof(bad.version), "1.0");
    result = D_TEST_CHECK_MSG(_suite, "write_version",
                              d_dynload_sig_write(NULL, &bad, seed, text,
                                                  sizeof(text), &length) ==
                                  D_DYNLOAD_STATUS_MALFORMED,
                              "a version out of shape is not written")   &&
             result;

    memcpy(&bad, &written, sizeof(bad));
    result = D_TEST_CHECK_MSG(_suite, "write_room",
                              d_dynload_sig_write(NULL, &bad, seed, text,
                                                  100, &length) ==
                                  D_DYNLOAD_STATUS_TOO_LARGE,
                              "too little room is refused") && result;

    d_crypto_wipe(seed, sizeof(seed));

    return result;
}

/*
d_tests_dynload_sig_strict
  Tests the following, each on a right signature changed in one way, and
each refused by the reader (MALFORMED), so before any key is looked at:
  - a carriage return, a tab, a NUL, a byte past ASCII
  - a capital hexadecimal digit; a leading zero in the ABI, the size or a
    version part; a sign before the size
  - a space too many, after a colon or at a line's end
  - two lines swapped; a line twice; a line missing; an unknown line
  - a capital letter in the name; the magic of another version
  - anything after the last newline; no last newline; nothing at all
  - more than D_CFG_DYNLOAD_SIGNATURE_MAX bytes
*/
bool
d_tests_dynload_sig_strict(
    struct dj_test_suite* _suite
)
{
    static const char* const FROM[] =
    {
        "signature 1\n",  "1\nname",       "example\n",     "abi: 1\n",
        "size: 15880\n",  "size: 15880\n", "version: 10.0.7\n",
        "name: ",         "abi: 1\n",      "name: example\n",
        "name: example\n", "abi: 1\n",     "name: example\n",
        "signature 1\n",  "abi: 1\n"
    };
    static const char* const TO[] =
    {
        "signature 1\r\n", "1\nname\t",    "exam\x01ple\n",
        "abi: 1\xC2\xA0\n",
        "size: 015880\n",  "size: +15880\n", "version: 10.00.7\n",
        "name:  ",         "abi: 1 \n",    "",
        "name: example\nname: example\n",
        "abi: 1\nextra: 1\n", "name: Example\n",
        "signature 2\n",   "abi: 01\n"
    };
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  changed[D_CFG_DYNLOAD_SIGNATURE_MAX + 64u];
    size_t                length = 0;
    struct dj_dynload_sig sig;
    bool                  each   = true;
    bool                  result = true;
    size_t                i;

    d_test_suite_test(_suite, "sig_strict");
    d_test_suite_describe(_suite, "one spelling only, refused unread");

    (void)d_tests_dynload_sig_example(text, &length, &sig);
    text[length] = '\0';

    // each substitution, made once
    for (i = 0; i < sizeof(FROM) / sizeof(FROM[0]); ++i)
    {
        const char* at = strstr(text, FROM[i]);

        if (!at)
        {
            (void)d_test_suite_note(_suite, "no \"%s\" in the text", FROM[i]);
            each = false;

            continue;
        }

        const size_t head = (size_t)(at - text);
        const size_t from = strlen(FROM[i]);
        const size_t to   = strlen(TO[i]);
        size_t       made = head;

        memcpy(changed, text, head);
        memcpy(changed + made, TO[i], to);
        made += to;
        memcpy(changed + made, at + from, length - head - from);
        made += length - head - from;

        if (d_dynload_sig_parse(changed, made, &sig) !=
            D_DYNLOAD_STATUS_MALFORMED)
        {
            (void)d_test_suite_note(_suite, "accepted: \"%s\" for \"%s\"",
                                    TO[i], FROM[i]);
            each = false;
        }
    }

    result = D_TEST_CHECK_MSG(_suite, "spellings", each,
                              "every other spelling is MALFORMED") && result;

    // a capital hexadecimal digit in the digest
    memcpy(changed, text, length);
    {
        char* hex = strstr(changed, "sha512: ") + 8;

        while ( (*hex >= '0') && (*hex <= '9') )
        {
            ++hex;
        }

        *hex = (char)(*hex - 'a' + 'A');
    }
    result = D_TEST_CHECK_MSG(_suite, "capital_hex",
                              d_dynload_sig_parse(changed, length, &sig) ==
                                  D_DYNLOAD_STATUS_MALFORMED,
                              "a capital digit is refused") && result;

    // the line before the signature swapped with the one before it
    memcpy(changed, text, length);
    {
        char*        key_line  = strstr(changed, "key: ");
        char*        sha_line  = strstr(changed, "sha512: ");
        const size_t sha_size  = (size_t)(key_line - sha_line);
        const size_t key_size  = (size_t)(strstr(changed, "signature: ") -
                                          key_line);
        char         keep[256];

        memcpy(keep, sha_line, sha_size);
        memmove(sha_line, key_line, key_size);
        memcpy(sha_line + key_size, keep, sha_size);
    }
    result = D_TEST_CHECK_MSG(_suite, "swapped",
                              d_dynload_sig_parse(changed, length, &sig) ==
                                  D_DYNLOAD_STATUS_MALFORMED,
                              "lines out of order are refused") && result;

    // at either end
    memcpy(changed, text, length);
    changed[length] = 'x';
    result = D_TEST_CHECK_MSG(_suite, "ends",
                              (d_dynload_sig_parse(changed, length + 1u,
                                                   &sig) ==
                               D_DYNLOAD_STATUS_MALFORMED)  &&
                              (d_dynload_sig_parse(text, length - 1u,
                                                   &sig) ==
                               D_DYNLOAD_STATUS_MALFORMED)  &&
                              (d_dynload_sig_parse(text, 0, &sig) ==
                               D_DYNLOAD_STATUS_MALFORMED)  &&
                              (sig.size == 0u),
                              "anything after, no last newline, nothing: "
                              "refused, the fields zeroed") && result;

    // too long, even if every byte were right
    memset(changed, 'a', sizeof(changed));
    changed[sizeof(changed) - 1u] = '\n';
    result = D_TEST_CHECK_MSG(_suite, "too_long",
                              (d_dynload_sig_parse(changed, sizeof(changed),
                                                   &sig) ==
                               D_DYNLOAD_STATUS_MALFORMED) &&
                              (d_dynload_sig_parse(NULL, 1, &sig) ==
                               D_DYNLOAD_STATUS_INVALID),
                              "past the limit is refused") && result;

    return result;
}

/*
d_tests_dynload_sig_changes
  Tests the following:
  - the right text is accepted
  - every byte, changed by each of 0x01, 0x20 and 0x80, gives a text that
    is never accepted: either it is not read, or it does not verify
  - every cut of the text, at every length, is never accepted
  - a signature under another key, put in place of the right one with the
    key line kept, does not verify
*/
bool
d_tests_dynload_sig_changes(
    struct dj_test_suite* _suite
)
{
    static const unsigned char FLIPS[3] = { 0x01u, 0x20u, 0x80u };
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  changed[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  other[D_CFG_DYNLOAD_SIGNATURE_MAX];
    size_t                length       = 0;
    size_t                other_length = 0;
    size_t                read_after   = 0;
    struct dj_dynload_sig sig;
    unsigned char         seed[32];
    bool                  flips  = true;
    bool                  cuts   = true;
    bool                  result = true;
    size_t                i;
    size_t                f;

    d_test_suite_test(_suite, "sig_changes");
    d_test_suite_describe(_suite, "no changed byte, no cut, ever accepted");

    (void)d_tests_dynload_sig_example(text, &length, &sig);

    result = D_TEST_CHECK_MSG(_suite, "right",
                              d_tests_dynload_sig_accepted(text, length),
                              "the right text is accepted") && result;

    for (i = 0; i < length; ++i)
    {
        for (f = 0; f < 3u; ++f)
        {
            memcpy(changed, text, length);
            changed[i] = (char)((unsigned char)changed[i] ^ FLIPS[f]);

            if (d_dynload_sig_parse(changed, length, &sig) ==
                D_DYNLOAD_STATUS_OK)
            {
                ++read_after;
            }

            if (d_tests_dynload_sig_accepted(changed, length))
            {
                (void)d_test_suite_note(_suite, "accepted with byte %lu "
                                        "^ 0x%02x", (unsigned long)i,
                                        (unsigned)FLIPS[f]);
                flips = false;
            }
        }
    }

    (void)d_test_suite_note(_suite, "%lu of %lu changed texts were read, "
                            "and refused by the signature",
                            (unsigned long)read_after,
                            (unsigned long)(length * 3u));

    for (i = 0; i < length; ++i)
    {
        cuts = (!d_tests_dynload_sig_accepted(text, i)) && cuts;
    }

    result = D_TEST_CHECK_MSG(_suite, "flips", flips,
                              "no one-byte change is accepted") && result;
    result = D_TEST_CHECK_MSG(_suite, "read_some", read_after > 0,
                              "some changes read, and failed to verify") &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "cuts", cuts,
                              "no cut is accepted") && result;

    // another key's signature, the key line kept
    {
        struct dj_dynload_sig mine;

        memset(seed, 0x44, sizeof(seed));
        (void)d_tests_dynload_sig_example(text, &length, &mine);
        memcpy(&sig, &mine, sizeof(sig));
        (void)d_dynload_sig_write(NULL, &sig, seed, other, sizeof(other),
                                  &other_length);
        memcpy(changed, text, length);

        const char* ours   = strstr(changed, "signature: ");
        const char* theirs = strstr(other, "signature: ");

        memcpy((char*)ours, theirs, 11u + 128u);
        result = D_TEST_CHECK_MSG(_suite, "other_key",
                                  !d_tests_dynload_sig_accepted(changed,
                                                                length),
                                  "another key's signature does not "
                                  "verify") && result;
    }

    d_crypto_wipe(seed, sizeof(seed));

    return result;
}

/*
d_tests_dynload_sig_prepare_attach
  Tests the following:
  - prepare writes exactly the part of write's text that is signed
  - a signature of those bytes made elsewhere (here by d_crypto_sign, as a
    token or key service would) attaches to give write's text, byte for
    byte, and its fields
  - attach refuses, writing nothing: a changed signature, a signature by
    another key, a prepared text changed after signing (BAD_SIGNATURE); a
    prepared text out of shape, or a whole signature in its place
    (MALFORMED); too little room (TOO_LARGE); its own room as both input
    and output (INVALID)
  - prepare refuses fields out of shape (MALFORMED) and too little room
    (TOO_LARGE)
*/
bool
d_tests_dynload_sig_prepare_attach(
    struct dj_test_suite* _suite
)
{
    char                  written[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  prepared[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  changed[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  out[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  zeros[D_CFG_DYNLOAD_SIGNATURE_MAX];
    size_t                written_length  = 0;
    size_t                prepared_length = 0;
    size_t                out_length      = 0;
    struct dj_dynload_sig fields;
    struct dj_dynload_sig read;
    unsigned char         seed[32];
    unsigned char         other[32];
    unsigned char         signature[64];
    unsigned char         bad[64];
    bool                  result = true;

    d_test_suite_test(_suite, "sig_prepare_attach");
    d_test_suite_describe(_suite, "signed elsewhere: prepare, then attach");

    memset(seed, 0x33, sizeof(seed));
    memset(other, 0x44, sizeof(other));
    memset(zeros, 0, sizeof(zeros));
    (void)d_tests_dynload_sig_example(written, &written_length, &fields);

    // the fields a signer elsewhere starts from: the key, no signature
    memset(fields.signature, 0, sizeof(fields.signature));
    result = D_TEST_CHECK_MSG(_suite, "prepared",
                              (d_dynload_sig_prepare(&fields, prepared,
                                                     sizeof(prepared),
                                                     &prepared_length) ==
                               D_DYNLOAD_STATUS_OK)                      &&
                              (prepared_length == fields.signed_length)  &&
                              (memcmp(prepared, written,
                                      prepared_length) == 0)             &&
                              (prepared[prepared_length] == '\0'),
                              "prepare writes the signed part of write's "
                              "text") && result;

    (void)d_crypto_sign(NULL, D_CRYPTO_ALG_ED25519, seed, sizeof(seed),
                        prepared, prepared_length, signature,
                        sizeof(signature), NULL);
    result = D_TEST_CHECK_MSG(_suite, "attached",
                              (d_dynload_sig_attach(NULL, prepared,
                                                    prepared_length,
                                                    signature, out,
                                                    sizeof(out), &out_length,
                                                    &read) ==
                               D_DYNLOAD_STATUS_OK)                         &&
                              (out_length == written_length)                &&
                              (memcmp(out, written, written_length) == 0)   &&
                              (memcmp(read.signature, signature, 64) == 0)  &&
                              (strcmp(read.name, "example") == 0),
                              "a signature made elsewhere attaches to give "
                              "write's text") && result;

    // a changed signature
    memcpy(bad, signature, sizeof(bad));
    bad[17] = (unsigned char)(bad[17] ^ 0x01u);
    memset(out, 'x', sizeof(out));
    result = D_TEST_CHECK_MSG(_suite, "bad_signature",
                              (d_dynload_sig_attach(NULL, prepared,
                                                    prepared_length, bad,
                                                    out, sizeof(out),
                                                    &out_length, NULL) ==
                               D_DYNLOAD_STATUS_BAD_SIGNATURE) &&
                              (memcmp(out, zeros, written_length) == 0),
                              "a changed signature is refused, and nothing "
                              "of the text kept") && result;

    // another key's signature of the same bytes
    (void)d_crypto_sign(NULL, D_CRYPTO_ALG_ED25519, other, sizeof(other),
                        prepared, prepared_length, bad, sizeof(bad), NULL);
    result = D_TEST_CHECK_MSG(_suite, "other_key",
                              d_dynload_sig_attach(NULL, prepared,
                                                   prepared_length, bad, out,
                                                   sizeof(out), &out_length,
                                                   NULL) ==
                                  D_DYNLOAD_STATUS_BAD_SIGNATURE,
                              "a signature by another key is refused")    &&
             result;

    // the prepared text changed after it was signed
    memcpy(changed, prepared, prepared_length);
    {
        char* version = strstr(changed, "version: 10.0.7");

        if (version)
        {
            version[9] = '9';
        }
    }
    result = D_TEST_CHECK_MSG(_suite, "changed_text",
                              d_dynload_sig_attach(NULL, changed,
                                                   prepared_length,
                                                   signature, out,
                                                   sizeof(out), &out_length,
                                                   NULL) ==
                                  D_DYNLOAD_STATUS_BAD_SIGNATURE,
                              "a text changed after signing is refused")  &&
             result;

    // out of shape: a carriage return; a whole signature as the prepared
    memcpy(changed, prepared, prepared_length);
    changed[prepared_length - 1u] = '\r';
    result = D_TEST_CHECK_MSG(_suite, "malformed",
                              (d_dynload_sig_attach(NULL, changed,
                                                    prepared_length,
                                                    signature, out,
                                                    sizeof(out), &out_length,
                                                    NULL) ==
                               D_DYNLOAD_STATUS_MALFORMED) &&
                              (d_dynload_sig_attach(NULL, written,
                                                    written_length,
                                                    signature, out,
                                                    sizeof(out), &out_length,
                                                    NULL) ==
                               D_DYNLOAD_STATUS_MALFORMED),
                              "a prepared text out of shape is refused")  &&
             result;

    // room
    result = D_TEST_CHECK_MSG(_suite, "room",
                              (d_dynload_sig_attach(NULL, prepared,
                                                    prepared_length,
                                                    signature, out,
                                                    prepared_length + 20u,
                                                    &out_length, NULL) ==
                               D_DYNLOAD_STATUS_TOO_LARGE)  &&
                              (d_dynload_sig_attach(NULL, prepared,
                                                    prepared_length,
                                                    signature, prepared,
                                                    sizeof(prepared),
                                                    &out_length, NULL) ==
                               D_DYNLOAD_STATUS_INVALID)    &&
                              (d_dynload_sig_prepare(&fields, out, 100,
                                                     &out_length) ==
                               D_DYNLOAD_STATUS_TOO_LARGE),
                              "too little room, or one room for both, is "
                              "refused") && result;

    (void)snprintf(fields.name, sizeof(fields.name), "Example");
    result = D_TEST_CHECK_MSG(_suite, "prepare_shape",
                              (d_dynload_sig_prepare(&fields, out,
                                                     sizeof(out),
                                                     &out_length) ==
                               D_DYNLOAD_STATUS_MALFORMED) &&
                              (d_dynload_sig_prepare(NULL, out, sizeof(out),
                                                     &out_length) ==
                               D_DYNLOAD_STATUS_INVALID),
                              "prepare refuses fields out of shape")      &&
             result;

    d_crypto_wipe(seed, sizeof(seed));
    d_crypto_wipe(other, sizeof(other));

    return result;
}

/*
d_tests_dynload_versions
  Tests the following:
  - "0.0.0", "1.2.3" and "999999999.0.1" read
  - two parts, four, an empty part, a leading zero, a sign, a space, ten
    digits, a letter and nothing are MALFORMED; NULL is INVALID
  - comparison goes part by part, numerically
*/
bool
d_tests_dynload_versions(
    struct dj_test_suite* _suite
)
{
    static const char* const BAD[] =
    {
        "1.2", "1.2.3.4", "1..3", "01.2.3", "1.02.3", "-1.2.3", "+1.2.3",
        " 1.2.3", "1.2.3 ", "1234567890.0.0", "1.2.a", "", ".1.2", "1.2."
    };
    uint32_t a[3];
    uint32_t b[3];
    bool     refused = true;
    bool     result  = true;
    size_t   i;

    d_test_suite_test(_suite, "versions");
    d_test_suite_describe(_suite, "MAJOR.MINOR.PATCH, strictly, compared");

    result = D_TEST_CHECK_MSG(_suite, "read",
                              (d_dynload_version_parse("0.0.0", a) == 0)    &&
                              (a[0] == 0u)                                  &&
                              (d_dynload_version_parse("1.2.3", a) == 0)    &&
                              (a[0] == 1u) && (a[1] == 2u) && (a[2] == 3u)  &&
                              (d_dynload_version_parse("999999999.0.1", a) ==
                               0)                                           &&
                              (a[0] == 999999999u),
                              "versions read") && result;

    for (i = 0; i < sizeof(BAD) / sizeof(BAD[0]); ++i)
    {
        if (d_dynload_version_parse(BAD[i], a) != D_DYNLOAD_STATUS_MALFORMED)
        {
            (void)d_test_suite_note(_suite, "accepted \"%s\"", BAD[i]);
            refused = false;
        }
    }

    result = D_TEST_CHECK_MSG(_suite, "refused",
                              refused &&
                              (d_dynload_version_parse(NULL, a) ==
                               D_DYNLOAD_STATUS_INVALID),
                              "every other form is refused") && result;

    (void)d_dynload_version_parse("1.10.0", a);
    (void)d_dynload_version_parse("1.9.99", b);
    result = D_TEST_CHECK_MSG(_suite, "compare",
                              (d_dynload_version_compare(a, b) > 0)  &&
                              (d_dynload_version_compare(b, a) < 0)  &&
                              (d_dynload_version_compare(a, a) == 0),
                              "numerically, part by part") && result;

    return result;
}

/*
d_tests_dynload_sig_all
  Section I's aggregation.
*/
bool
d_tests_dynload_sig_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "signatures");

    result = true;

    result = d_tests_dynload_sig_round_trip(_suite)     && result;
    result = d_tests_dynload_sig_strict(_suite)         && result;
    result = d_tests_dynload_sig_changes(_suite)        && result;
    result = d_tests_dynload_sig_prepare_attach(_suite) && result;
    result = d_tests_dynload_versions(_suite)           && result;

    return result;
}
