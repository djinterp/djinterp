/*******************************************************************************
* djinterp [desc]                                                    desc_pack.c
*
*   Step 7's gate (desc's parser plan): each pack kept in desc's tree,
* res/desc/<tag>/<name>.pack, made as a session loads it - each part it
* names put in its place - and loaded, untrusted, into a session of its
* language alone, so that the specs' readers hold it to its specs; then the
* set checked as d_desc_check checks it: every conflict declared, every
* expect line's word on a conflict, every construction usable, and every
* line of its corpus read as it says. Its "checked" line must name the set it
* made (d_desc_digest); with --stamp, desc_pack writes that line, after the
* pack's "ir" line, once the pack passes.
*   usage:   desc_pack [--stamp] PACK...
*   exit:    0 when every pack passes; 1 when one does not; 2 when one
*            cannot be read.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/probe/desc_pack.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // printf, fread, fwrite
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, strlen, strncmp, strrchr, strstr
// djinterp
#include "djinterp/c/filesys/file_open.h"  // d_file_open_stream (DS81 A)
#include "djinterp/c/desc/desc_session.h"  // sessions, packs
#include "djinterp/c/desc/desc_en.h"       // English
#include "djinterp/c/desc/desc_fr.h"       // French
// re_std
#include "re_std/c/cstdint/dstdint.h"  // uint64_t


/**
 * @brief A file's bytes, NUL-ended, in malloc's memory.
 *
 * @param[in]  _path  the file's path.
 * @param[out] _size  its size in bytes.
 * @return the bytes, for free; `NULL` when the file cannot be read.
 */
static char*
d_internal_read_file(
    const char* _path,
    size_t*     _size
)
{
    FILE*  f = d_file_open_stream(_path,
                                  "rb");

    // a file that does not open
    if (f == NULL)
    {
        return NULL;
    }

    (void)fseek(f,
                0L,
                SEEK_END);
    const long n = ftell(f);
    (void)fseek(f,
                0L,
                SEEK_SET);
    char* text = (n >= 0L) ? (char*)malloc((size_t)n + 1u) : NULL;

    // a file not read whole
    if ( (text != NULL) &&
         (fread(text,
                1u,
                (size_t)n,
                f) != (size_t)n) )
    {
        free(text);
        text = NULL;
    }

    fclose(f);

    // the text ended
    if (text != NULL)
    {
        text[n] = '\0';
        *_size  = (size_t)n;
    }

    return text;
}

/**
 * @brief Adds text to a growing buffer.
 *
 * @param[in,out] _buffer  the buffer, in malloc's memory; moved as it grows.
 * @param[in,out] _size    its size in bytes.
 * @param[in]     _text    the text.
 * @param[in]     _n       its size in bytes.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_add(
    char**      _buffer,
    size_t*     _size,
    const char* _text,
    size_t      _n
)
{
    char* grown = (char*)realloc(*_buffer,
                                 *_size + _n + 1u);

    // no memory
    if (grown == NULL)
    {
        return -1;
    }

    memcpy(grown + *_size,
           _text,
           _n);
    *_size         += _n;
    grown[*_size]   = '\0';
    *_buffer        = grown;

    return 0;
}

/**
 * @brief A pack as a session loads it, from the pack kept in the tree: each
 *        line "lexicon|grammar|messages|corpus|logic FILE" made "== what" and
 *        the file's lines.
 *
 * @param[in]  _path    the pack's path; its files are read from its folder.
 * @param[in]  _source  the pack's text.
 * @param[out] _size    the size of the text made, in bytes.
 * @return the text, which the caller frees; NULL when a file cannot be read.
 */
static char*
d_internal_carried(
    const char* _path,
    const char* _source,
    size_t*     _size
)
{
    static const char* const parts[] =
    {
        "lexicon ", "grammar ", "messages ", "corpus ", "logic ", NULL
    };
    const char*   at = _source;
    const char*   end = NULL;
    const char*   slash = strrchr(_path,
                                  '/');
    char          path[1024] = { 0 };
    char*         out = NULL;
    char*         part = NULL;
    size_t        n = 0u;
    size_t        k = 0u;
    int           i = 0;

    *_size = 0;

    // each line of the pack
    while (*at != '\0')
    {
        end = strchr(at,
                     '\n');
        end = (end != NULL) ? end + 1 : at + strlen(at);

        // a part's line, by its name
        for (i = 0;
             ( (parts[i] != NULL) &&
               (strncmp(at,
                        parts[i],
                        strlen(parts[i])) != 0) );
             ++i)
        {
        }

        // not a part's line: kept as it is
        if (parts[i] == NULL)
        {
            if (d_internal_add(&out,
                               _size,
                               at,
                               (size_t)(end - at)) != 0)
            {
                return NULL;
            }

            at = end;
            continue;
        }

        k = strlen(parts[i]);
        n = (size_t)(end - at) - k;

        // the line breaks and spaces at its end
        while ( (n != 0u) &&
                ( (at[k + n - 1] == '\n') ||
                  (at[k + n - 1] == ' ') ) )
        {
            --n;
        }

        snprintf(path,
                 sizeof(path),
                 "%.*s%.*s",
                 (slash != NULL) ? (int)(slash - _path + 1) : 0,
                 _path,
                 (int)n,
                 at + k);
        part = d_internal_read_file(path,
                                    &n);

        // a part that cannot be read, or no memory
        if ( (part == NULL)                 ||
             (d_internal_add(&out,
                             _size,
                             "== ",
                             3u) != 0)      ||
             (d_internal_add(&out,
                             _size,
                             parts[i],
                             k - 1u) != 0)  ||
             (d_internal_add(&out,
                             _size,
                             "\n",
                             1u) != 0)      ||
             (d_internal_add(&out,
                             _size,
                             part,
                             n) != 0) )
        {
            printf("  cannot read %s\n",
                   path);
            free(part);
            free(out);

            return NULL;
        }

        free(part);
        at = end;
    }

    return out;
}

/**
 * @brief Writes the pack kept in the tree again with "checked DIGEST": in the
 *        place of its checked line, or after its ir line.
 *
 * @param[in] _path    the pack's path.
 * @param[in] _source  the pack's text.
 * @param[in] _digest  the digest.
 * @return 0; -1 when it cannot be written.
 */
static int
d_internal_stamp(
    const char* _path,
    const char* _source,
    uint64_t    _digest
)
{
    char          line[40] = { 0 };
    const char*   old = strstr(_source,
                               "\nchecked ");
    const char*   ir  = strstr(_source,
                               "\nir ");
    const char*   cut = NULL;
    const char*   rest = NULL;

    snprintf(line,
             sizeof(line),
             "checked %016llx\n",
             (unsigned long long)_digest);

    // a stamp before: cut
    if (old != NULL)
    {
        cut  = old + 1;
        rest = strchr(cut,
                      '\n');
        rest = (rest != NULL) ? rest + 1 : cut + strlen(cut);
    }
    else if (ir != NULL)
    {
        cut  = strchr(ir + 1,
                      '\n');
        cut  = (cut != NULL) ? cut + 1 : ir + strlen(ir);
        rest = cut;
    }
    else
    {
        return -1;
    }

    FILE* f = d_file_open_stream(_path,
                                 "wb");

    // a file that does not open
    if (f == NULL)
    {
        return -1;
    }

    (void)fwrite(_source,
                 1u,
                 (size_t)(cut - _source),
                 f);
    (void)fwrite(line,
                 1u,
                 strlen(line),
                 f);
    (void)fwrite(rest,
                 1u,
                 strlen(rest),
                 f);
    fclose(f);

    return 0;
}

/**
 * @brief The digest a pack's checked line names.
 *
 * @param[in] _source  the pack's text.
 * @return the digest, or 0 for none.
 */
static uint64_t
d_internal_checked_of(
    const char* _source
)
{
    const char*   at = strstr(_source,
                              "\nchecked ");
    uint64_t      digest = 0;

    // no checked= line
    if (at == NULL)
    {
        return 0;
    }

    // its hex digits
    for (at += 9;
         ( ( (*at >= '0') &&
             (*at <= '9') ) ||
           ( (*at >= 'a') &&
             (*at <= 'f') ) );
         ++at)
    {
        digest = (digest << 4) |
                 (uint64_t)( (*at <= '9') ? (*at - '0') : (*at - 'a' + 10) );
    }

    return digest;
}

/**
 * @brief One pack checked, and stamped if asked.
 *
 * @param[in] _path   the pack's path.
 * @param[in] _stamp  nonzero to write the stamp.
 * @return 0 when it passes, 1 when it fails, 2 when it cannot be read.
 */
static int
d_internal_one(
    const char* _path,
    int         _stamp
)
{
    struct dj_desc_pack*   pack = NULL;
    char                   why[1024] = { 0 };
    size_t                 size = 0;

    char* source = d_internal_read_file(_path,
                                        &size);
    char* text = (source != NULL) ? d_internal_carried(_path,
                                                       source,
                                                       &size) : NULL;

    // a pack that cannot be read
    if (text == NULL)
    {
        printf("%s: cannot be read\n",
               _path);
        free(source);

        return 2;
    }

    // the language its "language" line names: French's, or English's
    // (DS120)
    const struct dj_desc_language* language =
        (strstr(text,
                "\nlanguage fr\n") != NULL) ? &dj_desc_fr : &dj_desc_en;
    struct dj_desc* session = d_desc_new(language);
    int status = (session != NULL)
                     ? d_desc_pack_load(session,
                                        text,
                                        size,
                                        0u,
                                        NULL,
                                        &pack,
                                        why,
                                        sizeof(why))
                     : D_DESC_NO_MEMORY;

    // loaded: its corpus checked
    if (status == D_DESC_OK)
    {
        status = d_desc_check(session,
                              why,
                              sizeof(why));
    }

    const uint64_t digest = (status == D_DESC_OK) ? d_desc_digest(session) : 0u;

    // a pack refused, or a corpus that fails
    if (status != D_DESC_OK)
    {
        printf("%s: FAIL (%d): %s\n",
               _path,
               status,
               why);
    }
    else if ((_stamp) &&
             (digest != d_internal_checked_of(source)))
    {
        status = (d_internal_stamp(_path,
                                   source,
                                   digest) == 0) ? D_DESC_OK : -1;
        printf("%s: %s %016llx\n",
               _path,
               (status == D_DESC_OK)
                   ? "pass; stamped"
                   : "pass; NOT stamped",
               (unsigned long long)digest);
    }
    else if (digest != d_internal_checked_of(source))
    {
        printf("%s: FAIL: its checked line names %016llx; the set it makes "
               "is %016llx (desc_pack --stamp)\n",
               _path,
               (unsigned long long)d_internal_checked_of(source),
               (unsigned long long)digest);
        status = D_DESC_REFUSED;
    }
    else
    {
        printf("%s: pass, %s %016llx\n",
               _path,
               d_desc_pack_name(pack),
               (unsigned long long)digest);
    }

    d_desc_free(session);
    free(text);
    free(source);

    return (status == D_DESC_OK) ? 0 : 1;
}

/*
main
  Each pack named on the command line is checked, and stamped with --stamp;
the exit status is the worst of theirs.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    int   do_stamp = 0;
    int   worst    = 0;

    // each argument
    for (int i = 1; i < _argc; ++i)
    {
        // --stamp
        if (strcmp(_argv[i],
                   "--stamp") == 0)
        {
            do_stamp = 1;
            continue;
        }

        const int r = d_internal_one(_argv[i],
                                     do_stamp);
        worst = (r > worst) ? r : worst;
    }

    return worst;
}
