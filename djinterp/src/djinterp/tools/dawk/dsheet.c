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
* has it only advise, and a line under it that starts with "repair: " says how
* what breaks it is mended, as a sheet's repair does. A rule that a sentence
* would say no plainer is written as a sheet has it (DS219 A): from a line that
* starts with "file", as each selector of a sheet does, to one that ends with
* "}", it goes into the sheet as it is, and so does a line that starts with "@".
* One that starts with "#" is a comment, why a rule is one, and stays where it
* is. An empty line between two rules is one in the sheet.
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
*                                                            revised: 2027.01.01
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

// D_INTERNAL_DSHEET_REPAIR
//   constant: what a line under a rule starts with that says its repair.
#define D_INTERNAL_DSHEET_REPAIR "repair:"

// D_INTERNAL_DSHEET_MENDED
//   constant: how long a repair may be, with its NUL; a longer one is refused.
#define D_INTERNAL_DSHEET_MENDED 256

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

// dj_internal_dsheet
//   struct: a sheet being made: the sheet, the file of sentences, and where in
// it the next line is.
struct dj_internal_dsheet
{
    struct dj_dss_desc* sheet;   // the sheet
    const char*         path;    // the file, for what is said
    unsigned long       number;  // the line's number
    int                 gap;     // 1 where an empty line goes before the next
    int                 ruled;   // 1 under a rule, where its repair may stand
    int                 block;   // 1 inside a rule written as a sheet has it
};

/**
 * @brief Whether a line starts a rule written as a sheet has it: with "file",
 *        which each of a sheet's selectors starts with and no sentence does.
 *
 * @param[in] _line  the line, from its first character that is no white space.
 * @return 1 when it does, else 0.
 */
static int
d_internal_dsheet_selects(
    const char* _line
)
{
    return ( (strncmp(_line,
                      "file",
                      4u) == 0) &&
             (strchr(" [:>{,",
                     _line[4]) != NULL) ) ? 1 : 0;
}

/**
 * @brief The repair a line says, "repair: own-line".
 *
 * @param[in]  _line    the line, and what is after it in the file; `NULL` for
 *                      the file's end.
 * @param[out] _repair  the repair; "" for a line that says none.
 * @param[in]  _size    _repair's size in bytes.
 * @return 1 when the line says one, else 0.
 */
static int
d_internal_dsheet_mended(
    const char* _line,
    char*       _repair,
    size_t      _size
)
{
    const size_t name = strlen(D_INTERNAL_DSHEET_REPAIR);
    const char*  at   = (_line != NULL) ? _line + strspn(_line,
                                                         " \t") : "";
    size_t       size = 0u;

    _repair[0] = '\0';

    // another line
    if (strncmp(at,
                D_INTERNAL_DSHEET_REPAIR,
                name) != 0)
    {
        return 0;
    }

    at   += name;
    at   += strspn(at,
                   " \t");
    size  = strcspn(at,
                    "\n");

    // without the white space at its end
    while ( (size > 0u) &&
            (strchr(" \t\r",
                    at[size - 1u]) != NULL) )
    {
        --size;
    }

    (void)snprintf(_repair,
                   _size,
                   "%.*s",
                   (int)size,
                   at);

    return 1;
}

/**
 * @brief A line that goes into the sheet, after the empty line before it: a
 *        rule told, or one that goes into it as it is.
 *
 * @param[in,out] _made   the sheet being made.
 * @param[in]     _said   the line.
 * @param[in]     _as_is  1 for one that goes in as it is.
 * @param[in]     _next   what is after it in the file, or `NULL`.
 * @param[out]    _why    why it is no rule; D_INTERNAL_DSHEET_WHY bytes.
 * @return D_DESC_OK, or why it is no rule.
 */
static int
d_internal_dsheet_add(
    struct dj_internal_dsheet* _made,
    const char*                _said,
    int                        _as_is,
    const char*                _next,
    char*                      _why
)
{
    char         repair[D_INTERNAL_DSHEET_MENDED] = { 0 };
    const size_t before = strlen(D_INTERNAL_DSHEET_ADVISE);
    const int    advise = (strncmp(_said,
                                   D_INTERNAL_DSHEET_ADVISE,
                                   before) == 0);
    int          status = D_DESC_OK;

    // the empty line before it
    if (_made->gap)
    {
        status     = d_dss_desc_line(_made->sheet,
                                     "");
        _made->gap = 0;
    }

    // as it is
    if (_as_is)
    {
        return (status != D_DESC_OK) ? status
                                     : d_dss_desc_line(_made->sheet,
                                                       _said);
    }

    // a rule: how it is reported, and mended
    (void)d_internal_dsheet_mended(_next,
                                   repair,
                                   sizeof(repair));
    d_dss_desc_severity(_made->sheet,
                        advise ? "advise" : NULL);

    // a repair too long to keep
    if (d_dss_desc_repair(_made->sheet,
                          repair) != D_DESC_OK)
    {
        (void)snprintf(_why,
                       D_INTERNAL_DSHEET_WHY,
                       "its repair is too long");

        return D_DESC_REFUSED;
    }

    return (status != D_DESC_OK) ? status
                                 : d_dss_desc_tell(_made->sheet,
                                                   _said + (advise ? before
                                                                   : 0u),
                                                   _why,
                                                   D_INTERNAL_DSHEET_WHY);
}

/**
 * @brief A line of a file of sentences: a rule, a rule's repair, a line of the
 *        sheet, a comment, or an empty line.
 *
 * @param[in,out] _made  the sheet being made.
 * @param[in]     _line  the line, NUL-ended.
 * @param[in]     _next  what is after it in the file, or `NULL`.
 * @return D_DESC_OK, or why it is no rule, said.
 */
static int
d_internal_dsheet_line(
    struct dj_internal_dsheet* _made,
    const char*                _line,
    const char*                _next
)
{
    char         why[D_INTERNAL_DSHEET_WHY]       = { 0 };
    char         repair[D_INTERNAL_DSHEET_MENDED] = { 0 };
    const char*  said   = _line + strspn(_line,
                                         " \t");
    const size_t size   = strlen(said);
    const int    opens  = ( (!_made->block) &&
                            (d_internal_dsheet_selects(said)) );
    const int    inside = ( (_made->block) ||
                            (opens) );
    const int    ruled  = _made->ruled;
    int          status = D_DESC_REFUSED;

    _made->ruled = 0;

    // an empty line, once something is in the sheet; a comment stays here
    if ( (!inside) &&
         ( (size == 0u) ||
           (said[0] == '#') ) )
    {
        _made->gap |= ( (size == 0u) &&
                        (d_dss_desc_text(_made->sheet)[0] != '\0') );

        return D_DESC_OK;
    }

    // a repair, which its rule has taken, or which is under none
    if ( (!inside) &&
         (d_internal_dsheet_mended(said,
                                   repair,
                                   sizeof(repair))) )
    {
        status = ruled ? D_DESC_OK : D_DESC_REFUSED;
        (void)snprintf(why,
                       sizeof(why),
                       "a repair stands under its rule");
    }
    else
    {
        // a rule as a sheet has it, to its "}"; or a line that is one's
        status       = d_internal_dsheet_add(_made,
                                             inside ? _line : said,
                                             ( (inside) ||
                                               (said[0] == '@') ),
                                             _next,
                                             why);
        _made->block = ( (inside) &&
                         ( (size == 0u) ||
                           (said[size - 1u] != '}') ) );
        _made->ruled = ( (!inside) &&
                         (said[0] != '@') );
    }

    // no rule: where, and why
    if (status != D_DESC_OK)
    {
        (void)fprintf(stderr,
                      "%s:%lu: %s\n    %s\n",
                      _made->path,
                      _made->number,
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
    struct dj_internal_dsheet made = { 0 };
    unsigned long             bad  = 0u;

    made.sheet = _sheet;
    made.path  = _path;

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
        ++made.number;
        bad        += (d_internal_dsheet_line(&made,
                                              _text,
                                              (end != NULL) ? end + 1
                                                            : NULL) !=
                       D_DESC_OK);
        _text       = (end != NULL) ? end + 1 : NULL;
    }

    // a rule that does not end
    if (made.block)
    {
        (void)fprintf(stderr,
                      "%s:%lu: a rule of selectors has no \"}\" at a line's "
                      "end\n",
                      _path,
                      made.number);
        ++bad;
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
                      "one there,\n#  where why it is a rule is said too, and "
                      "make this again.\n\n%s",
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
