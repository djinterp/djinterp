/*******************************************************************************
* djinterp [tools]                                                  consumer_c.c
*
*   A C program against an installed djinterp: a call into each of its C
* libraries, whose answer is known.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/install/consumer_c.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdio.h>   // fprintf
#include <string.h>  // memcmp, strcmp
// djinterp
#include <djinterp/c/container/array/array.h>
#include <djinterp/c/desc/desc_en.h>
#include <djinterp/c/desc/desc_session.h>
#include <djinterp/c/desc/of/mem_desc.h>
#include <djinterp/c/filesys/file_stat.h>
#include <djinterp/c/sync/dmutex.h>
#include <djinterp/c/util/document/document.h>
#include <djinterp/c/util/pdf/pdf_backend.h>
#include <djinterp/modules/crypto/c/crypto.h>
#include <djinterp/modules/dynload/c/dynload_sig.h>
#include <djinterp/modules/interp/c/djin.h>
#include <djinterp/modules/jit/c/jit_x86.h>
#include <djinterp/modules/parse/c/charset.h>
#include <djinterp/modules/parsegen/c/termset.h>
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint64_t


// D_CONSUMER_CHECK
//   macro: counts a check that is false, and says which.
#define D_CONSUMER_CHECK(condition)                                            \
    do                                                                         \
    {                                                                          \
        if (!(condition))                                                      \
        {                                                                      \
            ++failed;                                                          \
            fprintf(stderr, "consumer_c: %s\n", #condition);                   \
        }                                                                      \
    } while (0)

int
main(void)
{
    // SHA-256 of "abc", FIPS 180-4's first example, its first four bytes
    static const unsigned char abc[4] = { 0xbau, 0x78u, 0x16u, 0xbfu };

    int                             failed   = 0;
    int                             value    = 7;
    struct dj_array*                array    = NULL;
    struct dj_desc*                 session  = NULL;
    const struct dj_desc_of_layout* layouts  = NULL;
    struct dj_doc_document          document;
    struct dj_doc_cursor            cursor;
    struct dj_parse_charset         digits;
    struct dj_parsegen_termset      terms;
    uint64_t                        words[2] = { 0u, 0u };
    unsigned char                   digest[32];
    dj_mutex_t                      mutex;

    // c_core, over c_runtime
    D_CONSUMER_CHECK(d_array_new(sizeof(int), 0, &array) ==
                     D_CONTAINER_STATUS_OK);
    D_CONSUMER_CHECK(array != NULL);
    D_CONSUMER_CHECK(d_array_append_element(array, sizeof(int), &value) ==
                     D_CONTAINER_STATUS_OK);
    D_CONSUMER_CHECK(array->count == 1u);
    d_array_free(array);

    // c_filesys and c_sync
    D_CONSUMER_CHECK(d_file_exists("."));
    D_CONSUMER_CHECK(d_mutex_init(&mutex) == D_MUTEX_SUCCESS);
    D_CONSUMER_CHECK(d_mutex_lock(&mutex) == D_MUTEX_SUCCESS);
    D_CONSUMER_CHECK(d_mutex_unlock(&mutex) == D_MUTEX_SUCCESS);
    d_mutex_destroy(&mutex);

    // c_document and c_pdf
    d_doc_document_init(&document, NULL);
    D_CONSUMER_CHECK(d_doc_document_root(&document, "book", &cursor) ==
                     1);
    d_doc_document_free(&document);
    D_CONSUMER_CHECK(d_pdf_backend_name(0) != NULL);

    // c_parse and c_parsegen
    d_parse_charset_clear(&digits);
    d_parse_charset_add_range(&digits, '0', '9');
    D_CONSUMER_CHECK(d_parse_charset_count(&digits) == 10u);
    d_parsegen_termset_bind(&terms, words, 100u);
    d_parsegen_termset_add(&terms, 70u);
    d_parsegen_termset_remove(&terms, 70u);
    D_CONSUMER_CHECK(!d_parsegen_termset_test(&terms, 70u));

    // c_desc and c_desc_of
    session = d_desc_new(&dj_desc_en);
    D_CONSUMER_CHECK(session != NULL);
    D_CONSUMER_CHECK(d_desc_language(session) == &dj_desc_en);
    d_desc_free(session);
    D_CONSUMER_CHECK(d_desc_of_mem_layout(&layouts) ==
                     d_desc_of_mem_layout_here(&layouts));

    // c_crypto and c_dynload
    D_CONSUMER_CHECK(d_crypto_hash(NULL, D_CRYPTO_ALG_SHA256, "abc", 3u,
                                   digest, sizeof(digest)) ==
                     D_CRYPTO_STATUS_OK);
    D_CONSUMER_CHECK(memcmp(digest, abc, sizeof(abc)) == 0);
    D_CONSUMER_CHECK(d_dynload_status_name(0) != NULL);

    // c_interp and c_jit
    D_CONSUMER_CHECK(d_djin_status_name(0) != NULL);
    D_CONSUMER_CHECK(strcmp(d_jit_x86_reg_name(0), "eax") == 0);

    return (failed == 0) ? 0 : 1;
}
