/*******************************************************************************
* djinterp [tools]                                            test_dhost_story.c
*
* Exercises `ext/story/dhost_story.h`, the Articulate driver behind it, and
* the audio it measures with (daudio.h).
*   The story tested is built here, to the layout dhost_articulate.h assumes,
* and every assumption has a trap in it: the scene list orders the slides
* differently from their part names, a question bank's scene lists a slide
* that is not the story's, one target is relative, one media part is shared
* with a layout, and the three spellings of a checksum each appear once. A
* synthetic story tests the code against the assumptions; only a real .story
* tests the assumptions.
*   A second course has the form of a Storyline 3 course's slides: their
* timelines, base layers and layers, and sounds on them, each tied to its
* asset and so to its media part; its clips are MPEG frames of silence, so
* each has a true length. Its sounds are read, replaced and added to, and
* what is saved is read back.
*
*   test_dhost_story                     run the checks
*   test_dhost_story --fixture <path>    write the story, for story.sh
*   test_dhost_story --course <path>     write the course with layers
*   test_dhost_story --silence <path> <frames> <title>
*                                        write an MP3 of silence: so many
*                                        frames, an ID3v1 tag naming it
*   test_dhost_story --part <zip> <name> write one part's bytes to stdout
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/dawk/ext/story/test_dhost_story.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.31
*******************************************************************************/
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/dhost_story.h"  // corresponding header
// std
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdio.h>   // printf, fwrite, remove, snprintf, vsnprintf
#include <stdlib.h>  // free, malloc, strtoul
#include <string.h>  // strcmp, strlen, strstr, memcmp, memcpy, memset
// djinterp
#include "../../../../../../inc/djinterp/tools/dawk/dzip.h"  // d_zip_new
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/daudio.h"  // d_audio_facts
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/dhost_articulate.h"  // d_articulate_driver


static int dj_internal_checks = 0;
static int dj_internal_failed = 0;

/**
 * @brief Counts one check, and names it when it fails.
 *
 * @param[in] _condition  whether the check held.
 * @param[in] _what       what is checked, as a failure names it.
 */
static
void
d_tests_check(
    bool        _condition,
    const char* _what
)
{
    dj_internal_checks++;

    // a failed check is named, so a green run says what it checked
    if (!_condition)
    {
        dj_internal_failed++;
        printf("  FAIL  %s\n",
               _what);
    }

    return;
}

// the media, and the replacements, with the checksums Python's hashlib gives
static const char dj_internal_audio_a[]   =
    "ID3 fake audio for the welcome slide\n";
static const char dj_internal_audio_b[]   =
    "ID3 fake audio for the objectives slide\n";
static const char dj_internal_audio_c[]   =
    "ID3 fake audio for the summary slide\n";
static const char dj_internal_audio_d[]   =
    "ID3 fake audio shared with a layout\n";
static const char dj_internal_new_two[]   =
    "ID3 new narration two\n";
static const char dj_internal_new_three[] =
    "ID3 new narration three\n";

static const char dj_internal_story_xml[] =
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
    "<story xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/"
    "2006/relationships\" name=\"Course\">\n"
    "  <sceneLst>\n"
    "    <scene name=\"Scene 1\"><sldIdLst>\n"
    "      <sldId r:id=\"R1\"/><sldId r:id=\"R3\"/>\n"
    "    </sldIdLst></scene>\n"
    "    <scene name=\"Scene 2\"><sldIdLst><sldId>R2</sldId>"
    "</sldIdLst></scene>\n"
    "  </sceneLst>\n"
    "  <mediaLst>\n"
    "    <media id=\"a\" md5Checksum=\"8c94ec6c8c2a2f46fd811e976f15b361\"/>\n"
    "    <media id=\"b\" md5Checksum=\"331CD7C7563C586123B19760D084E44F\"/>\n"
    "    <media id=\"c\"><stream>z2s5qY09uwhYHjgqhx02ug==</stream></media>\n"
    "  </mediaLst>\n"
    "  <quizMgr><bankLst><scene name=\"Bank\"><sldIdLst><sldId r:id=\"R9\"/>"
    "</sldIdLst></scene></bankLst></quizMgr>\n"
    "</story>\n";

static const char dj_internal_story_rels[] =
    "<?xml version=\"1.0\"?>\n"
    "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/"
    "relationships\">\n"
    "  <Relationship Id=\"R1\" Type=\"slide\" "
    "Target=\"/story/slides/slide1.xml\"/>\n"
    "  <Relationship Id=\"R2\" Type=\"slide\" "
    "Target=\"/story/slides/slide2.xml\"/>\n"
    "  <Relationship Id=\"R3\" Type=\"slide\" Target=\"slides/slide3.xml\"/>\n"
    "  <Relationship Id=\"R9\" Type=\"slide\" "
    "Target=\"/story/slides/slide9.xml\"/>\n"
    "</Relationships>\n";

static const char dj_internal_theme_xml[] =
    "<theme><mediaLst>"
    "<media id=\"a\" md5Checksum=\"8c94ec6c8c2a2f46fd811e976f15b361\"/>"
    "<media id=\"b\" md5Checksum=\"331CD7C7563C586123B19760D084E44F\"/>"
    "</mediaLst></theme>\n";

/**
 * @brief A slide's relationship part, with up to three media targets.
 *
 * @param[out] _out     receives the part, terminated.
 * @param[in]  _size    the size of `_out`.
 * @param[in]  _first   the first target, or NULL.
 * @param[in]  _second  the second, or NULL.
 * @param[in]  _third   the third, or NULL.
 */
static
void
d_tests_slide_rels(
    char*       _out,
    size_t      _size,
    const char* _first,
    const char* _second,
    const char* _third
)
{
    const char* const targets[3] = { _first, _second, _third };
    size_t            used       = 0;

    used += (size_t)snprintf(&_out[used],
                             _size - used,
                             "<Relationships>");

    for (size_t at = 0; at < 3u; ++at)
    {
        // an absent target adds nothing
        if (targets[at])
        {
            used += (size_t)snprintf(&_out[used],
                                     _size - used,
                                     "<Relationship Id=\"M%zu\" "
                                     "Type=\"http://schemas.articulate.com/"
                                     "media\" Target=\"%s\"/>",
                                     at,
                                     targets[at]);
        }
    }

    (void)snprintf(&_out[used],
                   _size - used,
                   "</Relationships>\n");

    return;
}

/**
 * @brief Adds a text part to an archive being built.
 *
 * @param[in,out] _zip   the archive.
 * @param[in]     _name  the part's name.
 * @param[in]     _text  the part's text.
 * @return true when added; false otherwise.
 */
static
bool
d_tests_add_text(
    struct dj_zip* _zip,
    const char*    _name,
    const char*    _text
)
{
    return d_zip_add(_zip,
                     _name,
                     (const unsigned char*)_text,
                     strlen(_text));
}

/**
 * @brief Builds the synthetic story and writes it to `_path`.
 *
 * @param[in] _path    the file's path.
 * @param[in] _scenes  whether the story part has a scene list.
 * @return true when written; false otherwise.
 *
 * With `_scenes` false, the story part has no scene list, which is the
 * fallback's case.
 */
static
bool
d_tests_make_story(
    const char* _path,
    bool        _scenes
)
{
    struct dj_zip* const zip        = d_zip_new();
    char                 rels[1024] = {0};
    bool                 ok         = (zip != NULL);

    ok = ( (ok)                             &&
           (d_tests_add_text(zip,
                             "[Content_Types].xml",
                             "<Types/>\n")) );
    ok = ( (ok)                                                   &&
           (d_tests_add_text(zip,
                             "story/story.xml",
                             _scenes ? dj_internal_story_xml : "<story/>\n")) );
    ok = ( (ok)                           &&
           (d_tests_add_text(zip,
                             "story/_rels/story.xml.rels",
                             dj_internal_story_rels)) );
    ok = ( (ok)                          &&
           (d_tests_add_text(zip,
                             "story/themes/theme1.xml",
                             dj_internal_theme_xml)) );
    ok = ( (ok)                                                          &&
           (d_tests_add_text(zip,
                             "story/slides/slide1.xml",
                             "<sld name=\"Welcome\"><spTree/></sld>\n")) );
    ok = ( (ok)                                                            &&
           (d_tests_add_text(zip,
                             "story/slides/slide2.xml",
                             "<p:sld xmlns:p=\"x\" name=\"Summary\"/>\n")) );
    ok = ( (ok)                                                           &&
           (d_tests_add_text(zip,
                             "story/slides/slide3.xml",
                             "<sld name=\"Objectives &amp; Goals\"/>\n")) );
    ok = ( (ok)                                                  &&
           (d_tests_add_text(zip,
                             "story/slides/slide9.xml",
                             "<sld name=\"Bank question\"/>\n")) );

    d_tests_slide_rels(rels,
                       sizeof(rels),
                       "/story/media/AAAA.mp3",
                       "/story/media/IMG1.png",
                       NULL);
    ok = ( (ok)                     &&
           (d_tests_add_text(zip,
                             "story/slides/_rels/slide1.xml.rels",
                             rels)) );
    d_tests_slide_rels(rels,
                       sizeof(rels),
                       "../media/CCCC.mp3",
                       "/story/media/DDDD.mp3",
                       NULL);
    ok = ( (ok)                     &&
           (d_tests_add_text(zip,
                             "story/slides/_rels/slide2.xml.rels",
                             rels)) );
    d_tests_slide_rels(rels,
                       sizeof(rels),
                       "/story/media/BBBB.mp3",
                       NULL,
                       NULL);
    ok = ( (ok)                     &&
           (d_tests_add_text(zip,
                             "story/slides/_rels/slide3.xml.rels",
                             rels)) );
    d_tests_slide_rels(rels,
                       sizeof(rels),
                       "/story/media/DDDD.mp3",
                       NULL,
                       NULL);
    ok = ( (ok)                     &&
           (d_tests_add_text(zip,
                             "story/slideLayouts/_rels/slideLayout1.xml.rels",
                             rels)) );

    ok = ( (ok)                        &&
           (d_tests_add_text(zip,
                             "story/media/AAAA.mp3",
                             dj_internal_audio_a)) );
    ok = ( (ok)                        &&
           (d_tests_add_text(zip,
                             "story/media/BBBB.mp3",
                             dj_internal_audio_b)) );
    ok = ( (ok)                        &&
           (d_tests_add_text(zip,
                             "story/media/CCCC.mp3",
                             dj_internal_audio_c)) );
    ok = ( (ok)                        &&
           (d_tests_add_text(zip,
                             "story/media/DDDD.mp3",
                             dj_internal_audio_d)) );
    ok = ( (ok)                      &&
           (d_tests_add_text(zip,
                             "story/media/IMG1.png",
                             "PNG")) );
    ok = ( (ok)            &&
           (d_zip_save(zip,
                       _path,
                       NULL,
                       0)) );

    d_zip_free(zip);

    return ok;
}

/**
 * @brief Writes a file of the bytes given, for a replacement's source.
 *
 * @param[in] _path    the file's path.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many there are.
 * @return true when written; false otherwise.
 */
static
bool
d_tests_write_bytes(
    const char* _path,
    const void* _bytes,
    size_t      _length
)
{
    FILE* const out = fopen(_path,
                            "wb");
    bool        ok  = (out != NULL);

    ok = ( (ok)                     &&
           (fwrite(_bytes,
                   1u,
                   _length,
                   out) == _length) );

    // a stream that fails to close has not written what it held
    if ( (out) &&
         (fclose(out) != 0) )
    {
        ok = false;
    }

    return ok;
}

/**
 * @brief Writes a small file of text, for a replacement's source.
 *
 * @param[in] _path  the file's path.
 * @param[in] _text  the text.
 * @return true when written; false otherwise.
 */
static
bool
d_tests_write(
    const char* _path,
    const char* _text
)
{
    return d_tests_write_bytes(_path,
                               _text,
                               strlen(_text));
}

/**
 * @brief Reads one part of a saved package as text; NULL when it is not there.
 *
 * @param[in] _path  the file's path.
 * @param[in] _name  the part's name.
 * @return the text, for the caller to free; NULL when it is not there.
 */
static
char*
d_tests_part(
    const char* _path,
    const char* _name
)
{
    struct dj_zip* const zip    = d_zip_open(_path,
                                             NULL,
                                             0);
    unsigned char*       bytes  = NULL;
    size_t               length = 0;

    // a package or a part that is not there reads as nothing
    if ( (!zip) ||
         (!d_zip_read(zip,
                      d_zip_find(zip,
                                 _name),
                      &bytes,
                      &length,
                      NULL,
                      0)) )
    {
        bytes = NULL;
    }

    d_zip_free(zip);

    return (char*)bytes;
}

/*
d_tests_order
  Tests the following:
  - slides come in scene-list order, not part-name order, across scenes
  - a question bank's scene is not the story's
  - an <sldId> given as text, and a relative target, both resolve
  - a slide's name is its root's, decoded, a prefix on the root allowed
  - an image is media but not audio
*/
static
void
d_tests_order(
    const struct dj_story* _story
)
{
    printf("slides and media\n");

    d_tests_check(d_story_slide_count(_story) == 3u,
                  "three slides");
    d_tests_check(strcmp(d_story_slide_name(_story,
                                            1),
                         "Welcome") == 0,
                  "slide 1 is Welcome");
    d_tests_check(strcmp(d_story_slide_name(_story,
                                            2),
                         "Objectives & Goals") == 0,
                  "slide 2 is slide3.xml, by the scene list");
    d_tests_check(strcmp(d_story_slide_name(_story,
                                            3),
                         "Summary") == 0,
                  "slide 3 is scene 2's");
    d_tests_check((d_story_slide_scene(_story,
                                       3) == 2u) &&
                  (d_story_slide_number(_story,
                                        3) == 1u),
                  "slide 3 is 2.1");
    d_tests_check(d_story_audio_count(_story,
                                      1) == 1u,
                  "the image is not audio");
    d_tests_check(strcmp(d_story_audio_name(_story,
                                            3,
                                            1),
                         "story/media/CCCC.mp3") == 0,
                  "a relative target resolves");
    d_tests_check(d_story_audio_count(_story,
                                      3) == 2u,
                  "slide 3 holds two audio files");
    d_tests_check(d_story_audio_count(_story,
                                      4) == 0u,
                  "a slide past the end holds nothing");
    d_tests_check(d_story_notes(_story)[0] == '\0',
                  "a scene list leaves nothing to note");

    return;
}

/*
d_tests_keys
  Tests the following:
  - digits are an ordinal, leading zeros and all
  - S.N is a slide of a scene
  - anything else is a name; nothing named resolves to 0
  - a rule's key is the last number short of the extension, or a group
*/
static
void
d_tests_keys(
    const struct dj_story* _story
)
{
    char key[64]  = {0};
    char why[256] = {0};

    printf("keys and rules\n");

    d_tests_check(d_story_resolve(_story,
                                  "02") == 2u,
                  "\"02\" is slide 2");
    d_tests_check(d_story_resolve(_story,
                                  "3") == 3u,
                  "\"3\" is slide 3");
    d_tests_check(d_story_resolve(_story,
                                  "4") == 0u,
                  "\"4\" is no slide");
    d_tests_check(d_story_resolve(_story,
                                  "0") == 0u,
                  "\"0\" is no slide");
    d_tests_check(d_story_resolve(_story,
                                  "1.2") == 2u,
                  "1.2 is slide 2");
    d_tests_check(d_story_resolve(_story,
                                  "2.1") == 3u,
                  "2.1 is slide 3");
    d_tests_check(d_story_resolve(_story,
                                  "2.2") == 0u,
                  "2.2 is no slide");
    d_tests_check(d_story_resolve(_story,
                                  "Summary") == 3u,
                  "a name is a slide");
    d_tests_check(d_story_resolve(_story,
                                  "Nothing") == 0u,
                  "an unknown name is no slide");

    d_tests_check(d_story_match("^filename_[0-9]+\\.(mp3|wav)$",
                                "dir/filename_08.mp3",
                                0,
                                key,
                                sizeof(key),
                                why,
                                sizeof(why)) &&
                  (strcmp(key,
                          "08") == 0),
                  "the number is the key, the extension and the group not");
    d_tests_check(d_story_match("^filename_[0-9]+\\.mp3$",
                                "C:\\audio\\filename_8.mp3",
                                0,
                                key,
                                sizeof(key),
                                why,
                                sizeof(why)) &&
                  (strcmp(key,
                          "8") == 0),
                  "a Windows path is matched by its last part");
    d_tests_check(d_story_match("^filename_[0-9]+\\.mp3$",
                                "notes_08.mp3",
                                0,
                                key,
                                sizeof(key),
                                why,
                                sizeof(why)) &&
                  (key[0] == '\0'),
                  "a name the rule does not match has no key");
    d_tests_check(d_story_match("^s([0-9]+)_",
                                "s12_take3.mp3",
                                1,
                                key,
                                sizeof(key),
                                why,
                                sizeof(why)) &&
                  (strcmp(key,
                          "12") == 0),
                  "a group asked for is the key");
    d_tests_check(!d_story_match("(",
                                 "x",
                                 0,
                                 key,
                                 sizeof(key),
                                 why,
                                 sizeof(why)),
                  "a rule that does not compile is refused");
    d_tests_check(!d_story_match("a",
                                 "a",
                                 1,
                                 key,
                                 sizeof(key),
                                 why,
                                 sizeof(why)),
                  "a group the rule does not have is refused");

    return;
}

/*
d_tests_replace
  Tests the following:
  - an absent slide or audio is absent, not failed
  - a part a layout shares is refused, naming the count
  - a file of another kind is refused
  - the story is never saved over itself
  - a saved story holds the new bytes, every checksum spelling rewritten in
    every part, and every other part byte for byte
*/
static
void
d_tests_replace(
    struct dj_story* _story,
    const char*      _path,
    const char*      _work
)
{
    char why[256]   = {0};
    char two[512]   = {0};
    char three[512] = {0};
    char wav[512]   = {0};
    char out[512]   = {0};

    printf("replacing and saving\n");

    (void)snprintf(two,
                   sizeof(two),
                   "%s/filename_02.mp3",
                   _work);
    (void)snprintf(three,
                   sizeof(three),
                   "%s/filename_03.MP3",
                   _work);
    (void)snprintf(wav,
                   sizeof(wav),
                   "%s/filename_01.wav",
                   _work);
    (void)snprintf(out,
                   sizeof(out),
                   "%s/out.story",
                   _work);
    d_tests_check(d_tests_write(two,
                                dj_internal_new_two)    &&
                  d_tests_write(three,
                                dj_internal_new_three)  &&
                  d_tests_write(wav,
                                "RIFF"),
                  "the sources are written");

    d_tests_check(d_story_replace_audio(_story,
                                        9,
                                        1,
                                        two,
                                        why,
                                        sizeof(why))
                  == D_STORY_ABSENT,
                  "slide 9 is absent");
    d_tests_check(d_story_replace_audio(_story,
                                        1,
                                        2,
                                        two,
                                        why,
                                        sizeof(why))
                  == D_STORY_ABSENT,
                  "slide 1 has no second audio");
    d_tests_check((d_story_replace_audio(_story,
                                         3,
                                         2,
                                         two,
                                         why,
                                         sizeof(why))
                   == D_STORY_FAILED) &&
                  (strstr(why,
                          "used 2 times") != NULL),
                  "a part a layout shares is refused");
    d_tests_check((d_story_replace_audio(_story,
                                         1,
                                         1,
                                         wav,
                                         why,
                                         sizeof(why))
                   == D_STORY_FAILED) &&
                  (strstr(why,
                          ".wav") != NULL),
                  "a .wav cannot replace an .mp3");
    d_tests_check(d_story_replace_audio(_story,
                                        2,
                                        1,
                                        two,
                                        why,
                                        sizeof(why))
                  == D_STORY_REPLACED,
                  "slide 2's audio is replaced");
    d_tests_check(d_story_replace_audio(_story,
                                        3,
                                        1,
                                        three,
                                        why,
                                        sizeof(why))
                  == D_STORY_REPLACED,
                  ".MP3 replaces .mp3, any case");
    d_tests_check(d_story_changes(_story) == 2u,
                  "two changes");
    d_tests_check(!d_story_save(_story,
                                _path,
                                why,
                                sizeof(why)),
                  "the story is not saved over itself");
    d_tests_check(d_story_save(_story,
                               out,
                               why,
                               sizeof(why)),
                  "the story is saved elsewhere");

    char* const b      = d_tests_part(out,
                                      "story/media/BBBB.mp3");
    char* const c      = d_tests_part(out,
                                      "story/media/CCCC.mp3");
    char* const a      = d_tests_part(out,
                                      "story/media/AAAA.mp3");
    char* const story  = d_tests_part(out,
                                      "story/story.xml");
    char* const theme  = d_tests_part(out,
                                      "story/themes/theme1.xml");
    char* const before = d_tests_part(_path,
                                      "story/slides/slide1.xml");
    char* const after  = d_tests_part(out,
                                      "story/slides/slide1.xml");

    d_tests_check(( (b)                    &&
                    (strcmp(b,
                            dj_internal_new_two) == 0) ),
                  "slide 2's part holds the new bytes");
    d_tests_check(( (c)                      &&
                    (strcmp(c,
                            dj_internal_new_three) == 0) ),
                  "slide 3's part holds the new bytes");
    d_tests_check(( (a)                    &&
                    (strcmp(a,
                            dj_internal_audio_a) == 0) ),
                  "an unreplaced part is unchanged");
    d_tests_check((story)                                       &&
                  (strstr(story,
                          "CD4B37A403367B7F6AAC0211DCCA7302"))  &&
                  (strstr(story,
                          "6dOo12G5we8qeOod34fLXQ=="))          &&
                  (strstr(story,
                          "8c94ec6c8c2a2f46fd811e976f15b361"))  &&
                  (!strstr(story,
                           "331CD7C7563C586123B19760D084E44F")),
                  "story.xml's checksums are rewritten, upper hex and base64");
    d_tests_check((theme) &&
                  (strstr(theme,
                          "CD4B37A403367B7F6AAC0211DCCA7302")),
                  "the theme's copy is rewritten too");
    d_tests_check(( (before)  &&
                    (after)   &&
                    (strcmp(before,
                            after) == 0) ),
                  "a slide part is copied as it was");
    d_tests_check(d_story_notes(_story)[0] == '\0',
                  "every checksum was found");

    free(b);
    free(c);
    free(a);
    free(story);
    free(theme);
    free(before);
    free(after);

    return;
}

/*
d_tests_fallback
  Tests the following:
  - without a scene list the slides follow their part names, numerically
  - and the story notes it
  - a package with no slide at all opens as a story of none
*/
static
void
d_tests_fallback(
    const char* _work
)
{
    char path[512] = {0};
    char why[256]  = {0};

    printf("the fallback order\n");

    (void)snprintf(path,
                   sizeof(path),
                   "%s/plain.story",
                   _work);

    const struct dj_story_driver* const drivers[1] = { d_articulate_driver() };
    struct dj_story*                    story      = NULL;

    d_tests_check(d_tests_make_story(path,
                                     false),
                  "the story is written");
    story = d_story_open(path,
                         drivers,
                         1u,
                         why,
                         sizeof(why));
    d_tests_check(story != NULL,
                  "it opens");
    d_tests_check(d_story_slide_count(story) == 4u,
                  "every slide part is a slide");
    d_tests_check(strcmp(d_story_slide_name(story,
                                            3),
                         "Objectives & Goals") == 0,
                  "slide3.xml is third");
    d_tests_check(strstr(d_story_notes(story),
                         "order of their part names")
                  != NULL,
                  "the story notes the order it fell back to");
    d_story_free(story);

    // one part, and it is no slide
    struct dj_zip* const bare = d_zip_new();

    (void)snprintf(path,
                   sizeof(path),
                   "%s/bare.story",
                   _work);
    d_tests_check( (bare)                          &&
                   (d_tests_add_text(bare,
                                     "story/story.xml",
                                     "<story/>"))  &&
                   (d_zip_save(bare,
                               path,
                               why,
                               sizeof(why))),
                  "a package with no slide is written");
    d_zip_free(bare);
    story = d_story_open(path,
                         drivers,
                         1u,
                         why,
                         sizeof(why));
    d_tests_check( (story) &&
                   (d_story_slide_count(story) == 0u),
                  "it opens as a story of none");
    d_story_free(story);

    return;
}


//==============================================================================
// AUDIO: what daudio.c measures
//==============================================================================

// D_TESTS_FRAME_SIZE
//   constant: the size of the frame most tests are made of: MPEG-1 layer III,
// 128 kbit/s, 44.1 kHz, mono, no CRC - 417 bytes, 1152 samples, its side
// information 17 bytes.
#define D_TESTS_FRAME_SIZE 417u

/**
 * @brief Writes frames of silence at `_out`.
 *
 * @param[out] _out     receives the frames.
 * @param[in]  _header  the frame header's 4 bytes.
 * @param[in]  _size    each frame's size.
 * @param[in]  _count   how many frames.
 * @return how many bytes that is.
 *
 * Each frame is `_size` bytes, `_header` then zeros, which layer III decodes as
 * silence.
 */
static
size_t
d_tests_frames(
    unsigned char*       _out,
    const unsigned char* _header,
    size_t               _size,
    size_t               _count
)
{
    // each frame filled with its own byte
    for (size_t at = 0; at < _count; ++at)
    {
        memset(&_out[at * _size],
               0,
               _size);
        memcpy(&_out[at * _size],
               _header,
               4u);
    }

    return _count * _size;
}

/**
 * @brief Writes a LAME tag at `_out`: its encoder's name, then the encoder's
 *        delay and padding where the tag keeps them, 21 bytes in, 12 bits each.
 *
 * @param[out] _out      receives the tag.
 * @param[in]  _delay    the encoder's delay, in samples.
 * @param[in]  _padding  the padding, in samples.
 */
static
void
d_tests_lame(
    unsigned char* _out,
    unsigned       _delay,
    unsigned       _padding
)
{
    memcpy(_out,
           "LAME3.100",
           9u);
    _out[21] = (unsigned char)(_delay >> 4);
    _out[22] = (unsigned char)( ((_delay & 15u) << 4) | (_padding >> 8) );
    _out[23] = (unsigned char)(_padding & 255u);

    return;
}

/**
 * @brief Writes a little-endian word of `_size` bytes.
 *
 * @param[out] _out    receives the result.
 * @param[in]  _value  the value.
 * @param[in]  _size   the size of `_out`.
 */
static
void
d_tests_little(
    unsigned char* _out,
    unsigned long  _value,
    size_t         _size
)
{
    // little-endian, byte by byte
    for (size_t k = 0; k < _size; ++k)
    {
        _out[k] = (unsigned char)((_value >> (8u * k)) & 255u);
    }

    return;
}

/*
d_tests_audio
  Tests the following:
  - MPEG-1 layer III frames: their count, samples, rate, channels and length,
    the length truncated to the millisecond
  - an ID3v2 tag in front, junk between frames, and an ID3v1 tag after them
    are not frames; nor is a sync by chance, which no frame follows
  - a frame cut short at the end is not counted
  - an Info frame, and a VBRI frame, are not audio; a LAME tag's delay and
    padding are not the clip's, wherever the Xing fields put the tag
  - MPEG-2 layer III: 576 samples a frame, at 22.05 kHz, in stereo
  - RIFF WAVE: the data chunk over the block size, past a chunk of odd size
  - what is neither has no facts, and they are all zero
*/
static
void
d_tests_audio(void)
{
    static const unsigned char mono[4]    = { 0xFF, 0xFB, 0x90, 0xC0 };
    static const unsigned char stereo2[4] = { 0xFF, 0xF3, 0x80, 0x00 };
    static unsigned char       bytes[96u * 1024u];  // a WAV second fits
    struct dj_audio_facts      facts      = {0};
    size_t                     length     = 0;

    printf("audio\n");

    // 100 frames: 115200 samples, 2612.24 ms
    length = d_tests_frames(bytes,
                            mono,
                            D_TESTS_FRAME_SIZE,
                            100u);
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts)          &&
                  (facts.format == D_AUDIO_MP3)  &&
                  (facts.frames == 100u)         &&
                  (facts.samples == 115200u)     &&
                  (facts.rate == 44100u)         &&
                  (facts.channels == 1u)         &&
                  (facts.milliseconds == 2612u),
                  "100 frames of MPEG-1 layer III play 2612 ms");
    d_tests_check(strcmp(d_audio_format_name(facts.format),
                         "mp3") == 0,
                  "the format is named mp3");

    // an ID3v2 tag of 20 bytes in front
    memcpy(bytes,
           "ID3\x03\x00\x00\x00\x00\x00\x14",
           10u);
    memset(&bytes[10],
           'x',
           20u);
    length = 30u + d_tests_frames(&bytes[30],
                                  mono,
                                  D_TESTS_FRAME_SIZE,
                                  100u);
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts)   &&
                  (facts.frames == 100u)  &&
                  (facts.milliseconds == 2612u),
                  "an ID3v2 tag in front is not audio");

    // junk between frames, and an ID3v1 tag after the last
    length  = d_tests_frames(bytes,
                             mono,
                             D_TESTS_FRAME_SIZE,
                             50u);
    memcpy(&bytes[length],
           "abc",
           3u);
    length += 3u;
    length += d_tests_frames(&bytes[length],
                             mono,
                             D_TESTS_FRAME_SIZE,
                             50u);
    memset(&bytes[length],
           0,
           128u);
    memcpy(&bytes[length],
           "TAGtitle",
           8u);
    length += 128u;
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts) &&
                  (facts.frames == 100u),
                  "junk between frames and an ID3v1 tag are skipped");

    // a sync by chance first: a header no frame follows
    memcpy(bytes,
           mono,
           4u);
    memcpy(&bytes[4],
           "xyz",
           3u);
    length = 7u + d_tests_frames(&bytes[7],
                                 mono,
                                 D_TESTS_FRAME_SIZE,
                                 10u);
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts) &&
                  (facts.frames == 10u),
                  "a sync by chance is not the first frame");

    // the last frame cut short
    length = d_tests_frames(bytes,
                            mono,
                            D_TESTS_FRAME_SIZE,
                            100u) - 100u;
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts) &&
                  (facts.frames == 99u),
                  "a frame cut short at the end is not counted");

    // an Info frame first, no Xing fields, a LAME tag: 576 and 1000
    length = d_tests_frames(bytes,
                            mono,
                            D_TESTS_FRAME_SIZE,
                            101u);
    memcpy(&bytes[21],
           "Info",
           4u);
    d_tests_lame(&bytes[29],
                 576u,
                 1000u);
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts)               &&
                  (facts.frames == 100u)              &&
                  (facts.delay == 576u)               &&
                  (facts.padding == 1000u)            &&
                  (facts.samples == 115200u - 1576u)  &&
                  (facts.milliseconds == 2576u),
                  "an Info frame is not audio, nor LAME's delay and padding");

    // a Xing frame with every field: frames, bytes, a table and a quality
    length = d_tests_frames(bytes,
                            mono,
                            D_TESTS_FRAME_SIZE,
                            101u);
    memcpy(&bytes[21],
           "Xing\x00\x00\x00\x0F",
           8u);
    d_tests_lame(&bytes[29u + 4u + 4u + 100u + 4u],
                 576u,
                 576u);
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts)    &&
                  (facts.frames == 100u)   &&
                  (facts.delay == 576u)    &&
                  (facts.padding == 576u)  &&
                  (facts.samples == 115200u - 1152u),
                  "the LAME tag is found past every Xing field");

    // a VBRI frame first
    length = d_tests_frames(bytes,
                            mono,
                            D_TESTS_FRAME_SIZE,
                            51u);
    memcpy(&bytes[36],
           "VBRI",
           4u);
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts)  &&
                  (facts.frames == 50u)  &&
                  (facts.milliseconds == 1306u),
                  "a VBRI frame is not audio");

    // MPEG-2 layer III at 64 kbit/s, 22.05 kHz, stereo: 208 bytes a frame
    length = d_tests_frames(bytes,
                            stereo2,
                            208u,
                            50u);
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts)      &&
                  (facts.frames == 50u)      &&
                  (facts.samples == 28800u)  &&
                  (facts.rate == 22050u)     &&
                  (facts.channels == 2u)     &&
                  (facts.milliseconds == 1306u),
                  "MPEG-2 layer III: 576 samples a frame, at 22.05 kHz");

    // RIFF WAVE: a LIST chunk of odd size, fmt, a second of 22.05 kHz stereo
    memset(bytes,
           0,
           128u);
    memcpy(bytes,
           "RIFF",
           4u);
    memcpy(&bytes[8],
           "WAVE",
           4u);
    memcpy(&bytes[12],
           "LIST",
           4u);
    d_tests_little(&bytes[16],
                   3u,
                   4u);
    memcpy(&bytes[24],
           "fmt ",
           4u);
    d_tests_little(&bytes[28],
                   16u,
                   4u);
    // PCM
    d_tests_little(&bytes[32],
                   1u,
                   2u);
    // channels
    d_tests_little(&bytes[34],
                   2u,
                   2u);
    // rate
    d_tests_little(&bytes[36],
                   22050u,
                   4u);
    // bytes a second
    d_tests_little(&bytes[40],
                   88200u,
                   4u);
    // block
    d_tests_little(&bytes[44],
                   4u,
                   2u);
    // bits
    d_tests_little(&bytes[46],
                   16u,
                   2u);
    memcpy(&bytes[48],
           "data",
           4u);
    d_tests_little(&bytes[52],
                   88200u,
                   4u);
    d_tests_little(&bytes[4],
                   44u + 88200u,
                   4u);
    memset(&bytes[56],
           0,
           88200u);
    length = 56u + 88200u;
    d_tests_check(d_audio_facts(bytes,
                                length,
                                &facts)          &&
                  (facts.format == D_AUDIO_WAV)  &&
                  (facts.samples == 22050u)      &&
                  (facts.channels == 2u)         &&
                  (facts.milliseconds == 1000u)  &&
                  (strcmp(d_audio_format_name(facts.format),
                          "wav") == 0),
                  "a WAV file's data over its block size, past an odd chunk");

    // no fmt chunk: not a WAV file it can measure
    memcpy(&bytes[24],
           "junk",
           4u);
    d_tests_check(!d_audio_facts(bytes,
                                 length,
                                 &facts),
                  "a WAV file with no fmt chunk has no facts");

    // neither
    d_tests_check( (!d_audio_facts((const unsigned char*)"hello",
                                   5u,
                                   &facts))           &&
                   (facts.format == D_AUDIO_UNKNOWN)  &&
                   (facts.milliseconds == 0u)         &&
                   (d_audio_format_name(facts.format)[0] == '\0'),
                   "text has no facts, and they are zero");
    d_tests_check(!d_audio_facts(NULL,
                                 0u,
                                 &facts),
                  "no bytes have no facts");

    return;
}


//==============================================================================
// A COURSE WITH LAYERS: the form a Storyline 3 course has
//==============================================================================

// the course below is the dawkboard sample's form (tools/dawkboard/examples/
// courses/make_sample.py in uxoxo), made smaller: two scenes, five slides.
//   1.1 Welcome     one clip, at 1 s, in a 6 s timeline
//   1.2 Two clips   at 1 s and 3.5 s, in 7 s
//   1.3 No audio    none, in 5 s
//   2.1 Layers      one clip; the layers "Correct" and "Try again", a clip each
//   2.2 Music       a music bed a slide layout plays too, so it is shared
// each clip is silence, MPEG-1 layer III frames, with an ID3v1 tag naming it
// so that no two hold the same bytes; its checksum is Python's hashlib.md5
// of those bytes.

// dj_tests_clip
//   struct: a clip: its file's name, its frames, its checksum; and where on
//   its layer it starts, in milliseconds.
struct dj_tests_clip
{
    const char* name;
    unsigned    frames;
    const char* md5;
    long        start;
};

static const struct dj_tests_clip dj_internal_clips[] =
{
    { "NARR_welcome.mp3", 161u, "beb93339b94365296e1d2aff8d659888", 1000L },
    { "NARR_two_1.mp3",    96u, "85a4eac150ee4c60ddd57316fb2a583a", 1000L },
    { "NARR_two_2.mp3",   119u, "5795501010314910e144dcca4c66b5bf", 3500L },
    { "NARR_layers.mp3",  230u, "6e39818039ee69cc6374390da7f1eb31", 1000L },
    { "NARR_correct.mp3",  92u, "e3ded3ce5fb83b7e3d4d10576914213d",  500L },
    { "NARR_again.mp3",   112u, "bd541131bf2234b4af932858c27f923a",  500L },
    { "MUSIC_bed.mp3",    460u, "236d06decf7be07a1b1f115c3eca0904",    0L }
};

// D_TESTS_CLIP_COUNT
//   constant: how many clips dj_internal_clips holds.
#define D_TESTS_CLIP_COUNT                                                     \
    (sizeof(dj_internal_clips) / sizeof(dj_internal_clips[0]))

// dj_tests_slide_def
//   struct: a slide: its scene and number, its name, its timeline's length,
//   its base layer's clips and its layers', by index into dj_internal_clips
//   (-1 none).
struct dj_tests_slide_def
{
    unsigned    scene;
    const char* name;
    long        length;
    int         base[2];
    const char* layer[2];
    int         layer_clip[2];
};

static const struct dj_tests_slide_def dj_internal_slides[] =
{
    { 1u, "Welcome",   6000L,  { 0, -1 }, { NULL, NULL },
      { -1, -1 } },
    { 1u, "Two clips", 7000L,  { 1, 2 },  { NULL, NULL },
      { -1, -1 } },
    { 1u, "No audio",  5000L,  { -1, -1 }, { NULL, NULL },
      { -1, -1 } },
    { 2u, "Layers",    8000L,  { 3, -1 }, { "Correct", "Try again" },
      { 4, 5 } },
    { 2u, "Music",     12000L, { 6, -1 }, { NULL, NULL },
      { -1, -1 } }
};

// D_TESTS_SLIDE_COUNT
//   constant: how many slides dj_internal_slides holds.
#define D_TESTS_SLIDE_COUNT                                                    \
    (sizeof(dj_internal_slides) / sizeof(dj_internal_slides[0]))

static const char dj_internal_xml_head[] =
    "\xEF\xBB\xBF<?xml version=\"1.0\" encoding=\"utf-8\"?>";
static const char dj_internal_rels_open[] =
    "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/"
    "relationships\">";

// dj_tests_text
//   struct: a text being built in a buffer of the caller's; `ok` is false
//   once it did not fit.
struct dj_tests_text
{
    char*  at;
    size_t size;
    size_t used;
    bool   ok;
};

/**
 * @brief Adds to a text being built, as printf formats it.
 *
 * @param[in,out] _text    the text; grown as needed.
 * @param[in]     _format  the format, as printf reads it, and its arguments
 *                         after.
 */
static
void
d_tests_say(
    struct dj_tests_text* _text,
    const char*          _format,
    ...
)
{
    va_list args;

    // a text that did not fit is not written to again
    if (!_text->ok)
    {
        return;
    }

    va_start(args,
             _format);

    const int wrote = vsnprintf(&_text->at[_text->used],
                                _text->size - _text->used,
                                _format,
                                args);

    va_end(args);

    // a line that does not fit spoils the text
    if ( (wrote < 0) ||
         ((size_t)wrote >= (_text->size - _text->used)) )
    {
        _text->ok = false;

        return;
    }

    _text->used += (size_t)wrote;

    return;
}

/**
 * @brief A GUID of the fixture's: made from a kind and an index, so the story
 *        is the same each time it is written.
 *
 * @param[out] _out    receives the result.
 * @param[in]  _kind   the kind.
 * @param[in]  _index  the index.
 */
static
void
d_tests_guid(
    char     _out[40],
    unsigned _kind,
    unsigned _index
)
{
    (void)snprintf(_out,
                   40u,
                   "%08x-%04x-4000-8000-%012x",
                   0xd0a3c000u + _kind,
                   _index & 0xFFFFu,
                   _index);

    return;
}

/**
 * @brief A clip's bytes: frames of silence and an ID3v1 tag.
 *
 * @param[in]  _frames      how many frames of silence.
 * @param[in]  _title       the tag's title.
 * @param[out] _out_length  receives the clip's length.
 * @return the bytes, for the caller to free; NULL when memory runs out.
 */
static
unsigned char*
d_tests_silence(
    unsigned    _frames,
    const char* _title,
    size_t*     _out_length
)
{
    static const unsigned char mono[4] = { 0xFF, 0xFB, 0x90, 0xC0 };
    const size_t               length  = (_frames * D_TESTS_FRAME_SIZE) +
                                         128u;
    unsigned char* const       bytes   = malloc(length);

    if (!bytes)
    {
        return NULL;
    }

    (void)d_tests_frames(bytes,
                         mono,
                         D_TESTS_FRAME_SIZE,
                         _frames);
    memset(&bytes[length - 128u],
           0,
           128u);
    memcpy(&bytes[length - 128u],
           "TAG",
           3u);
    memcpy(&bytes[length - 125u],
           _title,
           (strlen(_title) < 30u) ? strlen(_title) : 30u);
    *_out_length = length;

    return bytes;
}

/**
 * @brief Writes a clip of silence to a file, for a replacement's or an
 *        addition's source.
 *
 * @param[in] _path    the file's path.
 * @param[in] _frames  how many frames of silence.
 * @param[in] _title   the tag's title.
 * @return true when written; false otherwise.
 */
static
bool
d_tests_write_silence(
    const char* _path,
    unsigned    _frames,
    const char* _title
)
{
    size_t               length = 0;
    unsigned char* const bytes  = d_tests_silence(_frames,
                                                  _title,
                                                  &length);
    const bool           ok     = ( (bytes)                       &&
                                    (d_tests_write_bytes(_path,
                                                         bytes,
                                                         length)) );

    free(bytes);

    return ok;
}

/**
 * @brief How long a clip of silence plays, as Storyline measures it: whole
 *        frames of 1152 samples at 44.1 kHz, in milliseconds, truncated.
 *
 * @param[in] _frames  how many frames of silence.
 * @return the length, in milliseconds.
 */
static
long
d_tests_clip_ms(
    unsigned _frames
)
{
    return (long)(((unsigned long)_frames * 1152ul * 1000ul) / 44100ul);
}

/**
 * @brief A <sound> on a layer, as Storyline writes one.
 *
 * @param[in,out] _xml   the text being built.
 * @param[in]     _clip  the clip's number.
 * @param[in]     _z     its place in the layer's order.
 */
static
void
d_tests_sound_xml(
    struct dj_tests_text* _xml,
    size_t                _clip,
    unsigned              _z
)
{
    char g[5][40] = {0};

    for (unsigned k = 0; k < 5u; ++k)
    {
        d_tests_guid(g[k],
                     10u + k,
                     (unsigned)_clip);
    }

    char asset[40] = {0};

    d_tests_guid(asset,
                 1u,
                 (unsigned)_clip);
    d_tests_say(_xml,
                "<sound g=\"%s\" verG=\"%s\" typeName=\"\" id=\"-1\" "
                "name=\"%s\" state=\"106503\" zOrder=\"%u\" assetG=\"%s\">"
                "<tmProps g=\"%s\" verG=\"%s\" cur=\"0\" min=\"5000\" "
                "visible=\"true\" hideAll=\"false\" /><tmCtxLst version=\"1\">"
                "<sndTmCtx g=\"%s\" verG=\"%s\" start=\"%ld\" dur=\"%ld\" "
                "min=\"250\" max=\"0\" hasMax=\"false\" alwysShw=\"false\" "
                "untilEnd=\"false\" assetStart=\"0\" name=\"\" "
                "audioStart=\"0\" /></tmCtxLst><childLst /><trigLst />"
                "<stateLst /><sldSz w=\"1280\" h=\"720\" /><loc l=\"-38\" "
                "t=\"662\" r=\"-8\" b=\"691\" /><sndProps volume=\"50\" "
                "mute=\"false\" loop=\"false\" playAll=\"false\" "
                "advMode=\"auto\" /></sound>",
                g[0],
                g[1],
                dj_internal_clips[_clip].name,
                _z,
                asset,
                g[2],
                g[3],
                g[4],
                g[0],
                dj_internal_clips[_clip].start,
                d_tests_clip_ms(dj_internal_clips[_clip].frames));

    return;
}

/**
 * @brief The course's audio assets, each tied to its media part by its
 *        checksum, as story.xml lists them and theme.xml lists them again.
 *
 * @param[in] _xml  the XML reader.
 */
static
void
d_tests_media_xml(
    struct dj_tests_text* _xml
)
{
    d_tests_say(_xml,
                "<mediaLst><mediaLst>");

    for (size_t at = 0; at < D_TESTS_CLIP_COUNT; ++at)
    {
        const unsigned long samples  =
            (unsigned long)dj_internal_clips[at].frames * 1152ul;
        const unsigned long bytes    =
            ((unsigned long)dj_internal_clips[at].frames *
             D_TESTS_FRAME_SIZE) + 128ul;
        char                g[3][40] = {0};

        d_tests_guid(g[0],
                     1u,
                     (unsigned)at);
        d_tests_guid(g[1],
                     2u,
                     (unsigned)at);
        d_tests_guid(g[2],
                     3u,
                     (unsigned)at);
        d_tests_say(_xml,
                    "<audio g=\"%s\" verG=\"%s\" type=\"Mp3\" "
                    "displayName=\"%s\" origFile=\"C:\\Audio\\%s\" "
                    "source=\"C:\\Audio\\%s\" useCnt=\"0\" bytes=\"%lu\" "
                    "modDT=\"2026-12-03T09:00:00.0000000+00:00\" "
                    "addDT=\"2026-12-03T09:00:00.0000000+00:00\" "
                    "hasClosedCaptions=\"false\" origBytes=\"%lu\" "
                    "origModDT=\"2026-12-03T09:00:00.0000000+00:00\">"
                    "<langAltText /><md5Checksum><stream>%s</stream>"
                    "<source>%s</source></md5Checksum><props valid=\"true\" "
                    "file=\"C:\\Temp\\Articulate\\Storyline\\sample\\%s.wav\" "
                    "bytes=\"%lu\" channels=\"1\" samples=\"44100\" "
                    "bits=\"%lu\" sampleCnt=\"%lu\" startPt=\"78\" "
                    "mp3=\"false\" origFile=\"C:\\Audio\\%s\" /></audio>",
                    g[0],
                    g[1],
                    dj_internal_clips[at].name,
                    dj_internal_clips[at].name,
                    dj_internal_clips[at].name,
                    bytes,
                    bytes,
                    dj_internal_clips[at].md5,
                    dj_internal_clips[at].md5,
                    g[2],
                    (samples * 2ul) + 78ul,
                    samples * 2ul,
                    samples,
                    dj_internal_clips[at].name);
    }

    d_tests_say(_xml,
                "</mediaLst></mediaLst>");

    return;
}

/**
 * @brief A slide's part: its timeline, a title shown to its end, its base
 *        layer's sounds, and its layers, each its own timeline and sound.
 *
 * @param[in] _xml    the XML reader.
 * @param[in] _slide  the slide's index.
 */
static
void
d_tests_slide_xml(
    struct dj_tests_text* _xml,
    size_t                _slide
)
{
    const struct dj_tests_slide_def* const slide    =
        &dj_internal_slides[_slide];
    char                                   g[6][40] = {0};

    for (unsigned k = 0; k < 6u; ++k)
    {
        d_tests_guid(g[k],
                     20u + k,
                     (unsigned)_slide);
    }

    d_tests_say(_xml,
                "%s<sld g=\"%s\" name=\"%s\"><tmProps g=\"%s\" cur=\"0\" "
                "min=\"%ld\" visible=\"true\" hideAll=\"false\" /><shapeLst>"
                "<textBox g=\"%s\" verG=\"%s\" id=\"1\" name=\"t%zu\" "
                "zOrder=\"0\"><tmProps g=\"%s\" verG=\"%s\" cur=\"0\" "
                "min=\"5000\" visible=\"true\" hideAll=\"false\" />"
                "<tmCtxLst version=\"1\"><txtTmCtx g=\"%s\" verG=\"%s\" "
                "start=\"0\" dur=\"%ld\" min=\"250\" max=\"0\" "
                "hasMax=\"false\" alwysShw=\"false\" untilEnd=\"true\" "
                "assetStart=\"0\" name=\"\" /></tmCtxLst><childLst />"
                "<trigLst /><stateLst /><sldSz w=\"1280\" h=\"720\" />"
                "<loc l=\"80\" t=\"60\" r=\"1200\" b=\"160\" />"
                "<plain>%s</plain></textBox>",
                dj_internal_xml_head,
                g[0],
                slide->name,
                g[1],
                slide->length,
                g[2],
                g[3],
                _slide + 1u,
                g[4],
                g[5],
                g[2],
                g[3],
                slide->length,
                slide->name);

    for (unsigned k = 0; k < 2u; ++k)
    {
        if (slide->base[k] >= 0)
        {
            d_tests_sound_xml(_xml,
                              (size_t)slide->base[k],
                              k + 1u);
        }
    }

    d_tests_say(_xml,
                "</shapeLst>");

    // the layers over the base, each long enough for its clip, and 5 s
    if (slide->layer[0])
    {
        d_tests_say(_xml,
                    "<sldLayerLst>");

        for (unsigned k = 0;
             ( (k < 2u)          &&
               (slide->layer[k]) );
             ++k)
        {
            const struct dj_tests_clip* const clip =
                &dj_internal_clips[slide->layer_clip[k]];

            const long ends = clip->start + d_tests_clip_ms(clip->frames);
            const long grid = ((ends + 249L) / 250L) * 250L;

            char layer[2][40] = {0};

            d_tests_guid(layer[0],
                         30u + k,
                         (unsigned)_slide);
            d_tests_guid(layer[1],
                         32u + k,
                         (unsigned)_slide);
            d_tests_say(_xml,
                        "<sldLayer g=\"%s\" id=\"%u\" name=\"%s\">"
                        "<tmProps g=\"%s\" cur=\"0\" min=\"%ld\" "
                        "visible=\"false\" /><shapeLst>",
                        layer[0],
                        k + 1u,
                        slide->layer[k],
                        layer[1],
                        (grid > 5000L) ? grid : 5000L);
            d_tests_sound_xml(_xml,
                              (size_t)slide->layer_clip[k],
                              1u);
            d_tests_say(_xml,
                        "</shapeLst></sldLayer>");
        }

        d_tests_say(_xml,
                    "</sldLayerLst>");
    }

    d_tests_say(_xml,
                "</sld>");

    return;
}

/**
 * @brief Builds the course with layers and writes it to `_path`.
 *
 * @param[in] _path  the file's path.
 * @return true when written; false otherwise.
 */
static
bool
d_tests_make_course(
    const char* _path
)
{
    static char          buffer[65536];
    struct dj_tests_text xml      = { buffer, sizeof(buffer), 0u, true };
    struct dj_zip* const zip      = d_zip_new();
    bool                 ok       = (zip != NULL);
    char                 name[64] = {0};

    d_tests_say(&xml,
                "%s<Types xmlns=\"http://schemas.openxmlformats.org/"
                "package/2006/content-types\"><Default Extension=\"xml\" "
                "ContentType=\"application/story+xml\" /><Default "
                "Extension=\"mp3\" ContentType=\"audio/mp3\" /></Types>",
                dj_internal_xml_head);
    ok = ( (ok)      &&
           (xml.ok)  &&
           (d_tests_add_text(zip,
                             "[Content_Types].xml",
                             buffer)) );

    // the story: its assets, then its scenes and their slides
    xml.used = 0u;
    d_tests_say(&xml,
                "%s<story name=\"Safety\">",
                dj_internal_xml_head);
    d_tests_media_xml(&xml);
    d_tests_say(&xml,
                "<sceneLst>");

    for (unsigned scene = 1u; scene <= 2u; ++scene)
    {
        char g[40] = {0};

        d_tests_guid(g,
                     40u,
                     scene);
        d_tests_say(&xml,
                    "<scene g=\"%s\" name=\"Scene %u\"><sldIdLst>",
                    g,
                    scene);

        // the scene's slides
        for (size_t at = 0; at < D_TESTS_SLIDE_COUNT; ++at)
        {
            if (dj_internal_slides[at].scene == scene)
            {
                d_tests_say(&xml,
                            "<sldId>S%zu</sldId>",
                            at + 1u);
            }
        }

        d_tests_say(&xml,
                    "</sldIdLst></scene>");
    }

    d_tests_say(&xml,
                "</sceneLst></story>");
    ok = ( (ok)      &&
           (xml.ok)  &&
           (d_tests_add_text(zip,
                             "story/story.xml",
                             buffer)) );

    xml.used = 0u;
    d_tests_say(&xml,
                "%s%s",
                dj_internal_xml_head,
                dj_internal_rels_open);

    for (size_t at = 0; at < D_TESTS_SLIDE_COUNT; ++at)
    {
        d_tests_say(&xml,
                    "<Relationship Type=\"slide\" Target=\"/story/"
                    "slides/slide%zu.xml\" Id=\"S%zu\" />",
                    at + 1u,
                    at + 1u);
    }

    d_tests_say(&xml,
                "</Relationships>");
    ok = ( (ok)      &&
           (xml.ok)  &&
           (d_tests_add_text(zip,
                             "story/_rels/story.xml.rels",
                             buffer)) );

    xml.used = 0u;
    d_tests_say(&xml,
                "%s<theme name=\"Fixture\">",
                dj_internal_xml_head);
    d_tests_media_xml(&xml);
    d_tests_say(&xml,
                "</theme>");
    ok = ( (ok)      &&
           (xml.ok)  &&
           (d_tests_add_text(zip,
                             "story/theme/theme.xml",
                             buffer)) );

    // each slide, and the media it relates
    for (size_t at = 0; at < D_TESTS_SLIDE_COUNT; ++at)
    {
        const struct dj_tests_slide_def* const slide   =
            &dj_internal_slides[at];
        const int                              held[4] =
            { slide->base[0], slide->base[1], slide->layer_clip[0],
              slide->layer_clip[1] };

        xml.used = 0u;
        d_tests_slide_xml(&xml,
                          at);
        (void)snprintf(name,
                       sizeof(name),
                       "story/slides/slide%zu.xml",
                       at + 1u);
        ok = ( (ok)      &&
               (xml.ok)  &&
               (d_tests_add_text(zip,
                                 name,
                                 buffer)) );

        xml.used = 0u;
        d_tests_say(&xml,
                    "%s%s",
                    dj_internal_xml_head,
                    dj_internal_rels_open);

        for (unsigned k = 0; k < 4u; ++k)
        {
            if (held[k] >= 0)
            {
                d_tests_say(&xml,
                            "<Relationship Type=\"media\" "
                            "Target=\"/story/media/%s\" Id=\"M%u\" />",
                            dj_internal_clips[held[k]].name,
                            k);
            }
        }

        d_tests_say(&xml,
                    "</Relationships>");
        (void)snprintf(name,
                       sizeof(name),
                       "story/slides/_rels/slide%zu.xml.rels",
                       at + 1u);
        ok = ( (ok)      &&
               (xml.ok)  &&
               (d_tests_add_text(zip,
                                 name,
                                 buffer)) );
    }

    // the music bed is a layout's too
    xml.used = 0u;
    d_tests_say(&xml,
                "%s%s<Relationship Type=\"media\" Target=\"/story/"
                "media/MUSIC_bed.mp3\" Id=\"M0\" /></Relationships>",
                dj_internal_xml_head,
                dj_internal_rels_open);
    ok = ( (ok)      &&
           (xml.ok)  &&
           (d_tests_add_text(zip,
                             "story/slideLayouts/_rels/slideLayout1.xml.rels",
                             buffer)) );

    for (size_t at = 0;
         ( (ok)                      &&
           (at < D_TESTS_CLIP_COUNT) );
         ++at)
    {
        size_t               length = 0;
        unsigned char* const bytes  =
            d_tests_silence(dj_internal_clips[at].frames,
                            dj_internal_clips[at].name,
                            &length);

        (void)snprintf(name,
                       sizeof(name),
                       "story/media/%s",
                       dj_internal_clips[at].name);
        ok = ( (bytes)             &&
               (d_zip_add(zip,
                          name,
                          bytes,
                          length)) );
        free(bytes);
    }

    ok = ( (ok)            &&
           (d_zip_save(zip,
                       _path,
                       NULL,
                       0)) );
    d_zip_free(zip);

    return ok;
}

/*
d_tests_layers
  Tests the following:
  - each slide's layers: the base and those over it, named, each its
    timeline's length, a layer's own computed as Storyline would
  - each layer's sounds: the name a reader knows each by, its media part,
    where it starts and how long it plays, as the slide says
  - a layer named loosely: case, blanks and marks between words set aside;
    "" and "base" are the base, digits a layer's number
  - a slide, layer or sound that is not there is "" or -1
*/
static
void
d_tests_layers(
    const struct dj_story* _story
)
{
    printf("layers and sounds\n");

    d_tests_check(d_story_slide_count(_story) == 5u,
                  "five slides");
    d_tests_check((d_story_slide_scene(_story,
                                       4) == 2u) &&
                  (d_story_slide_number(_story,
                                        4) == 1u),
                  "slide 4 is 2.1");
    d_tests_check((d_story_layer_count(_story,
                                       1) == 0u) &&
                  (d_story_layer_count(_story,
                                       4) == 2u),
                  "1.1 has no layer over its base; 2.1 has two");
    d_tests_check((d_story_layer_length(_story,
                                        1,
                                        0) == 6000L) &&
                  (d_story_layer_length(_story,
                                        3,
                                        0) == 5000L),
                  "a base layer's timeline is its slide's");
    d_tests_check((strcmp(d_story_layer_name(_story,
                                             4,
                                             1),
                          "Correct") == 0)    &&
                  (strcmp(d_story_layer_name(_story,
                                             4,
                                             2),
                          "Try again") == 0)  &&
                  (d_story_layer_length(_story,
                                        4,
                                        1) == 5000L),
                  "2.1's layers, named, each its own timeline");
    d_tests_check((d_story_sound_count(_story,
                                       2,
                                       0) == 2u)  &&
                  (d_story_sound_count(_story,
                                       3,
                                       0) == 0u)  &&
                  (d_story_sound_count(_story,
                                       4,
                                       2) == 1u),
                  "each layer's sounds are counted");
    d_tests_check((strcmp(d_story_sound_label(_story,
                                              2,
                                              0,
                                              2),
                          "NARR_two_2.mp3") == 0)              &&
                  (strcmp(d_story_sound_media(_story,
                                              2,
                                              0,
                                              2),
                          "story/media/NARR_two_2.mp3") == 0)  &&
                  (d_story_sound_start(_story,
                                       2,
                                       0,
                                       2) == 3500L)            &&
                  (d_story_sound_length(_story,
                                        2,
                                        0,
                                        2) == 3108L),
                  "a sound's name, media part, start and length");
    d_tests_check((strcmp(d_story_sound_label(_story,
                                              4,
                                              1,
                                              1),
                          "NARR_correct.mp3") == 0) &&
                  (d_story_sound_start(_story,
                                       4,
                                       1,
                                       1) == 500L),
                  "a layer's sound");
    d_tests_check((d_story_resolve_layer(_story,
                                         4,
                                         "") == 0u)           &&
                  (d_story_resolve_layer(_story,
                                         4,
                                         "BASE") == 0u)       &&
                  (d_story_resolve_layer(_story,
                                         4,
                                         "correct") == 1u)    &&
                  (d_story_resolve_layer(_story,
                                         4,
                                         "try-again") == 2u)  &&
                  (d_story_resolve_layer(_story,
                                         4,
                                         "TRY_AGAIN") == 2u)  &&
                  (d_story_resolve_layer(_story,
                                         4,
                                         "2") == 2u),
                  "a layer by its name, loosely, or by its number");
    d_tests_check((d_story_resolve_layer(_story,
                                         4,
                                         "Wrong") ==
                   D_STORY_NONE)                                &&
                  (d_story_resolve_layer(_story,
                                         1,
                                         "1") == D_STORY_NONE)  &&
                  (d_story_resolve_layer(_story,
                                         9,
                                         "") == D_STORY_NONE),
                  "a layer that is not there is none");
    d_tests_check((d_story_layer_length(_story,
                                        1,
                                        1) == -1L)  &&
                  (d_story_sound_length(_story,
                                        1,
                                        0,
                                        2) == -1L)  &&
                  (d_story_sound_label(_story,
                                       9,
                                       0,
                                       1)[0] == '\0'),
                  "a layer or a sound that is not there is -1 or \"\"");

    return;
}

/*
d_tests_placing
  Tests the following:
  - a sound replaced plays its new audio's length, and a timeline it now
    runs past grows to Storyline's 250 ms grid
  - audio added to a layer is a new sound, where it was asked, its length
    measured; on a layer with none too
  - refused: audio the course holds already, a clip a layout shares, a file
    that is not audio, audio whose length cannot be read added; absent: a
    slide, a layer or a sound not there
  - a clip replaced by audio whose length cannot be read keeps its length,
    and the story notes it
  - the course saved and read back holds every change: lengths, sounds,
    a new asset in story.xml and theme.xml, a title shown to the end of a
    timeline that grew shown to its new end; the course read is unchanged
*/
static
void
d_tests_placing(
    struct dj_story* _story,
    const char*      _path,
    const char*      _work
)
{
    char why[512]     = {0};
    char welcome[512] = {0};
    char added[512]   = {0};
    char first[512]   = {0};
    char twin[512]    = {0};
    char music[512]   = {0};
    char text[512]    = {0};
    char garbage[512] = {0};
    char out[512]     = {0};

    printf("placing audio\n");

    (void)snprintf(welcome,
                   sizeof(welcome),
                   "%s/new_welcome.mp3",
                   _work);
    (void)snprintf(added,
                   sizeof(added),
                   "%s/new_add.mp3",
                   _work);
    (void)snprintf(first,
                   sizeof(first),
                   "%s/new_first.mp3",
                   _work);
    (void)snprintf(twin,
                   sizeof(twin),
                   "%s/twin.mp3",
                   _work);
    (void)snprintf(music,
                   sizeof(music),
                   "%s/new_music.mp3",
                   _work);
    (void)snprintf(text,
                   sizeof(text),
                   "%s/notes.txt",
                   _work);
    (void)snprintf(garbage,
                   sizeof(garbage),
                   "%s/garbage.mp3",
                   _work);
    (void)snprintf(out,
                   sizeof(out),
                   "%s/layers.relinked.story",
                   _work);
    d_tests_check(d_tests_write_silence(welcome,
                                        200u,
                                        "new_welcome.mp3")          &&
                  d_tests_write_silence(added,
                                        77u,
                                        "new_add.mp3")              &&
                  d_tests_write_silence(first,
                                        115u,
                                        "new_first.mp3")            &&
                  d_tests_write_silence(twin,
                                        dj_internal_clips[1].frames,
                                        dj_internal_clips[1].name)  &&
                  d_tests_write_silence(music,
                                        300u,
                                        "new_music.mp3")            &&
                  d_tests_write(text,
                                "not audio at all\n")               &&
                  d_tests_write(garbage,
                                "not audio at all\n"),
                  "the sources are written");

    // a clip replaced: 5224 ms from 1 s runs past 6 s, so 6.25 s
    d_tests_check(d_story_replace_sound(_story,
                                        1,
                                        0,
                                        1,
                                        welcome,
                                        why,
                                        sizeof(why)) == D_STORY_REPLACED,
                  "1.1's clip is replaced");
    d_tests_check((d_story_sound_length(_story,
                                        1,
                                        0,
                                        1) == 5224L) &&
                  (d_story_sound_start(_story,
                                       1,
                                       0,
                                       1) == 1000L),
                  "it plays as long as its new audio, where it was");
    d_tests_check(d_story_layer_length(_story,
                                       1,
                                       0) == 6250L,
                  "the timeline grows to the 250 ms grid");

    // a clip added after 1.2's last: 2011 ms from 6608 ms ends at 8619 ms
    d_tests_check(d_story_add_audio(_story,
                                    2,
                                    0,
                                    added,
                                    6608L,
                                    why,
                                    sizeof(why)) == D_STORY_REPLACED,
                  "a clip is added to 1.2");
    d_tests_check((d_story_sound_count(_story,
                                       2,
                                       0) == 3u)      &&
                  (d_story_sound_start(_story,
                                       2,
                                       0,
                                       3) == 6608L)   &&
                  (d_story_sound_length(_story,
                                        2,
                                        0,
                                        3) == 2011L)  &&
                  (d_story_layer_length(_story,
                                        2,
                                        0) == 8750L),
                  "it is the third sound, where asked, its timeline grown");

    // a clip added to a slide with none, inside its timeline
    d_tests_check(d_story_add_audio(_story,
                                    3,
                                    0,
                                    first,
                                    0L,
                                    why,
                                    sizeof(why)) == D_STORY_REPLACED,
                  "a clip is added to 1.3, which had none");
    d_tests_check((d_story_sound_count(_story,
                                       3,
                                       0) == 1u)      &&
                  (d_story_sound_length(_story,
                                        3,
                                        0,
                                        1) == 3004L)  &&
                  (d_story_layer_length(_story,
                                        3,
                                        0) == 5000L),
                  "it fits its timeline, which keeps its length");

    // refusals, and what is not there
    d_tests_check((d_story_add_audio(_story,
                                     4,
                                     2,
                                     twin,
                                     3500L,
                                     why,
                                     sizeof(why)) == D_STORY_FAILED) &&
                  (strstr(why,
                          "holds this audio already") != NULL),
                  "audio the course holds already is refused");
    d_tests_check((d_story_replace_sound(_story,
                                         5,
                                         0,
                                         1,
                                         music,
                                         why,
                                         sizeof(why)) == D_STORY_FAILED) &&
                  (strstr(why,
                          "used 2 times") != NULL),
                  "a clip a layout shares is refused");
    d_tests_check((d_story_replace_sound(_story,
                                         4,
                                         1,
                                         1,
                                         text,
                                         why,
                                         sizeof(why)) == D_STORY_FAILED)  &&
                  (d_story_add_audio(_story,
                                     4,
                                     2,
                                     text,
                                     3500L,
                                     why,
                                     sizeof(why)) == D_STORY_FAILED)      &&
                  (strstr(why,
                          "not an audio file") != NULL),
                  "a file that is not audio is refused");
    d_tests_check(d_story_add_audio(_story,
                                    4,
                                    2,
                                    garbage,
                                    3500L,
                                    why,
                                    sizeof(why)) == D_STORY_FAILED,
                  "audio whose length cannot be read is not added");
    d_tests_check((d_story_replace_sound(_story,
                                         4,
                                         1,
                                         1,
                                         garbage,
                                         why,
                                         sizeof(why)) == D_STORY_REPLACED)  &&
                  (d_story_sound_length(_story,
                                        4,
                                        1,
                                        1) == 2403L)                        &&
                  (strstr(d_story_notes(_story),
                          "could not be read")
                   != NULL),
                  "a clip replaced by it keeps its length, noted");
    d_tests_check((d_story_replace_sound(_story,
                                         9,
                                         0,
                                         1,
                                         welcome,
                                         why,
                                         sizeof(why)) == D_STORY_ABSENT)  &&
                  (d_story_replace_sound(_story,
                                         1,
                                         1,
                                         1,
                                         welcome,
                                         why,
                                         sizeof(why)) == D_STORY_ABSENT)  &&
                  (d_story_replace_sound(_story,
                                         1,
                                         0,
                                         2,
                                         welcome,
                                         why,
                                         sizeof(why)) == D_STORY_ABSENT)  &&
                  (d_story_add_audio(_story,
                                     1,
                                     3,
                                     added,
                                     0L,
                                     why,
                                     sizeof(why)) == D_STORY_ABSENT),
                  "a slide, a layer or a sound not there is absent");

    d_tests_check(d_story_save(_story,
                               out,
                               why,
                               sizeof(why)),
                  "the course is saved beside itself");

    // the course written, read back
    const struct dj_story_driver* const drivers[1] = { d_articulate_driver() };
    struct dj_story* const              back       = d_story_open(out,
                                                                  drivers,
                                                                  1u,
                                                                  why,
                                                                  sizeof(why));

    d_tests_check(back != NULL,
                  "the course written opens");

    if (back)
    {
        d_tests_check((d_story_sound_length(back,
                                            1,
                                            0,
                                            1) == 5224L) &&
                      (d_story_layer_length(back,
                                            1,
                                            0) == 6250L),
                      "it holds the clip replaced and its timeline");
        d_tests_check((d_story_sound_count(back,
                                           2,
                                           0) == 3u)      &&
                      (d_story_sound_start(back,
                                           2,
                                           0,
                                           3) == 6608L)   &&
                      (d_story_sound_length(back,
                                            2,
                                            0,
                                            3) == 2011L)  &&
                      (d_story_layer_length(back,
                                            2,
                                            0) == 8750L),
                      "and the clip added, where it was added");
        d_tests_check((d_story_sound_count(back,
                                           3,
                                           0) == 1u) &&
                      (d_story_sound_length(back,
                                            3,
                                            0,
                                            1) == 3004L),
                      "and the clip added to a slide that had none");
        d_tests_check(d_story_notes(back)[0] == '\0',
                      "every sound's asset and part are found");
        d_story_free(back);
    }

    char* const story = d_tests_part(out,
                                     "story/story.xml");
    char* const theme = d_tests_part(out,
                                     "story/theme/theme.xml");
    char* const one   = d_tests_part(out,
                                     "story/slides/slide1.xml");

    d_tests_check(( (story)                  &&
                    (strstr(story,
                            "new_add.mp3"))  &&
                    (theme)                  &&
                    (strstr(theme,
                            "new_add.mp3")) ),
                  "the new asset is in story.xml and theme.xml");
    d_tests_check(( (one)                     &&
                    (strstr(one,
                            "min=\"6250\""))  &&
                    (strstr(one,
                            "dur=\"6250\"")) ),
                  "a title shown to the timeline's end is shown to the new "
                  "end");
    free(story);
    free(theme);
    free(one);

    // the course read is never written
    struct dj_story* const again = d_story_open(_path,
                                                drivers,
                                                1u,
                                                why,
                                                sizeof(why));

    d_tests_check( (again)                             &&
                   (d_story_sound_length(again,
                                         1,
                                         0,
                                         1) == 4205L)  &&
                   (d_story_sound_count(again,
                                        2,
                                        0) == 2u),
                   "the course read is as it was");

    if (again)
    {
        d_story_free(again);
    }

    return;
}

/*
d_tests_odd_names
  Clips whose files' names hold what XML has no letter for, or would read back
as another. A platform that will not make such a file passes its case over.
  Tests the following:
  - a control character is U+FFFD in the asset written, a tab its number, and
    an ampersand its entity
  - so is a byte that is not UTF-8, and a letter beside it that is stays
  - the course written opens, and gives the clip's name as it was put
*/
static
void
d_tests_odd_names(
    const char* _path,
    const char* _work
)
{
    // dj_internal_odd
    //   struct: a file's name, how the story part spells it, and how it reads
    // back.
    struct dj_internal_odd
    {
        const char* name;
        const char* written;
        const char* label;
    };

    static const struct dj_internal_odd odd[] =
    {
        { "odd\x01\t&.mp3",
          "displayName=\"odd\xEF\xBF\xBD&#9;&amp;.mp3\"",
          "odd\xEF\xBF\xBD\t&.mp3" },
        { "caf\xC3\xA9 \xFF.mp3",
          "displayName=\"caf\xC3\xA9 \xEF\xBF\xBD.mp3\"",
          "caf\xC3\xA9 \xEF\xBF\xBD.mp3" }
    };
    const struct dj_story_driver* const drivers[1] = { d_articulate_driver() };

    printf("names XML has no letters for\n");

    // each in a course of its own
    for (size_t at = 0; at < (sizeof(odd) / sizeof(odd[0])); ++at)
    {
        char clip[512] = {0};
        char out[512]  = {0};
        char why[512]  = {0};

        (void)snprintf(clip,
                       sizeof(clip),
                       "%s/%s",
                       _work,
                       odd[at].name);
        (void)snprintf(out,
                       sizeof(out),
                       "%s/odd%zu.story",
                       _work,
                       at);

        // Windows makes no file with the first name, nor macOS with the second
        if (!d_tests_write_silence(clip,
                                   115u,
                                   "odd"))
        {
            printf("  passed over: no file of this name can be made here\n");

            continue;
        }

        struct dj_story* const story = d_story_open(_path,
                                                    drivers,
                                                    1u,
                                                    why,
                                                    sizeof(why));

        d_tests_check( (story)                                               &&
                       (d_story_add_audio(story,
                                          3,
                                          0,
                                          clip,
                                          0L,
                                          why,
                                          sizeof(why)) == D_STORY_REPLACED)  &&
                       (d_story_save(story,
                                     out,
                                     why,
                                     sizeof(why))),
                       "a clip so named is added, and the course saved");
        d_story_free(story);

        char* const text = d_tests_part(out,
                                        "story/story.xml");

        d_tests_check( (text) &&
                       (strstr(text,
                               odd[at].written) != NULL),
                       "the asset's name is XML");
        free(text);

        struct dj_story* const back = d_story_open(out,
                                                   drivers,
                                                   1u,
                                                   why,
                                                   sizeof(why));

        d_tests_check( (back) &&
                       (strcmp(d_story_sound_label(back,
                                                   3,
                                                   0,
                                                   1),
                               odd[at].label) == 0),
                       "and it reads back as it was put");
        d_story_free(back);
    }

    return;
}

/*
main
  Runs the checks in a directory of the caller's, or serves story.sh.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    // --fixture writes the story for the script's test
    if ( (_argc == 3) &&
         (strcmp(_argv[1],
                 "--fixture") == 0) )
    {
        return d_tests_make_story(_argv[2],
                                  true) ? 0 : 1;
    }

    // --course writes the course with layers
    if ( (_argc == 3) &&
         (strcmp(_argv[1],
                 "--course") == 0) )
    {
        return d_tests_make_course(_argv[2]) ? 0 : 1;
    }

    // --silence writes an MP3 of silence
    if ( (_argc == 5) &&
         (strcmp(_argv[1],
                 "--silence") == 0) )
    {
        const unsigned long frames = strtoul(_argv[3],
                                             NULL,
                                             10);

        return ( (frames > 0u)        &&
                 (frames <= 100000u)  &&
                 (d_tests_write_silence(_argv[2],
                                        (unsigned)frames,
                                        _argv[4])) ) ? 0 : 1;
    }

    // --part writes one part's bytes to stdout
    if ( (_argc == 4) &&
         (strcmp(_argv[1],
                 "--part") == 0) )
    {
        char* const text = d_tests_part(_argv[2],
                                        _argv[3]);

        // a part that is not there is a failure
        if (!text)
        {
            return 1;
        }

        (void)fputs(text,
                    stdout);
        free(text);

        return 0;
    }

    const char* const work      = (_argc > 1) ? _argv[1] : ".";
    char              path[512] = {0};
    char              why[256]  = {0};

    (void)snprintf(path,
                   sizeof(path),
                   "%s/course.story",
                   work);

    const struct dj_story_driver* const drivers[1] = { d_articulate_driver() };

    d_tests_check(d_tests_make_story(path,
                                     true),
                  "the story is written");

    struct dj_story* const story = d_story_open(path,
                                                drivers,
                                                1u,
                                                why,
                                                sizeof(why));

    d_tests_check(story != NULL,
                  "the story opens");
    d_tests_check((!d_story_open("x.txt",
                                 drivers,
                                 1u,
                                 why,
                                 sizeof(why))) &&
                  (strstr(why,
                          "no driver") != NULL),
                  "a file no driver claims is refused");

    // the checks that read a story need the story
    if (story)
    {
        d_tests_order(story);
        d_tests_keys(story);
        d_tests_replace(story,
                        path,
                        work);
        d_story_free(story);
    }

    d_tests_fallback(work);
    d_tests_audio();

    // the course with layers: read, then changed, saved and read back
    char                   layers[512] = {0};
    struct dj_story*       course      = NULL;

    (void)snprintf(layers,
                   sizeof(layers),
                   "%s/layers.story",
                   work);
    d_tests_check(d_tests_make_course(layers),
                  "the course is written");
    course = d_story_open(layers,
                          drivers,
                          1u,
                          why,
                          sizeof(why));
    d_tests_check(course != NULL,
                  "the course opens");

    // the checks that read the course need the course
    if (course)
    {
        d_tests_layers(course);
        d_tests_placing(course,
                        layers,
                        work);
        d_story_free(course);
        d_tests_odd_names(layers,
                          work);
    }

    printf("\n%d checks, %d failed\n",
           dj_internal_checks,
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}
