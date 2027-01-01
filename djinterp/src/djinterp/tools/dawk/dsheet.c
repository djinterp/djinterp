/*******************************************************************************
* djinterp [tools]                                                      dsheet.c
*
* A style sheet made of a file of sentences (DS100 A):
*
*     dsheet [--words FILE] SENTENCES [SHEET]
*
*   Each line of SENTENCES is a rule in plain English, "every parameter must
* start with "_"", which desc reads and dss_desc.h says as selectors; the
* sheet it makes is read by dcheck as any sheet is. "advise: " before a rule
* has it only advise. A line that starts with "@" or with "#=" goes into the
* sheet as it is, and any other that starts with "#" is a comment, which stays
* where it is. An empty line between two rules is one in the sheet.
*   What the sentences' words are in a file's tree is said in FILE: by default
* the sentences' own name with ".words" for its language and its extension,
* c_style.words for c_style_en.txt.
*   The sheet goes to SHEET, or to the standard output. A sentence that is no
* rule is named with its line, and why; every other is still looked at; and no
* sheet is written.
*
*   exit:  0 when each sentence is a rule; 1 when one is not; 2 when a file is
*          not read or not written, or memory runs out.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dsheet.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dss_desc.h"  // corresponding header

// std
#include <stdio.h>   // FILE, fprintf, fread
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // strcmp, strlen, strncmp, strrchr, strspn
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_en.h"       // dj_desc_en
#include "../../../../inc/djinterp/c/filesys/file_open.h"  // streams


// D_INTERNAL_DSHEET_ADVISE
//   constant: what is before a rule that only advises.
#define D_INTERNAL_DSHEET_ADVISE "advise: "

// D_INTERNAL_DSHEET_WHY
//   constant: how long why a sentence is refused may be.
#define D_INTERNAL_DSHEET_WHY 2048

/**
 * @brief A file's text, whole.
 *
 * @param[in]  _path  the file.
 * @param[out] _size  its size in bytes.
 * @return the text, NUL-ended, the caller's to free; `NULL`, said, for a file
 *         that is not read, or no memory.
 */
static char*
d_internal_dsheet_read(
    const char* _path,
    size_t*     _size
)
{
    FILE*  file = d_file_open_stream(_path,
                                     "rb");
    char*  text = NULL;
    size_t room = 0u;
    int    ok   = (file != NULL);

    *_size = 0u;

    // a part at a time, each into twice the room
    while ( (ok) &&
            (!feof(file)) )
    {
        char* const grown = (char*)realloc(text,
                                           2u * room + 4096u);

        ok = (grown != NULL);

        // room for more, and a NUL
        if (ok)
        {
            text    = grown;
            room    = 2u * room + 4096u;
            *_size += fread(text + *_size,
                            1u,
                            room - *_size - 1u,
                            file);
            text[*_size] = '\0';
            ok           = (ferror(file) == 0);
        }
    }

    // read, or not
    if (file != NULL)
    {
        (void)d_file_close_stream(file);
    }

    // not: said
    if (!ok)
    {
        (void)fprintf(stderr,
                      "dsheet: %s is not read\n",
                      _path);
        free(text);
        text = NULL;
    }

    return text;
}

/**
 * @brief A path's name without its folder.
 *
 * @param[in] _path  the path, its folders' ends "/" or "\\".
 * @return the name, in the path.
 */
static const char*
d_internal_dsheet_name(
    const char* _path
)
{
    const char* name = _path;

    // after each folder
    for (const char* at = _path; *at != '\0'; ++at)
    {
        name = ( (*at == '/') ||
                 (*at == '\\') ) ? at + 1 : name;
    }

    return name;
}

/**
 * @brief Where the words of a file of sentences are: its name, to its last "_"
 *        after its folder, else to its last ".", and ".words".
 *
 * @param[in] _path  the file of sentences.
 * @return the name, the caller's to free; `NULL` for no memory.
 */
static char*
d_internal_dsheet_words(
    const char* _path
)
{
    const char* const name  = d_internal_dsheet_name(_path);
    const char*       end   = strrchr(name,
                                      '_');
    char*             words = NULL;
    size_t            size  = 0u;

    // no language in its name: to its extension
    end   = (end != NULL) ? end : strrchr(name,
                                          '.');
    size  = (end != NULL) ? (size_t)(end - _path) : strlen(_path);
    words = (char*)malloc(size + sizeof(".words"));

    // its name, and the words' extension
    if (words != NULL)
    {
        memcpy(words,
               _path,
               size);
        memcpy(words + size,
               ".words",
               sizeof(".words"));
    }

    return words;
}

/**
 * @brief A line of a file of sentences put in the sheet: a rule told, or a line
 *        that goes into it as it is.
 *
 * @param[in,out] _sheet   the sheet.
 * @param[in,out] _line    the line, NUL-ended.
 * @param[in,out] _gap     1 where an empty line goes before the next thing.
 * @param[in]     _path    the file, for what is said.
 * @param[in]     _number  the line's number.
 * @return D_DESC_OK, or why it is no rule, said.
 */
static int
d_internal_dsheet_line(
    struct dj_dss_desc* _sheet,
    char*               _line,
    int*                _gap,
    const char*         _path,
    unsigned long       _number
)
{
    char         why[D_INTERNAL_DSHEET_WHY] = { 0 };
    const char*  said   = _line + strspn(_line,
                                         " \t");
    const int    as_is  = ( (said[0] == '@') ||
                            (strncmp(said,
                                     "#=",
                                     2u) == 0) );
    const size_t before = strlen(D_INTERNAL_DSHEET_ADVISE);
    const int    advise = (strncmp(said,
                                   D_INTERNAL_DSHEET_ADVISE,
                                   before) == 0);
    int          status = D_DESC_OK;

    // an empty line, once something is in the sheet; a comment stays here
    if ( (said[0] == '\0') ||
         ( (said[0] == '#') &&
           (!as_is) ) )
    {
        *_gap |= ( (said[0] == '\0') &&
                   (d_dss_desc_text(_sheet)[0] != '\0') );

        return D_DESC_OK;
    }

    // the empty line before it
    if (*_gap)
    {
        status = d_dss_desc_line(_sheet,
                                 "");
        *_gap  = 0;
    }

    d_dss_desc_severity(_sheet,
                        advise ? "advise" : NULL);
    why[0] = '\0';
    status = (status != D_DESC_OK) ? status
             : as_is               ? d_dss_desc_line(_sheet,
                                                     said)
                                   : d_dss_desc_tell(_sheet,
                                                     said + (advise ? before
                                                                    : 0u),
                                                     why,
                                                     sizeof(why));

    // no rule: where, and why
    if (status != D_DESC_OK)
    {
        (void)fprintf(stderr,
                      "%s:%lu: %s\n    %s\n",
                      _path,
                      _number,
                      (why[0] != '\0') ? why : "not a rule, or no memory",
                      said);
    }

    return status;
}

/**
 * @brief Each line of a file of sentences put in the sheet.
 *
 * @param[in,out] _sheet  the sheet.
 * @param[in,out] _text   the file's text; cut into its lines.
 * @param[in]     _path   the file.
 * @return how many of them are no rule.
 */
static unsigned long
d_internal_dsheet_lines(
    struct dj_dss_desc* _sheet,
    char*               _text,
    const char*         _path
)
{
    unsigned long number = 0u;
    unsigned long bad    = 0u;
    int           gap    = 0;

    // each line
    while (_text != NULL)
    {
        char* const end  = strchr(_text,
                                  '\n');
        size_t      size = (end != NULL) ? (size_t)(end - _text)
                                         : strlen(_text);

        // without the white space at its end
        while ( (size > 0u) &&
                (strchr(" \t\r",
                        _text[size - 1u]) != NULL) )
        {
            --size;
        }

        _text[size] = '\0';
        bad        += (d_internal_dsheet_line(_sheet,
                                              _text,
                                              &gap,
                                              _path,
                                              ++number) != D_DESC_OK);
        _text       = (end != NULL) ? end + 1 : NULL;
    }

    return bad;
}

/**
 * @brief Writes a sheet: that it is made, and its text.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _from   the file of sentences.
 * @param[in] _path   the file it goes to, or `NULL` for the standard output.
 * @return 0, or 2, said, where it is not written.
 */
static int
d_internal_dsheet_write(
    const struct dj_dss_desc* _sheet,
    const char*               _from,
    const char*               _path
)
{
    FILE* const file = (_path != NULL) ? d_file_open_stream(_path,
                                                            "wb") : stdout;
    int         ok   = (file != NULL);

    // each part
    if (ok)
    {
        ok = (fprintf(file,
                      "#  Made by dsheet from %s, a sentence each rule: say "
                      "one there,\n#  and make this again.\n\n%s",
                      d_internal_dsheet_name(_from),
                      d_dss_desc_text(_sheet)) >= 0);
    }

    // a file of its own, closed
    if ( (file != NULL) &&
         (_path != NULL) )
    {
        ok &= (d_file_close_stream(file) == 0);
    }

    // not written
    if (!ok)
    {
        (void)fprintf(stderr,
                      "dsheet: %s is not written\n",
                      (_path != NULL) ? _path : "the sheet");
    }

    return ok ? 0 : 2;
}

/**
 * @brief A sheet made of a file of sentences and its words.
 *
 * @param[in] _said   the file of sentences.
 * @param[in] _words  the file of words, or `NULL` for the one beside it.
 * @param[in] _path   the file the sheet goes to, or `NULL` for the standard
 *                    output.
 * @return the program's exit code.
 */
static int
d_internal_dsheet_make(
    const char* _said,
    const char* _words,
    const char* _path
)
{
    char                 why[256] = { 0 };
    size_t               size    = 0u;
    char* const          beside  = d_internal_dsheet_words(_said);
    const char* const    from    = (_words != NULL) ? _words : beside;
    char* const          words   = (from != NULL)
                                       ? d_internal_dsheet_read(from,
                                                                &size)
                                       : NULL;
    struct dj_dss_words* told    = NULL;
    struct dj_desc*      session = d_desc_new(&dj_desc_en);
    struct dj_dss_desc*  sheet   = NULL;
    char*                text    = NULL;
    int                  code    = 2;

    why[0] = '\0';

    // what the words are in the tree
    if (words != NULL)
    {
        told = d_dss_words_new(words,
                               size,
                               why,
                               sizeof(why));
    }

    sheet = d_dss_desc_new(session,
                           told);
    text  = (sheet != NULL) ? d_internal_dsheet_read(_said,
                                                     &size) : NULL;

    // a line of the words that says nothing, or no memory
    if ( (words != NULL) &&
         (sheet == NULL) )
    {
        (void)fprintf(stderr,
                      "dsheet: %s: %s\n",
                      from,
                      (why[0] != '\0') ? why : "no memory");
    }

    // each sentence, and the sheet where each is a rule
    if (text != NULL)
    {
        code = (d_internal_dsheet_lines(sheet,
                                        text,
                                        _said) != 0u)
                   ? 1
                   : d_internal_dsheet_write(sheet,
                                             _said,
                                             _path);
    }

    free(text);
    d_dss_desc_free(sheet);
    d_desc_free(session);
    d_dss_words_free(told);
    free(words);
    free(beside);

    return code;
}

/*
main
  Its arguments, "--words" and its file first, then the sheet made.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const char* words = NULL;

    // the words' file
    if ( (_argc > 2) &&
         (strcmp(_argv[1],
                 "--words") == 0) )
    {
        words  = _argv[2];
        _argc -= 2;
        _argv += 2;
    }

    // the sentences, and where the sheet goes
    if ( (_argc < 2)  ||
         (_argc > 3)  ||
         (_argv[1][0] == '-') )
    {
        (void)fprintf(stderr,
                      "usage: dsheet [--words FILE] SENTENCES [SHEET]\n");

        return 2;
    }

    return d_internal_dsheet_make(_argv[1],
                                  words,
                                  (_argc > 2) ? _argv[2] : NULL);
}
