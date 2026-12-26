/*******************************************************************************
* djinterp [utility]                                  archive_kernel_tests_zip.c
*
*   The ZIP reader's checks, its methods, and the writer's limits.  Every
* member read is checked against its record - size and CRC - so damage the
* codec cannot see, a stored member's bytes most of all, is reported; every
* offset is checked before it is followed; lzma, which the codec set cannot
* make, is refused both ways; and what the classic records cannot hold is
* refused rather than written cut short.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/archive/archive_kernel_tests_zip.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./archive_kernel_tests.h"  // corresponding header
// std
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcmp, memcpy, memmove, memset
// djinterp
#include "../../../../../inc/djinterp/c/util/archive/archive_common.h"    // dj_archive_entry
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"  // dj_pack_status
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


/**
 * @brief Finds a ZIP's first central directory record.
 *
 * @param[in] _zip   the ZIP's bytes.
 * @param[in] _size  how many.
 * @return the record's offset; 0 for none.
 */
static
size_t
d_tests_ak_zip_find(
    const unsigned char* _zip,
    size_t               _size
)
{
    for (size_t i = 0; (i + 4u) <= _size; ++i)
    {
        if (memcmp(_zip + i,
                   "PK\001\002",
                   4) == 0)
        {
            return i;
        }
    }

    return 0u;
}

/*
d_tests_ak_zip_damage
  Tests the ZIP reader on damaged archives.
  Tests the following:
  - a flipped byte in a stored member is D_PACK_STATUS_CORRUPT_INPUT, by
    extract and by extract_entry, though no codec ran
  - a central record whose local offset points past the input is
    D_PACK_STATUS_CORRUPT_INPUT, by measure and by extract_entry
*/
static
void
d_tests_ak_zip_damage(void)
{
    struct dj_archive_entry* got  = NULL;
    size_t                   size = 0u;
    size_t                   n    = 0u;

    d_tests_ak_open("zip_damage",
                    "damage a codec cannot see, and offsets out of range");

    struct dj_archive_options opt;  // filled before it is read
    d_archive_options_init(&opt);
    opt.store_only = 1;
    struct dj_archive_entry e   = d_tests_ak_file("stored.txt",
                                                  "stored bytes",
                                                  12u);
    enum dj_pack_status     status;  // filled before it is read
    unsigned char*          zip = d_tests_ak_create(D_FORMAT_ID_ZIP,
                                                    &e,
                                                    1u,
                                                    &opt,
                                                    &size,
                                                    &status);
    D_TESTS_AK_CHECK(zip != NULL);

    if (zip == NULL)
    {
        return;
    }

    // the payload follows the 30-byte local header and the 10-byte name
    zip[30 + 10 + 3] ^= 0x01u;
    struct dj_archive_layout layout;  // filled before it is read
    D_TESTS_AK_CHECK( (!d_tests_ak_read(D_FORMAT_ID_ZIP,
                                        zip,
                                        size,
                                        &got,
                                        &layout,
                                        &status)) &&
                      (status == D_PACK_STATUS_CORRUPT_INPUT) );
    unsigned char one[16];  // filled before it is read
    D_TESTS_AK_CHECK(d_archive_extract_entry(D_FORMAT_ID_ZIP,
                                             zip,
                                             size,
                                             e.name,
                                             NULL,
                                             one,
                                             sizeof(one),
                                             &n) ==
                     D_PACK_STATUS_CORRUPT_INPUT);
    zip[30 + 10 + 3] ^= 0x01u;
    D_TESTS_AK_CHECK(d_tests_ak_read(D_FORMAT_ID_ZIP,
                                     zip,
                                     size,
                                     &got,
                                     &layout,
                                     &status));
    free(got);

    // the local header offset, 42 bytes into the central record
    size_t cd = d_tests_ak_zip_find(zip,
                                    size);
    D_TESTS_AK_CHECK(cd != 0u);
    zip[cd + 42] = 0xFFu;
    zip[cd + 43] = 0xFFu;
    zip[cd + 44] = 0xFFu;
    D_TESTS_AK_CHECK(d_archive_measure(D_FORMAT_ID_ZIP,
                                       zip,
                                       size,
                                       NULL,
                                       &layout) ==
                     D_PACK_STATUS_CORRUPT_INPUT);
    D_TESTS_AK_CHECK(d_archive_extract_entry(D_FORMAT_ID_ZIP,
                                             zip,
                                             size,
                                             e.name,
                                             NULL,
                                             one,
                                             sizeof(one),
                                             &n) ==
                     D_PACK_STATUS_CORRUPT_INPUT);
    free(zip);

    return;
}

/*
d_tests_ak_zip_methods
  Tests each ZIP method the build can write.
  Tests the following:
  - each method the build can compress with round-trips: deflate, bzip2,
    zstd, xz
  - lzma is D_PACK_STATUS_UNSUPPORTED to write, naming the method knob, and
    to read: ZIP's LZMA is raw LZMA1, which the codec set does not make
  - a number that is no ZIP method is D_PACK_STATUS_INVALID_ARGUMENT
*/
static
void
d_tests_ak_zip_methods(void)
{
    static const int32_t     methods[4] = { D_ZIP_METHOD_DEFLATE,
                                            D_ZIP_METHOD_BZIP2,
                                            D_ZIP_METHOD_ZSTD,
                                            D_ZIP_METHOD_XZ };
    static const int32_t     codecs[4]  = { D_CODEC_ID_DEFLATE,
                                            D_CODEC_ID_BZIP2,
                                            D_CODEC_ID_ZSTD,
                                            D_CODEC_ID_XZ };
    struct dj_archive_entry* got        = NULL;
    enum dj_archive_knob     offender   = D_ARCHIVE_KNOB_LEVEL;
    size_t                   size       = 0u;

    d_tests_ak_open("zip_methods",
                    "the methods written and read, and lzma refused");

    char body[2000] = { 0 };
    for (size_t i = 0; i < sizeof(body); ++i)
    {
        body[i] = "abcabcabd"[i % 9u];
    }

    struct dj_archive_entry   e = d_tests_ak_file("m.txt",
                                                  body,
                                                  sizeof(body));
    struct dj_archive_options opt;  // filled before it is read
    d_archive_options_init(&opt);

    struct dj_archive_layout layout;  // filled before it is read
    size_t                   cd = 0u;
    enum dj_pack_status      status;  // filled before it is read
    for (size_t i = 0; i < 4u; ++i)
    {
        if (!d_codec_can_compress((enum dj_codec_id)codecs[i]))
        {
            continue;
        }

        opt.zip.method = methods[i];
        unsigned char* zip = d_tests_ak_create(D_FORMAT_ID_ZIP,
                                               &e,
                                               1u,
                                               &opt,
                                               &size,
                                               &status);
        D_TESTS_AK_CHECK( (zip != NULL)                          &&
                          (zip[8] == (unsigned char)methods[i])  &&
                          (d_tests_ak_read(D_FORMAT_ID_ZIP,
                                           zip,
                                           size,
                                           &got,
                                           &layout,
                                           &status))             &&
                          (d_tests_ak_has(got,
                                          1u,
                                          "m.txt",
                                          5u,
                                          body,
                                          sizeof(body))) );
        free(got);
        got = NULL;

        // relabel the member lzma: the reader refuses it
        if ( (zip != NULL) &&
             ((cd = d_tests_ak_zip_find(zip,
                                        size)) != 0u) )
        {
            zip[8]       = (unsigned char)D_ZIP_METHOD_LZMA;
            zip[cd + 10] = (unsigned char)D_ZIP_METHOD_LZMA;
            D_TESTS_AK_CHECK(d_archive_measure(D_FORMAT_ID_ZIP,
                                               zip,
                                               size,
                                               NULL,
                                               &layout) ==
                             D_PACK_STATUS_UNSUPPORTED);
        }

        free(zip);
    }

    opt.zip.method = D_ZIP_METHOD_LZMA;
    D_TESTS_AK_CHECK( (d_archive_options_validate(
                           D_FORMAT_ID_ZIP,
                           &opt,
                           &offender) == D_PACK_STATUS_UNSUPPORTED) &&
                      (offender == D_ARCHIVE_KNOB_ZIP_METHOD) );
    D_TESTS_AK_CHECK(d_archive_create(D_FORMAT_ID_ZIP,
                                      &e,
                                      1u,
                                      &opt,
                                      NULL,
                                      0u,
                                      &size) ==
                     D_PACK_STATUS_UNSUPPORTED);
    opt.zip.method = 7;
    D_TESTS_AK_CHECK(d_archive_create(D_FORMAT_ID_ZIP,
                                      &e,
                                      1u,
                                      &opt,
                                      NULL,
                                      0u,
                                      &size) ==
                     D_PACK_STATUS_INVALID_ARGUMENT);

    return;
}

/*
d_tests_ak_zip_limits
  Tests the ZIP member count's limit.
  Tests the following:
  - 65536 members, one more than the classic record counts, is
    D_PACK_STATUS_UNSUPPORTED, from create and from stage_size
  - 65535 members, the most they count, measure
*/
static
void
d_tests_ak_zip_limits(void)
{
    size_t size = 0u;

    d_tests_ak_open("zip_limits",
                    "what the classic records cannot hold is refused");

    struct dj_archive_entry* many = NULL;
    many = (struct dj_archive_entry*)calloc(65536u,
                                            sizeof(*many));

    if (many == NULL)
    {
        return;
    }

    for (size_t i = 0; i < 65536u; ++i)
    {
        many[i] = d_tests_ak_file("m",
                                  NULL,
                                  0u);
    }

    D_TESTS_AK_CHECK(d_archive_create(D_FORMAT_ID_ZIP,
                                      many,
                                      65536u,
                                      NULL,
                                      NULL,
                                      0u,
                                      &size) ==
                     D_PACK_STATUS_UNSUPPORTED);
    D_TESTS_AK_CHECK(d_archive_stage_size(D_FORMAT_ID_ZIP,
                                          many,
                                          65536u,
                                          NULL,
                                          &size) ==
                     D_PACK_STATUS_UNSUPPORTED);
    D_TESTS_AK_CHECK(d_archive_create(D_FORMAT_ID_ZIP,
                                      many,
                                      65535u,
                                      NULL,
                                      NULL,
                                      0u,
                                      &size) == D_PACK_STATUS_OK);
    free(many);

    return;
}

/*
d_tests_ak_zip_end
  Tests how the ZIP reader finds an archive's end.
  Tests the following:
  - a comment that holds the end record's own signature, and an empty
    directory after it, is a comment: the members are read
  - bytes after the archive are passed over
  - a member count of 65535 with ZIP64's locator before the end record is
    D_PACK_STATUS_UNSUPPORTED, by measure and by extract_entry, and not an
    archive of 65535 members; without the locator it is taken as it stands
*/
static
void
d_tests_ak_zip_end(void)
{
    static const char         comment[34] = "PK\005\006";
    struct dj_archive_entry   members[2];  // filled before it is read
    struct dj_archive_entry*  got    = NULL;
    struct dj_archive_layout  layout = {0};
    struct dj_archive_options opt;     // filled before it is read
    enum dj_pack_status       status;  // filled before it is read
    size_t                    size = 0u;
    size_t                    n    = 0u;
    unsigned char             one[8] = {0};

    d_tests_ak_open("zip_end",
                    "the end record told from its comment, and from ZIP64's");
    members[0] = d_tests_ak_file("a",
                                 "one",
                                 3u);
    members[1] = d_tests_ak_file("b",
                                 "two",
                                 3u);
    d_archive_options_init(&opt);
    opt.comment.data   = comment;
    opt.comment.length = sizeof(comment);

    unsigned char* zip = d_tests_ak_create(D_FORMAT_ID_ZIP,
                                           members,
                                           2u,
                                           &opt,
                                           &size,
                                           &status);

    D_TESTS_AK_CHECK( (zip != NULL) &&
                      (size > (22u + sizeof(comment))) );

    if (zip == NULL)
    {
        return;
    }

    D_TESTS_AK_CHECK( (d_tests_ak_read(D_FORMAT_ID_ZIP,
                                       zip,
                                       size,
                                       &got,
                                       &layout,
                                       &status)) &&
                      (layout.entry_count == 2u) );
    free(got);
    free(zip);

    // no comment, but room for a locator, and for bytes past the end
    d_archive_options_init(&opt);
    zip = d_tests_ak_create(D_FORMAT_ID_ZIP,
                            members,
                            2u,
                            &opt,
                            &size,
                            &status);
    D_TESTS_AK_CHECK(zip != NULL);

    unsigned char* const longer = (unsigned char*)calloc(size + 64u,
                                                         1u);

    // nothing more to test without the archive, or room for it
    if ( (zip == NULL) ||
         (longer == NULL) )
    {
        free(zip);
        free(longer);

        return;
    }

    memcpy(longer,
           zip,
           size);
    got = NULL;
    D_TESTS_AK_CHECK( (d_tests_ak_read(D_FORMAT_ID_ZIP,
                                       longer,
                                       size + 5u,
                                       &got,
                                       &layout,
                                       &status)) &&
                      (layout.entry_count == 2u) );
    free(got);

    // the end record moved up by a locator's 20 bytes, its counts full
    memmove(longer + (size - 22u) + 20u,
            zip + (size - 22u),
            22u);
    memset(longer + (size - 22u),
           0,
           20u);
    memcpy(longer + (size - 22u),
           "PK\006\007",
           4u);
    memset(longer + (size - 22u) + 20u + 8u,
           0xFF,
           4u);
    D_TESTS_AK_CHECK(d_archive_measure(D_FORMAT_ID_ZIP,
                                       longer,
                                       size + 20u,
                                       NULL,
                                       &layout) ==
                     D_PACK_STATUS_UNSUPPORTED);
    D_TESTS_AK_CHECK(d_archive_extract_entry(D_FORMAT_ID_ZIP,
                                             longer,
                                             size + 20u,
                                             members[0].name,
                                             NULL,
                                             one,
                                             sizeof(one),
                                             &n) ==
                     D_PACK_STATUS_UNSUPPORTED);
    longer[size - 22u] = 0u;
    D_TESTS_AK_CHECK(d_archive_measure(D_FORMAT_ID_ZIP,
                                       longer,
                                       size + 20u,
                                       NULL,
                                       &layout) ==
                     D_PACK_STATUS_CORRUPT_INPUT);
    free(longer);
    free(zip);

    return;
}

/*
d_tests_ak_zip
  The section: the ZIP reader's checks and the writer's limits.
*/
void
d_tests_ak_zip(void)
{
    d_tests_ak_zip_damage();
    d_tests_ak_zip_methods();
    d_tests_ak_zip_limits();
    d_tests_ak_zip_end();

    return;
}
