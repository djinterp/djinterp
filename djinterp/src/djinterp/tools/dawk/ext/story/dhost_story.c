/*******************************************************************************
* djinterp [tools]                                                 dhost_story.c
*
* Definitions for the declarations in dhost_story.h.
*   The model owns its strings and a driver owns its format: the driver is
* handed a media file's new bytes, never the path they came from, so every
* check the model makes - the slide, the kind, the sharing - is made before
* a driver sees anything, and made the same for every format.
*   The host functions keep one story open at a time. A function that needs
* one when none is open is a program error and stops the run; opening,
* replacing, adding and saving can fail in the world and report it as getline
* does, with -1, leaving story_error() to say why.
*   Layers and sounds are what the driver says they are: the model keeps
* them, numbers them, and checks a sound's media as it checks any audio's;
* how long a timeline must become is the driver's to know and to set.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/ext/story/dhost_story.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/dhost_story.h"  // corresponding header
// std
#include <stdio.h>   // FILE, fopen, fread, fclose, snprintf
#include <stdlib.h>  // malloc, calloc, realloc, free, strtoul
#include <string.h>  // memcpy, memset, strchr, strcmp, strlen, strrchr
// djinterp
#include "../../../../../../inc/djinterp/tools/dawk/dfs.h"  // d_fs_full_path
#include "../../../../../../inc/djinterp/tools/dawk/dhost.h"  // dj_awk_host_function
#include "../../../../../../inc/djinterp/c/util/dregex.h"   // capture groups
#include "../../../../../../inc/djinterp/tools/dawk/dvalue.h"  // d_awk_value_text
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/daudio.h"  // d_audio_facts


//==============================================================================
// 1.  INTERNAL TYPES
//==============================================================================

// 1.1    Model
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_media
//   struct: one media file, and how many slide references it has.
struct dj_internal_media
{
    char*                    name;
    enum dj_story_media_kind kind;
    size_t                   uses;
};

// 1.1.2
// dj_internal_sound
//   struct: audio placed on a layer: the media it plays, as an index into the
//   story's; the name a reader knows it by; its captions' name, or ""; where
//   it starts and how long it plays, in milliseconds.
struct dj_internal_sound
{
    size_t media;
    char*  label;
    char*  captions;
    long   start;
    long   length;
};

// 1.1.3
// dj_internal_layer
//   struct: a slide's layer: its name, "" for the base layer; its timeline's
//   length in milliseconds, -1 when not known; its sounds.
struct dj_internal_layer
{
    char*                     name;
    long                      length;
    struct dj_internal_sound* sounds;
    size_t                    sound_count;
    size_t                    sound_capacity;
};

// 1.1.4
// dj_internal_slide
//   struct: one slide, the media it holds as indices into the story's, and
//   its layers, the base layer first.
struct dj_internal_slide
{
    char*                     name;
    size_t                    scene;
    size_t                    number;
    size_t*                   media;
    size_t                    media_count;
    size_t                    media_capacity;
    struct dj_internal_layer* layers;
    size_t                    layer_count;
    size_t                    layer_capacity;
};

// 1.1.5
// dj_story
//   struct: the model, the driver that read it, and the driver's state.
struct dj_story
{
    const struct dj_story_driver* driver;
    void*                         state;
    char*                         path;
    struct dj_internal_slide*     slides;
    size_t                        slide_count;
    size_t                        slide_capacity;
    struct dj_internal_media*     media;
    size_t                        media_count;
    size_t                        media_capacity;
    size_t                        changes;
    char*                         notes;
};

// 1.2    Extension
//------------------------------------------------------------------------------
// 1.2.1
// dj_host_story
//   struct: the drivers, the story open, the last failure, and the rule last
//   compiled, kept because a program applies one rule to every file.
struct dj_host_story
{
    const struct dj_story_driver** drivers;
    size_t                         driver_count;
    struct dj_story*               story;
    char                           error[256];
    char*                          expression;
    struct dj_regex*               regex;
};


//==============================================================================
// 2.  HELPERS
//==============================================================================

/**
 * @brief Writes a reason into a caller's buffer, which may be NULL; always
 *        false.
 *
 * @param[out] _problem   receives the reason; NULL writes nothing.
 * @param[in]  _capacity  the size of `_problem`.
 * @param[in]  _message   the message.
 * @param[in]  _subject   what it is about, or NULL.
 * @return false, always.
 */
static
bool
d_internal_problem(
    char*       _problem,
    size_t      _capacity,
    const char* _message,
    const char* _subject
)
{
    // a caller that did not ask for the reason is given none
    if ( (_problem) &&
         (_capacity > 0) )
    {
        (void)snprintf(_problem,
                       _capacity,
                       (_subject) ? "%s: %s" : "%s",
                       _message,
                       _subject);
    }

    return false;
}

/**
 * @brief Copies a string; NULL copies as "".
 *
 * @param[in] _text  the text.
 * @return the copy, for the caller to free; NULL when it cannot be allocated.
 */
static
char*
d_internal_copy(
    const char* _text
)
{
    const char*  text   = (_text) ? _text : "";
    const size_t length = strlen(text);
    char* const  copy   = malloc(length + 1u);

    // a copy that cannot be held is reported by its absence
    if (copy)
    {
        memcpy(copy,
               text,
               length + 1u);
    }

    return copy;
}

/**
 * @brief The last part of a path, after any `/` or `\`: either separator, since
 *        a path from Windows may hold both.
 *
 * @param[in] _path  the path.
 * @return the last part.
 */
static
const char*
d_internal_base_name(
    const char* _path
)
{
    const char* base = _path;

    for (const char* at = _path; *at != '\0'; ++at)
    {
        // a separator moves the base past it
        if ( (*at == '/') ||
             (*at == '\\') )
        {
            base = at + 1;
        }
    }

    return base;
}

/**
 * @brief The extension of a path's last part, without its dot; "" when it has
 *        none.
 *
 * @param[in] _path  the path.
 * @return the extension; "" when it has none.
 */
static
const char*
d_internal_extension(
    const char* _path
)
{
    const char* const base = d_internal_base_name(_path);
    const char* const dot  = strrchr(base,
                                     '.');

    return ( (dot) &&
             (dot != base) ) ? (dot + 1) : "";
}

/**
 * @brief Compares two strings ignoring ASCII case, as extensions are compared.
 *
 * @param[in] _left   the one string.
 * @param[in] _right  the other.
 * @return true when they are the same in any case; false otherwise.
 */
static
bool
d_internal_same_text(
    const char* _left,
    const char* _right
)
{
    // the strings are walked together to the first difference
    for (;
         ( (*_left != '\0')  &&
           (*_right != '\0') );
         ++_left, ++_right)
    {
        const char left  = ( (*_left >= 'A') &&
                             (*_left <= 'Z') )
                         ? (char)(*_left - 'A' + 'a') : *_left;
        const char right = ( (*_right >= 'A') &&
                             (*_right <= 'Z') )
                         ? (char)(*_right - 'A' + 'a') : *_right;

        if (left != right)
        {
            return false;
        }
    }

    return (*_left == *_right);
}

/**
 * @brief A media file's kind, from its extension.
 *
 * @param[in] _name  the file's name.
 * @return the kind; D_STORY_MEDIA_OTHER for an extension none has.
 */
static
enum dj_story_media_kind
d_internal_kind_of(
    const char* _name
)
{
    static const char* const audio[] =
    {
        "mp3", "wav", "m4a", "aac", "ogg", "oga", "wma", "flac", "aif", "aiff"
    };
    static const char* const video[] =
    {
        "mp4", "m4v", "mov", "wmv", "avi", "webm", "flv", "mkv", "mpg", "mpeg"
    };
    static const char* const image[] =
    {
        "png", "jpg", "jpeg", "gif", "bmp", "svg", "webp", "tif", "tiff",
        "emf", "wmf"
    };

    const char* const extension = d_internal_extension(_name);

    for (size_t at = 0; at < (sizeof(audio) / sizeof(audio[0])); ++at)
    {
        if (d_internal_same_text(extension,
                                 audio[at]))
        {
            return D_STORY_MEDIA_AUDIO;
        }
    }

    for (size_t at = 0; at < (sizeof(video) / sizeof(video[0])); ++at)
    {
        if (d_internal_same_text(extension,
                                 video[at]))
        {
            return D_STORY_MEDIA_VIDEO;
        }
    }

    for (size_t at = 0; at < (sizeof(image) / sizeof(image[0])); ++at)
    {
        if (d_internal_same_text(extension,
                                 image[at]))
        {
            return D_STORY_MEDIA_IMAGE;
        }
    }

    return D_STORY_MEDIA_OTHER;
}

/**
 * @brief Reads a whole file into memory.
 *
 * @param[in]  _path        the path.
 * @param[out] _out_length  receives the file's length.
 * @return the bytes, for the caller to free; NULL when they cannot be read.
 */
static
unsigned char*
d_internal_slurp(
    const char* _path,
    size_t*     _out_length
)
{
    FILE* const stream = fopen(_path,
                               "rb");

    // a file that will not open has no bytes
    if (!stream)
    {
        return NULL;
    }

    size_t         capacity = 65536u;
    size_t         used     = 0;
    unsigned char* buffer   = malloc(capacity);

    while (buffer)
    {
        used += fread(&buffer[used],
                      1u,
                      capacity - used,
                      stream);

        // a short read means the file is exhausted
        if (used < capacity)
        {
            break;
        }

        unsigned char* const grown = realloc(buffer,
                                             capacity * 2u);

        // abandon the read when the buffer cannot grow
        if (!grown)
        {
            free(buffer);
            buffer = NULL;
            break;
        }

        buffer    = grown;
        capacity *= 2u;
    }

    // a read error is a file that could not be read
    if ( (buffer) &&
         (ferror(stream)) )
    {
        free(buffer);
        buffer = NULL;
    }

    (void)fclose(stream);
    *_out_length = used;

    return buffer;
}


//==============================================================================
// 3.  BUILDING
//==============================================================================

/*
d_story_add_slide
  The slide takes the next ordinal; the driver adds them in story order.
*/
size_t
d_story_add_slide(
    struct dj_story* _story,
    const char*      _name,
    size_t           _scene,
    size_t           _number
)
{
    // parameter validation first
    if (!_story)
    {
        return D_STORY_NONE;
    }

    // grow the slides when they are full
    if (_story->slide_count == _story->slide_capacity)
    {
        const size_t capacity = (_story->slide_capacity == 0)
                              ? 32u
                              : (_story->slide_capacity * 2u);

        struct dj_internal_slide* const grown =
            realloc(_story->slides,
                    capacity * sizeof(*grown));

        // report the failure rather than losing a slide
        if (!grown)
        {
            return D_STORY_NONE;
        }

        _story->slides         = grown;
        _story->slide_capacity = capacity;
    }

    struct dj_internal_slide* const slide =
        &_story->slides[_story->slide_count];

    memset(slide,
           0,
           sizeof(*slide));
    slide->name   = d_internal_copy(_name);
    slide->scene  = _scene;
    slide->number = _number;

    // a slide without its name is not added
    if (!slide->name)
    {
        return D_STORY_NONE;
    }

    return _story->slide_count++;
}

/**
 * @brief The index of a media file by name, or D_STORY_NONE.
 *
 * @param[in] _story  the story.
 * @param[in] _name   the file's name.
 * @return the file's index; D_STORY_NONE for none.
 */
static
size_t
d_internal_find_media(
    const struct dj_story* _story,
    const char*            _name
)
{
    for (size_t at = 0; at < _story->media_count; ++at)
    {
        if (strcmp(_story->media[at].name,
                   _name) == 0)
        {
            return at;
        }
    }

    return D_STORY_NONE;
}

/**
 * @brief Adds a media file the story has not seen.
 *
 * @param[in,out] _story  the story.
 * @param[in]     _name   the file's name.
 * @return the file's index; D_STORY_NONE when memory runs out.
 */
static
size_t
d_internal_new_media(
    struct dj_story* _story,
    const char*      _name
)
{
    // grow the media when they are full
    if (_story->media_count == _story->media_capacity)
    {
        const size_t capacity = (_story->media_capacity == 0)
                              ? 32u
                              : (_story->media_capacity * 2u);

        struct dj_internal_media* const grown =
            realloc(_story->media,
                    capacity * sizeof(*grown));

        // report the failure rather than losing a file
        if (!grown)
        {
            return D_STORY_NONE;
        }

        _story->media          = grown;
        _story->media_capacity = capacity;
    }

    struct dj_internal_media* const media = &_story->media[_story->media_count];

    media->name = d_internal_copy(_name);
    media->kind = d_internal_kind_of(_name);
    media->uses = 0;

    // a file without its name is not added
    if (!media->name)
    {
        return D_STORY_NONE;
    }

    return _story->media_count++;
}

/*
d_story_add_media
  A file a second slide names is the same file, used again: that count is
what stops a replacement through one slide from changing another.
*/
size_t
d_story_add_media(
    struct dj_story* _story,
    size_t           _slide,
    const char*      _media
)
{
    // parameter validation first
    if ( (!_story)                        ||
         (_slide >= _story->slide_count)  ||
         (!_media) )
    {
        return D_STORY_NONE;
    }

    size_t index = d_internal_find_media(_story,
                                         _media);

    // a file seen for the first time is added
    if (index == D_STORY_NONE)
    {
        index = d_internal_new_media(_story,
                                     _media);

        // abandon the reference when the file could not be added
        if (index == D_STORY_NONE)
        {
            return D_STORY_NONE;
        }
    }

    struct dj_internal_slide* const slide = &_story->slides[_slide];

    // a slide naming one file twice still uses it once
    for (size_t at = 0; at < slide->media_count; ++at)
    {
        if (slide->media[at] == index)
        {
            return index;
        }
    }

    // grow the slide's references when they are full
    if (slide->media_count == slide->media_capacity)
    {
        const size_t capacity = (slide->media_capacity == 0)
                              ? 4u
                              : (slide->media_capacity * 2u);

        size_t* const grown = realloc(slide->media,
                                      capacity * sizeof(*grown));

        // report the failure rather than losing a reference
        if (!grown)
        {
            return D_STORY_NONE;
        }

        slide->media          = grown;
        slide->media_capacity = capacity;
    }

    slide->media[slide->media_count++] = index;
    _story->media[index].uses++;

    return index;
}

/*
d_story_note
  Appends a line to the notes; a note that cannot be held is dropped, since a
note is never what a run depends on.
*/
bool
d_story_note(
    struct dj_story* _story,
    const char*      _note
)
{
    // parameter validation first
    if ( (!_story) ||
         (!_note) )
    {
        return false;
    }

    const size_t had    = (_story->notes) ? strlen(_story->notes) : 0u;
    const size_t length = strlen(_note);
    char* const  grown  = realloc(_story->notes,
                                  had + length + 2u);

    // a note that cannot be held is dropped
    if (!grown)
    {
        return false;
    }

    memcpy(&grown[had],
           _note,
           length);
    grown[had + length]      = '\n';
    grown[had + length + 1u] = '\0';
    _story->notes            = grown;

    return true;
}

/*
d_story_add_layer
  The first layer a slide is given is its base layer.
*/
size_t
d_story_add_layer(
    struct dj_story* _story,
    size_t           _slide,
    const char*      _name,
    long             _length
)
{
    // parameter validation first
    if ( (!_story) ||
         (_slide >= _story->slide_count) )
    {
        return D_STORY_NONE;
    }

    struct dj_internal_slide* const slide = &_story->slides[_slide];

    // grow the layers when they are full
    if (slide->layer_count == slide->layer_capacity)
    {
        const size_t capacity = (slide->layer_capacity == 0)
                              ? 4u
                              : (slide->layer_capacity * 2u);

        struct dj_internal_layer* const grown =
            realloc(slide->layers,
                    capacity * sizeof(*grown));

        // report the failure rather than losing a layer
        if (!grown)
        {
            return D_STORY_NONE;
        }

        slide->layers         = grown;
        slide->layer_capacity = capacity;
    }

    struct dj_internal_layer* const layer = &slide->layers[slide->layer_count];

    memset(layer,
           0,
           sizeof(*layer));
    layer->name   = d_internal_copy((_name) ? _name : "");
    layer->length = _length;

    // a layer without its name is not added
    if (!layer->name)
    {
        return D_STORY_NONE;
    }

    return slide->layer_count++;
}

/*
d_story_add_sound
  The sound's media is one the slide holds; one it does not yet is added to
it, as a driver adding audio adds both.
*/
size_t
d_story_add_sound(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    const char*      _media,
    const char*      _label,
    const char*      _captions,
    long             _start,
    long             _length
)
{
    // parameter validation first
    if ( (!_story)                                       ||
         (_slide >= _story->slide_count)                 ||
         (_layer >= _story->slides[_slide].layer_count)  ||
         (!_media) )
    {
        return D_STORY_NONE;
    }

    const size_t media = d_story_add_media(_story,
                                           _slide,
                                           _media);

    // a sound whose media could not be kept is not added
    if (media == D_STORY_NONE)
    {
        return D_STORY_NONE;
    }

    struct dj_internal_layer* const layer =
        &_story->slides[_slide].layers[_layer];

    // grow the sounds when they are full
    if (layer->sound_count == layer->sound_capacity)
    {
        const size_t capacity = (layer->sound_capacity == 0)
                              ? 4u
                              : (layer->sound_capacity * 2u);

        struct dj_internal_sound* const grown =
            realloc(layer->sounds,
                    capacity * sizeof(*grown));

        // report the failure rather than losing a sound
        if (!grown)
        {
            return D_STORY_NONE;
        }

        layer->sounds         = grown;
        layer->sound_capacity = capacity;
    }

    struct dj_internal_sound* const sound = &layer->sounds[layer->sound_count];

    memset(sound,
           0,
           sizeof(*sound));
    sound->media    = media;
    sound->label    = d_internal_copy((_label) ? _label : "");
    sound->captions = d_internal_copy((_captions) ? _captions : "");
    sound->start    = _start;
    sound->length   = _length;

    // a sound without its names is not added
    if ( (!sound->label) ||
         (!sound->captions) )
    {
        free(sound->label);
        free(sound->captions);

        return D_STORY_NONE;
    }

    return layer->sound_count++;
}

/*
d_story_set_sound_label
  The name a driver gives a sound whose audio it replaced.
*/
bool
d_story_set_sound_label(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    size_t           _sound,
    const char*      _label
)
{
    // parameter validation first
    if ( (!_story)                                       ||
         (!_label)                                       ||
         (_slide >= _story->slide_count)                 ||
         (_layer >= _story->slides[_slide].layer_count)  ||
         (_sound >= _story->slides[_slide].layers[_layer].sound_count) )
    {
        return false;
    }

    char* const copy = d_internal_copy(_label);

    // a name that cannot be held leaves the one there
    if (!copy)
    {
        return false;
    }

    struct dj_internal_sound* const sound =
        &_story->slides[_slide].layers[_layer].sounds[_sound];

    free(sound->label);
    sound->label = copy;

    return true;
}

/*
d_story_set_layer_length
  Bounds-checked, then set.
*/
bool
d_story_set_layer_length(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    long             _length
)
{
    // parameter validation first
    if ( (!_story)                        ||
         (_slide >= _story->slide_count)  ||
         (_layer >= _story->slides[_slide].layer_count) )
    {
        return false;
    }

    _story->slides[_slide].layers[_layer].length = _length;

    return true;
}

/*
d_story_set_sound_length
  Bounds-checked, then set.
*/
bool
d_story_set_sound_length(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    size_t           _sound,
    long             _length
)
{
    // parameter validation first
    if ( (!_story)                                       ||
         (_slide >= _story->slide_count)                 ||
         (_layer >= _story->slides[_slide].layer_count)  ||
         (_sound >= _story->slides[_slide].layers[_layer].sound_count) )
    {
        return false;
    }

    _story->slides[_slide].layers[_layer].sounds[_sound].length = _length;

    return true;
}


//==============================================================================
// 4.  OPENING AND SAVING
//==============================================================================

/*
d_story_open
  The first driver to claim the file reads it; a driver that claims it and
cannot read it is the answer, and no other is asked, since a file that is
plainly one format's and damaged is not another format's.
*/
struct dj_story*
d_story_open(
    const char*                          _path,
    const struct dj_story_driver* const* _drivers,
    size_t                               _count,
    char*                                _problem,
    size_t                               _capacity
)
{
    // parameter validation first
    if (!_path)
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "no story named",
                                 NULL);

        return NULL;
    }

    const struct dj_story_driver* driver = NULL;

    for (size_t at = 0;
         ( (at < _count) &&
           (!driver) );
         ++at)
    {
        // the first driver to claim the file is the one used
        if ( (_drivers[at]) &&
             (_drivers[at]->claims(_path)) )
        {
            driver = _drivers[at];
        }
    }

    // a file no driver claims is no story this build can read
    if (!driver)
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "no driver reads this kind of file",
                                 _path);

        return NULL;
    }

    struct dj_story* const story = calloc(1u,
                                          sizeof(*story));
    char* const            path  = d_internal_copy(_path);

    // report the failure rather than opening half a story
    if ( (!story) ||
         (!path) )
    {
        free(story);
        free(path);
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "out of memory",
                                 NULL);

        return NULL;
    }

    story->driver = driver;
    story->path   = path;

    // the driver reads the file into the model, or the story is not opened
    if (!driver->open(story,
                      _path,
                      &story->state,
                      _problem,
                      _capacity))
    {
        d_story_free(story);

        return NULL;
    }

    return story;
}

/*
d_story_free
  The driver's state goes first, then the model it filled.
*/
void
d_story_free(
    struct dj_story* _story
)
{
    if (_story)
    {
        // a driver that opened the story releases what it kept
        if ( (_story->state) &&
             (_story->driver->close) )
        {
            _story->driver->close(_story->state);
        }

        for (size_t at = 0; at < _story->slide_count; ++at)
        {
            struct dj_internal_slide* const slide = &_story->slides[at];

            for (size_t layer = 0; layer < slide->layer_count; ++layer)
            {
                struct dj_internal_layer* const each = &slide->layers[layer];

                for (size_t sound = 0; sound < each->sound_count; ++sound)
                {
                    free(each->sounds[sound].label);
                    free(each->sounds[sound].captions);
                }

                free(each->sounds);
                free(each->name);
            }

            free(slide->layers);
            free(slide->name);
            free(slide->media);
        }

        for (size_t at = 0; at < _story->media_count; ++at)
        {
            free(_story->media[at].name);
        }

        free(_story->slides);
        free(_story->media);
        free(_story->path);
        free(_story->notes);
        free(_story);
    }

    return;
}

/**
 * @brief Whether two paths name one file: by spelling, and by full name where
 *        both have one.
 *
 * @param[in] _left   the left side.
 * @param[in] _right  the right side.
 * @return true if so; false otherwise.
 *
 * A path that names nothing yet cannot be a file that exists.
 */
static
bool
d_internal_same_file(
    const char* _left,
    const char* _right
)
{
    // one spelling is one file
    if (strcmp(_left,
               _right) == 0)
    {
        return true;
    }

    char* const left  = d_fs_full_path(_left);
    char* const right = d_fs_full_path(_right);
    const bool  same  = ( (left)   &&
                          (right)  &&
                          (d_internal_same_text(left,
                                                right)) );

    free(left);
    free(right);

    return same;
}

/*
d_story_save
  The path is compared with the story's own, by full name, before the driver
is asked: on Windows names differ in case only, so the comparison ignores it.
*/
bool
d_story_save(
    struct dj_story* _story,
    const char*      _path,
    char*            _problem,
    size_t           _capacity
)
{
    // parameter validation first
    if ( (!_story)  ||
         (!_path)   ||
         (_path[0] == '\0') )
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "no file to save to",
                                  NULL);
    }

    // the file the story was read from is never written
    if (d_internal_same_file(_story->path,
                             _path))
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "will not save over the story it was read "
                                  "from",
                                  _path);
    }

    return _story->driver->save(_story->state,
                                _path,
                                _problem,
                                _capacity);
}

/*
d_story_changes
  Replacements made since the story was opened.
*/
size_t
d_story_changes(
    const struct dj_story* _story
)
{
    return (_story) ? _story->changes : 0u;
}

/*
d_story_notes
  Every note so far, one per line; "" when there are none.
*/
const char*
d_story_notes(
    const struct dj_story* _story
)
{
    return ( (_story) &&
             (_story->notes) ) ? _story->notes : "";
}

/*
d_story_driver_name
  The name of the driver that read the story.
*/
const char*
d_story_driver_name(
    const struct dj_story* _story
)
{
    return (_story) ? _story->driver->name : "";
}


//==============================================================================
// 5.  SLIDES
//==============================================================================

/*
d_story_slide_count
  Every slide, in story order.
*/
size_t
d_story_slide_count(
    const struct dj_story* _story
)
{
    return (_story) ? _story->slide_count : 0u;
}

/**
 * @brief Reads a run of decimal digits as a number, refusing an empty run, any
 *        other byte, and a value past what an index holds.
 *
 * @param[in]  _text    the text.
 * @param[in]  _length  the length of `_text`, in bytes.
 * @param[out] _out     receives the number.
 * @return true when the text is such a number; false otherwise.
 */
static
bool
d_internal_number(
    const char* _text,
    size_t      _length,
    size_t*     _out
)
{
    size_t value = 0;

    // an empty run is no number
    if (_length == 0)
    {
        return false;
    }

    for (size_t at = 0; at < _length; ++at)
    {
        // a byte that is not a digit, or a value that would wrap, is refused
        if ( (_text[at] < '0')  ||
             (_text[at] > '9')  ||
             (value > (((size_t)-1 - 9u) / 10u)) )
        {
            return false;
        }

        value = (value * 10u) + (size_t)(_text[at] - '0');
    }

    *_out = value;

    return true;
}

/*
d_story_resolve
  Digits first, since a slide named "8" is rarer than a rule saying 8; then
scene and slide; then a name.
*/
size_t
d_story_resolve(
    const struct dj_story* _story,
    const char*            _key
)
{
    // parameter validation first
    if ( (!_story) ||
         (!_key) )
    {
        return 0;
    }

    const size_t length = strlen(_key);
    size_t       number = 0;

    // digits are an ordinal through the whole story
    if (d_internal_number(_key,
                          length,
                          &number))
    {
        return ( (number >= 1u) &&
                 (number <= _story->slide_count) ) ? number : 0u;
    }

    const char* const dot   = strchr(_key,
                                     '.');
    size_t            scene = 0;

    // S.N is slide N of scene S
    if ( (dot)                        &&
         (d_internal_number(_key,
                            (size_t)(dot - _key),
                            &scene))  &&
         (d_internal_number(dot + 1,
                            strlen(dot + 1),
                            &number)) )
    {
        for (size_t at = 0; at < _story->slide_count; ++at)
        {
            if ( (_story->slides[at].scene == scene) &&
                 (_story->slides[at].number == number) )
            {
                return at + 1u;
            }
        }

        return 0;
    }

    // anything else is a slide's name
    for (size_t at = 0; at < _story->slide_count; ++at)
    {
        if (strcmp(_story->slides[at].name,
                   _key) == 0)
        {
            return at + 1u;
        }
    }

    return 0;
}

/**
 * @brief The slide an ordinal names, or NULL.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @return the slide; NULL for one that is not there.
 */
static
const struct dj_internal_slide*
d_internal_slide(
    const struct dj_story* _story,
    size_t                 _slide
)
{
    return ( (_story)        &&
             (_slide >= 1u)  &&
             (_slide <= _story->slide_count) ) ? &_story->slides[_slide - 1u]
                                               : NULL;
}

/*
d_story_slide_name
  What the driver recorded for the slide.
*/
const char*
d_story_slide_name(
    const struct dj_story* _story,
    size_t                 _slide
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);

    return (slide) ? slide->name : "";
}

/*
d_story_slide_scene
  What the driver recorded for the slide.
*/
size_t
d_story_slide_scene(
    const struct dj_story* _story,
    size_t                 _slide
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);

    return (slide) ? slide->scene : 0u;
}

/*
d_story_slide_number
  What the driver recorded for the slide.
*/
size_t
d_story_slide_number(
    const struct dj_story* _story,
    size_t                 _slide
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);

    return (slide) ? slide->number : 0u;
}


//==============================================================================
// 6.  MEDIA
//==============================================================================

/**
 * @brief The index into the story's media of a slide's k-th audio file, or
 *        D_STORY_NONE.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _audio  the audio's number, from 1.
 * @return the media file's index; D_STORY_NONE for one that is not there.
 */
static
size_t
d_internal_audio(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _audio
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);
    size_t                                seen  = 0;

    for (size_t at = 0;
         ( (slide)                   &&
           (at < slide->media_count) );
         ++at)
    {
        const size_t index = slide->media[at];

        // only audio is counted, in the slide's order
        if ( (_story->media[index].kind == D_STORY_MEDIA_AUDIO) &&
             (++seen == _audio) )
        {
            return index;
        }
    }

    return D_STORY_NONE;
}

/*
d_story_audio_count
  A slide's audio files.
*/
size_t
d_story_audio_count(
    const struct dj_story* _story,
    size_t                 _slide
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);
    size_t                                count = 0;

    for (size_t at = 0;
         ( (slide)                   &&
           (at < slide->media_count) );
         ++at)
    {
        count += (_story->media[slide->media[at]].kind == D_STORY_MEDIA_AUDIO)
               ? 1u
               : 0u;
    }

    return count;
}

/*
d_story_audio_name
  The name the format gives a slide's k-th audio file.
*/
const char*
d_story_audio_name(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _audio
)
{
    const size_t index = d_internal_audio(_story,
                                          _slide,
                                          _audio);

    return (index != D_STORY_NONE) ? _story->media[index].name : "";
}

/**
 * @brief Replaces a media file of the story with a file from disk, every check
 *        made before the file is read.
 *
 * @param[in,out] _story     the story.
 * @param[in]     _index     the media file's index.
 * @param[in]     _source    the replacement's path.
 * @param[out]    _problem   receives why it was refused.
 * @param[in]     _capacity  the size of `_problem`.
 * @return D_STORY_REPLACED; D_STORY_FAILED, `_problem` saying why, otherwise.
 *
 * A refusal costs nothing, and a rule that matches a thousand files is refused
 * a thousand times quickly.
 */
static
enum dj_story_result
d_internal_replace_media(
    struct dj_story* _story,
    size_t           _index,
    const char*      _source,
    char*            _problem,
    size_t           _capacity
)
{
    const struct dj_internal_media* const media = &_story->media[_index];

    // a file two slides use cannot be replaced through one of them
    if (media->uses > 1u)
    {
        char message[96] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "used by %zu slides, so replacing it would change "
                       "them all",
                       media->uses);
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 media->name,
                                 message);

        return D_STORY_FAILED;
    }

    // audio is replaced only by a file of its own kind
    if (!d_internal_same_text(d_internal_extension(_source),
                              d_internal_extension(media->name)))
    {
        char message[96] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "a .%s file cannot replace .%s audio",
                       d_internal_extension(_source),
                       d_internal_extension(media->name));
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 _source,
                                 message);

        return D_STORY_FAILED;
    }

    size_t               length = 0;
    unsigned char* const bytes  = d_internal_slurp(_source,
                                                   &length);

    // a file that cannot be read replaces nothing
    if (!bytes)
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "cannot read",
                                 _source);

        return D_STORY_FAILED;
    }

    const bool replaced = _story->driver->replace(_story->state,
                                                  media->name,
                                                  bytes,
                                                  length,
                                                  _source,
                                                  _problem,
                                                  _capacity);

    free(bytes);

    // a driver that refused or failed has the last word
    if (!replaced)
    {
        return D_STORY_FAILED;
    }

    _story->changes++;

    return D_STORY_REPLACED;
}

/*
d_story_replace_audio
  A slide's k-th audio, replaced.
*/
enum dj_story_result
d_story_replace_audio(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _audio,
    const char*      _source,
    char*            _problem,
    size_t           _capacity
)
{
    // parameter validation first
    if ( (!_story) ||
         (!_source) )
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "no story or no file",
                                 NULL);

        return D_STORY_FAILED;
    }

    const size_t index = d_internal_audio(_story,
                                          _slide,
                                          _audio);

    // a slide or an audio file that is not there is absent, not failed
    if (index == D_STORY_NONE)
    {
        return D_STORY_ABSENT;
    }

    return d_internal_replace_media(_story,
                                    index,
                                    _source,
                                    _problem,
                                    _capacity);
}


//==============================================================================
// 7.  LAYERS AND SOUNDS
//==============================================================================

/**
 * @brief The layer a slide and a layer number name.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @return the layer; NULL for one that is not there.
 */
static
const struct dj_internal_layer*
d_internal_layer(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);

    return ( (slide) &&
             (_layer < slide->layer_count) ) ? &slide->layers[_layer]
                                             : NULL;
}

/**
 * @brief The sound a slide, a layer and a sound number name.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @param[in] _sound  the sound's number, from 1.
 * @return the sound; NULL for one that is not there.
 */
static
const struct dj_internal_sound*
d_internal_sound(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
)
{
    const struct dj_internal_layer* const layer = d_internal_layer(_story,
                                                                   _slide,
                                                                   _layer);

    return ( (layer)         &&
             (_sound >= 1u)  &&
             (_sound <= layer->sound_count) ) ? &layer->sounds[_sound - 1u]
                                              : NULL;
}

/*
d_story_layer_count
  The layers over the base layer.
*/
size_t
d_story_layer_count(
    const struct dj_story* _story,
    size_t                 _slide
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);

    return ( (slide) &&
             (slide->layer_count > 0u) ) ? (slide->layer_count - 1u) : 0u;
}

/*
d_story_layer_name
  What the driver recorded for the layer.
*/
const char*
d_story_layer_name(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer
)
{
    const struct dj_internal_layer* const layer = d_internal_layer(_story,
                                                                   _slide,
                                                                   _layer);

    return (layer) ? layer->name : "";
}

/*
d_story_layer_length
  What the driver recorded for the layer.
*/
long
d_story_layer_length(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer
)
{
    const struct dj_internal_layer* const layer = d_internal_layer(_story,
                                                                   _slide,
                                                                   _layer);

    return (layer) ? layer->length : -1L;
}

/**
 * @brief A name as a loose comparison takes it: ASCII letters in lower case;
 *        the accented letters of Latin-1, and oe, OE and Y with diaeresis, as
 *        their plain letters; every run of blanks, '-', '_', '.' and
 *        apostrophes - straight or typographic - as one blank, none at either
 *        end.
 *
 * @param[in]  _text  the name.
 * @param[out] _out   receives the folded name, terminated.
 * @param[in]  _size  the size of `_out`.
 * @return true when it fit; false otherwise.
 *
 * So a file named for the layer "Bonnes pratiques" can call it
 * bonnes-pratiques, and "Epuisement" epuisement.
 *
 * Long as the table of Latin-1 letters is laid out here, then each kind of byte
 * folded in turn.
 */
static
bool
d_internal_fold(
    const char* _text,
    char*       _out,
    size_t      _size
)
{
    // U+00C0 to U+00FF, as plain letters; "" leaves the letter out
    static const char* const latin[64] =
    {
        "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e",
        "i", "i", "i", "i", "d", "n", "o", "o", "o", "o", "o", "x",
        "o", "u", "u", "u", "u", "y", "th", "ss",
        "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e",
        "i", "i", "i", "i", "d", "n", "o", "o", "o", "o", "o", "",
        "o", "u", "u", "u", "u", "y", "th", "y"
    };

    const unsigned char* at    = (const unsigned char*)_text;
    size_t               used  = 0;
    bool                 blank = false;

    while (*at != '\0')
    {
        const char* plain  = NULL;
        char        one[2] = { 0, 0 };
        size_t      step   = 1u;

        // a separator: blanks, dashes, underscores, dots, apostrophes
        if ( (*at == ' ')   ||
             (*at == '\t')  ||
             (*at == '-')   ||
             (*at == '_')   ||
             (*at == '.')   ||
             (*at == '\'') )
        {
            blank = (used > 0u);
            at++;

            continue;
        }

        // the typographic apostrophe, U+2019
        if ( (at[0] == 0xE2u)  &&
             (at[1] == 0x80u)  &&
             (at[2] == 0x99u) )
        {
            blank = (used > 0u);
            at   += 3u;

            continue;
        }

        // an accented Latin-1 letter
        if ( (at[0] == 0xC3u)  &&
             (at[1] >= 0x80u)  &&
             (at[1] <= 0xBFu) )
        {
            plain = latin[at[1] - 0x80u];
            step  = 2u;
        }
        // oe, OE, Y with diaeresis
        else if ( (at[0] == 0xC5u)     &&
                  ( (at[1] == 0x92u)  ||
                    (at[1] == 0x93u)  ||
                    (at[1] == 0xB8u) ) )
        {
            plain = (at[1] == 0xB8u) ? "y" : "oe";
            step  = 2u;
        }
        else
        {
            one[0] = ( (*at >= 'A') &&
                       (*at <= 'Z') )
                         ? (char)(*at - 'A' + 'a')
                         : (char)*at;
            plain  = one;
        }

        const size_t length = strlen(plain) + ((blank) ? 1u : 0u);

        // the name must fit, with its end
        if ((used + length + 1u) > _size)
        {
            return false;
        }

        if (blank)
        {
            _out[used++] = ' ';
            blank        = false;
        }

        memcpy(&_out[used],
               plain,
               strlen(plain));
        used += strlen(plain);
        at   += step;
    }

    _out[used] = '\0';

    return true;
}

/*
d_story_resolve_layer
  "" and "base" are the base layer; a layer's name, in any case, is that
layer; digits that name no layer count the layers over the base, 0 the base
itself; anything else is a layer's name compared loosely.  Blanks around a
key are not part of it.
  Long as each way a key may name a layer - the base, a name, digits, a name
loosely - is tried in turn.
*/
size_t
d_story_resolve_layer(
    const struct dj_story* _story,
    size_t                 _slide,
    const char*            _key
)
{
    const struct dj_internal_slide* const slide = d_internal_slide(_story,
                                                                   _slide);

    // a slide that is not there, or has no layers, has none to name
    if ( (!slide) ||
         (slide->layer_count == 0u) )
    {
        return D_STORY_NONE;
    }

    const char* key = (_key) ? _key : "";
    size_t      end = strlen(key);

    // the blanks around it
    while ( (*key == ' ') ||
            (*key == '\t') )
    {
        key++;
        end--;
    }

    while ( (end > 0u) &&
            ( (key[end - 1u] == ' ') ||
              (key[end - 1u] == '\t') ) )
    {
        end--;
    }

    char trimmed[256] = {0};

    // a key past any name's length names nothing
    if (end >= sizeof(trimmed))
    {
        return D_STORY_NONE;
    }

    memcpy(trimmed,
           key,
           end);
    trimmed[end] = '\0';

    // the base layer, by any of its names
    if ( (end == 0u) ||
         (d_internal_same_text(trimmed,
                               "base")) )
    {
        return 0u;
    }

    // a layer's name, as it is
    for (size_t at = 1u; at < slide->layer_count; ++at)
    {
        if (d_internal_same_text(slide->layers[at].name,
                                 trimmed))
        {
            return at;
        }
    }

    bool digits = true;

    for (size_t at = 0; at < end; ++at)
    {
        digits = ( (digits)              &&
                   (trimmed[at] >= '0')  &&
                   (trimmed[at] <= '9') );
    }

    // digits count the layers over the base
    if (digits)
    {
        const unsigned long counted = strtoul(trimmed,
                                              NULL,
                                              10);

        return (counted < slide->layer_count) ? (size_t)counted : D_STORY_NONE;
    }

    char key_folded[256]  = {0};
    char name_folded[256] = {0};

    // a layer's name, loosely
    if (!d_internal_fold(trimmed,
                         key_folded,
                         sizeof(key_folded)))
    {
        return D_STORY_NONE;
    }

    for (size_t at = 1u; at < slide->layer_count; ++at)
    {
        if ( (d_internal_fold(slide->layers[at].name,
                              name_folded,
                              sizeof(name_folded))) &&
             (strcmp(name_folded,
                     key_folded) == 0) )
        {
            return at;
        }
    }

    return D_STORY_NONE;
}

/*
d_story_sound_count
  A layer's sounds.
*/
size_t
d_story_sound_count(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer
)
{
    const struct dj_internal_layer* const layer = d_internal_layer(_story,
                                                                   _slide,
                                                                   _layer);

    return (layer) ? layer->sound_count : 0u;
}

/*
d_story_sound_label
  What the driver recorded for the sound.
*/
const char*
d_story_sound_label(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
)
{
    const struct dj_internal_sound* const sound = d_internal_sound(_story,
                                                                   _slide,
                                                                   _layer,
                                                                   _sound);

    return (sound) ? sound->label : "";
}

/*
d_story_sound_media
  The media file the sound plays, by its name.
*/
const char*
d_story_sound_media(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
)
{
    const struct dj_internal_sound* const sound = d_internal_sound(_story,
                                                                   _slide,
                                                                   _layer,
                                                                   _sound);

    return (sound) ? _story->media[sound->media].name : "";
}

/*
d_story_sound_captions
  What the driver recorded for the sound.
*/
const char*
d_story_sound_captions(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
)
{
    const struct dj_internal_sound* const sound = d_internal_sound(_story,
                                                                   _slide,
                                                                   _layer,
                                                                   _sound);

    return (sound) ? sound->captions : "";
}

/*
d_story_sound_start
  What the driver recorded for the sound.
*/
long
d_story_sound_start(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
)
{
    const struct dj_internal_sound* const sound = d_internal_sound(_story,
                                                                   _slide,
                                                                   _layer,
                                                                   _sound);

    return (sound) ? sound->start : -1L;
}

/*
d_story_sound_length
  What the driver recorded for the sound.
*/
long
d_story_sound_length(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
)
{
    const struct dj_internal_sound* const sound = d_internal_sound(_story,
                                                                   _slide,
                                                                   _layer,
                                                                   _sound);

    return (sound) ? sound->length : -1L;
}

/*
d_story_replace_sound
  The sound's media, replaced as any audio is.
*/
enum dj_story_result
d_story_replace_sound(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    size_t           _sound,
    const char*      _source,
    char*            _problem,
    size_t           _capacity
)
{
    // parameter validation first
    if ( (!_story) ||
         (!_source) )
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "no story or no file",
                                 NULL);

        return D_STORY_FAILED;
    }

    const struct dj_internal_sound* const sound = d_internal_sound(_story,
                                                                   _slide,
                                                                   _layer,
                                                                   _sound);

    // a slide, a layer or a sound that is not there is absent, not failed
    if (!sound)
    {
        return D_STORY_ABSENT;
    }

    return d_internal_replace_media(_story,
                                    sound->media,
                                    _source,
                                    _problem,
                                    _capacity);
}

/*
d_story_add_audio
  Checked as a replacement is, before the file is read: the slide and the
layer, then that the file is audio, then that the driver can add it.
*/
enum dj_story_result
d_story_add_audio(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    const char*      _source,
    long             _start,
    char*            _problem,
    size_t           _capacity
)
{
    // parameter validation first
    if ( (!_story) ||
         (!_source) )
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "no story or no file",
                                 NULL);

        return D_STORY_FAILED;
    }

    // a slide or a layer that is not there is absent, not failed
    if (!d_internal_layer(_story,
                          _slide,
                          _layer))
    {
        return D_STORY_ABSENT;
    }

    // only audio is added as a sound
    if (d_internal_kind_of(_source) != D_STORY_MEDIA_AUDIO)
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 _source,
                                 "not an audio file");

        return D_STORY_FAILED;
    }

    // a format whose driver cannot add audio has none added
    if (!_story->driver->add_audio)
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "this format's driver cannot add audio",
                                 _story->driver->name);

        return D_STORY_FAILED;
    }

    size_t               length = 0;
    unsigned char* const bytes  = d_internal_slurp(_source,
                                                   &length);

    // a file that cannot be read adds nothing
    if (!bytes)
    {
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "cannot read",
                                 _source);

        return D_STORY_FAILED;
    }

    const bool added = _story->driver->add_audio(_story->state,
                                                 _slide - 1u,
                                                 _layer,
                                                 _source,
                                                 bytes,
                                                 length,
                                                 (_start > 0L) ? _start : 0L,
                                                 _problem,
                                                 _capacity);

    free(bytes);

    // a driver that refused or failed has the last word
    if (!added)
    {
        return D_STORY_FAILED;
    }

    _story->changes++;

    return D_STORY_REPLACED;
}


//==============================================================================
// 8.  RULES
//==============================================================================

/**
 * @brief Takes the key out of a match: the group asked for, when one is and it
 *        took part, or else the last run of digits within the match, short of
 *        the name's extension: the 3 of .mp3 is no slide number.
 *
 * @param[in]  _name      the file's name.
 * @param[in]  _groups    the match's groups.
 * @param[in]  _group     the group asked for, or 0 for none.
 * @param[out] _key       receives the key, terminated.
 * @param[in]  _key_size  the size of `_key`.
 */
static
void
d_internal_key(
    const char*                  _name,
    const struct dj_regex_match* _groups,
    size_t                       _group,
    char*                        _key,
    size_t                       _key_size
)
{
    size_t start  = 0;
    size_t length = 0;

    // a group asked for is the key, whatever it holds; one that took no
    // part in the match gives none
    if (_group > 0)
    {
        start  = _groups[_group].start;
        length = (start != D_REGEX_NO_MATCH) ? _groups[_group].length : 0u;
        start  = (start != D_REGEX_NO_MATCH) ? start : 0u;
    }
    else
    {
        const char* const dot = strrchr(_name,
                                        '.');
        size_t            at  = _groups[0].start + _groups[0].length;

        // the extension, when the match reaches into it, is left out
        if ( (dot)                                       &&
             ((size_t)(dot - _name) > _groups[0].start)  &&
             ((size_t)(dot - _name) < at) )
        {
            at = (size_t)(dot - _name);
        }

        // the last digit of the match ends the run
        while ( (at > _groups[0].start)    &&
                ( (_name[at - 1u] < '0') ||
                  (_name[at - 1u] > '9') ) )
        {
            at--;
        }

        const size_t end = at;

        // and the run goes back to the first digit before it
        while ( (at > _groups[0].start)  &&
                (_name[at - 1u] >= '0')  &&
                (_name[at - 1u] <= '9') )
        {
            at--;
        }

        start  = at;
        length = end - at;
    }

    // a key longer than its buffer is cut, and still terminated
    if (length >= _key_size)
    {
        length = _key_size - 1u;
    }

    memcpy(_key,
           &_name[start],
           length);
    _key[length] = '\0';

    return;
}

/**
 * @brief Matches a compiled rule against a name and takes the key out.
 *
 * @param[in]  _regex     the compiled rule.
 * @param[in]  _path      the file's name.
 * @param[in]  _group     the group asked for, or 0 for none.
 * @param[out] _key       receives the key, terminated; "" when the rule does
 *                        not match.
 * @param[in]  _key_size  the size of `_key`.
 * @param[out] _problem   receives why the match failed.
 * @param[in]  _capacity  the size of `_problem`.
 * @return true when matched or not; false when the group is past the rule's
 *         groups or the match failed.
 */
static
bool
d_internal_match_with(
    struct dj_regex* _regex,
    const char*      _path,
    size_t           _group,
    char*            _key,
    size_t           _key_size,
    char*            _problem,
    size_t           _capacity
)
{
    const char* const name = d_internal_base_name(_path);

    struct dj_regex_match groups[D_REGEX_GROUP_MAX + 1] = {0};

    _key[0] = '\0';

    // a group the expression does not have cannot be the key
    if (_group > d_regex_group_count(_regex))
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "the rule has no such group",
                                  NULL);
    }

    const enum dj_regex_status status = d_regex_search_groups(_regex,
                                                              name,
                                                              strlen(name),
                                                              0,
                                                              groups,
                                                              _group + 1u);

    // a pattern too costly to match is reported, not taken as no match
    if (status != D_REGEX_OK)
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  d_regex_status_text(status),
                                  _path);
    }

    // a name the rule does not match has no key
    if (groups[0].start != D_REGEX_NO_MATCH)
    {
        d_internal_key(name,
                       groups,
                       _group,
                       _key,
                       _key_size);
    }

    return true;
}

/*
d_story_match
  Compiled for one call; the extension keeps its compiled rule between calls.
*/
bool
d_story_match(
    const char* _expression,
    const char* _path,
    size_t      _group,
    char*       _key,
    size_t      _key_size,
    char*       _problem,
    size_t      _capacity
)
{
    // parameter validation first
    if ( (!_expression)  ||
         (!_path)        ||
         (!_key)         ||
         (_key_size == 0) )
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "nothing to match",
                                  NULL);
    }

    enum dj_regex_status   status = D_REGEX_OK;
    struct dj_regex* const regex  = d_regex_compile(_expression,
                                                    &status);

    // a rule that does not compile is a mistake in the rule
    if (!regex)
    {
        _key[0] = '\0';

        return d_internal_problem(_problem,
                                  _capacity,
                                  d_regex_status_text(status),
                                  _expression);
    }

    const bool ok = d_internal_match_with(regex,
                                          _path,
                                          _group,
                                          _key,
                                          _key_size,
                                          _problem,
                                          _capacity);

    d_regex_free(regex);

    return ok;
}


//==============================================================================
// 9.  HOST FUNCTIONS
//==============================================================================

/**
 * @brief An argument's text.
 *
 * @param[in] _value  the argument.
 * @return the text; "" for none.
 */
static
const char*
d_internal_text(
    struct dj_awk_value* _value
)
{
    return d_awk_value_text(_value,
                            NULL,
                            NULL);
}

/**
 * @brief An argument as a 1-based index: a value below 1, or none at all, is 0,
 *        which names nothing.
 *
 * @param[in] _value  the argument.
 * @return the index.
 */
static
size_t
d_internal_index(
    struct dj_awk_value* _value
)
{
    const double number = d_awk_value_number(_value);

    // NaN, and anything below 1, names nothing
    if (!(number >= 1.0))
    {
        return 0u;
    }

    // a value past what an index holds names nothing either
    return (number < 4294967296.0) ? (size_t)number : 0u;
}

/**
 * @brief Whether a story is open, for the functions that read or change one:
 *        calling them without one is a mistake in the program, and stops it.
 *
 * @param[in]  _host      the extension's state.
 * @param[in]  _function  the function's name, as the diagnostic gives it.
 * @param[out] _problem   receives the diagnostic.
 * @param[in]  _capacity  the size of `_problem`.
 * @return true when one is; false otherwise.
 */
static
bool
d_internal_needs_story(
    const struct dj_host_story* _host,
    const char*                 _function,
    char*                       _problem,
    size_t                      _capacity
)
{
    // a story open is all it takes
    if (_host->story)
    {
        return true;
    }

    (void)snprintf(_problem,
                   _capacity,
                   "no story is open; call story_open before %s",
                   _function);

    return false;
}

/**
 * @brief Records a failure the program can recover from, and gives -1.
 *
 * @param[in,out] _host  the extension's state.
 * @param[out]    _out   receives -1.
 * @return true, always.
 */
static
bool
d_internal_fail_soft(
    struct dj_host_story* _host,
    struct dj_awk_value*  _out
)
{
    // an empty reason is still a failure, said as one
    if (_host->error[0] == '\0')
    {
        (void)snprintf(_host->error,
                       sizeof(_host->error),
                       "failed");
    }

    d_awk_value_set_number(_out,
                           -1.0);

    return true;
}

/**
 * @brief story_open(path): the slide count, or -1; a story already open is
 *        closed first, unsaved changes and all, as a program that opens a
 *        second has finished the first.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_open(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;
    (void)_problem;
    (void)_capacity;

    d_story_free(host->story);
    host->error[0] = '\0';
    host->story    = d_story_open(d_internal_text(_args[0]),
                                  host->drivers,
                                  host->driver_count,
                                  host->error,
                                  sizeof(host->error));

    // a story that will not open is reported to the program
    if (!host->story)
    {
        return d_internal_fail_soft(host,
                                    _out);
    }

    d_awk_value_set_number(_out,
                           (double)d_story_slide_count(host->story));

    return true;
}

/**
 * @brief story_close(): always 1; closing nothing is not a mistake.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_close(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_args;
    (void)_count;
    (void)_problem;
    (void)_capacity;

    d_story_free(host->story);
    host->story = NULL;
    d_awk_value_set_number(_out,
                           1.0);

    return true;
}

/**
 * @brief story_error(): why the last open, replacement or save failed; "" after
 *        one that worked.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_error(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_args;
    (void)_count;
    (void)_problem;
    (void)_capacity;

    return d_awk_value_set_string(_out,
                                  host->error,
                                  strlen(host->error));
}

/**
 * @brief story_notes(): what the driver noted of the story open, one note per
 *        line; "" with none.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_notes(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_args;
    (void)_count;

    // the notes on a story need one
    if (!d_internal_needs_story(host,
                                "story_notes",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const char* const notes = d_story_notes(host->story);

    return d_awk_value_set_string(_out,
                                  notes,
                                  strlen(notes));
}

/**
 * @brief story_slides(), story_changes(): the slide count, and the replacements
 *        not yet saved.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_slides(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_args;
    (void)_count;

    // the count of a story needs one
    if (!d_internal_needs_story(host,
                                "story_slides",
                                _problem,
                                _capacity))
    {
        return false;
    }

    d_awk_value_set_number(_out,
                           (double)d_story_slide_count(host->story));

    return true;
}

/**
 * @brief story_changes(): how many changes the story has taken.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_changes(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_args;
    (void)_count;

    // the changes to a story need one
    if (!d_internal_needs_story(host,
                                "story_changes",
                                _problem,
                                _capacity))
    {
        return false;
    }

    d_awk_value_set_number(_out,
                           (double)d_story_changes(host->story));

    return true;
}

/**
 * @brief story_slide(key): the slide a key names, from 1, or 0.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_slide(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // resolving a key needs a story to resolve it in
    if (!d_internal_needs_story(host,
                                "story_slide",
                                _problem,
                                _capacity))
    {
        return false;
    }

    d_awk_value_set_number(_out,
                           (double)d_story_resolve(host->story,
                                                   d_internal_text(_args[0])));

    return true;
}

/**
 * @brief story_slide_name(n), story_slide_scene(n), story_slide_number(n): what
 *        the story says of a slide; "" or 0 for one that is not there.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_slide_name(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // a slide's name needs a story
    if (!d_internal_needs_story(host,
                                "story_slide_name",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const char* const name = d_story_slide_name(host->story,
                                                d_internal_index(_args[0]));

    return d_awk_value_set_input(_out,
                                 name,
                                 strlen(name));
}

/**
 * @brief story_slide_scene(slide): a slide's scene's number.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_slide_scene(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // a slide's scene needs a story
    if (!d_internal_needs_story(host,
                                "story_slide_scene",
                                _problem,
                                _capacity))
    {
        return false;
    }

    d_awk_value_set_number(_out,
                           (double)d_story_slide_scene(
                               host->story,
                               d_internal_index(_args[0])));

    return true;
}

/**
 * @brief story_slide_number(slide): a slide's number in its scene.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_slide_number(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // a slide's number needs a story
    if (!d_internal_needs_story(host,
                                "story_slide_number",
                                _problem,
                                _capacity))
    {
        return false;
    }

    d_awk_value_set_number(_out,
                           (double)d_story_slide_number(
                               host->story,
                               d_internal_index(_args[0])));

    return true;
}

/**
 * @brief story_audio(n), story_audio_name(n [, k]): how many audio files a
 *        slide holds, and the name of its k-th, 1 by default.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_audio(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // a slide's audio needs a story
    if (!d_internal_needs_story(host,
                                "story_audio",
                                _problem,
                                _capacity))
    {
        return false;
    }

    d_awk_value_set_number(_out,
                           (double)d_story_audio_count(
                               host->story,
                               d_internal_index(_args[0])));

    return true;
}

/**
 * @brief story_audio_name(slide[, k]): a slide's k-th audio file's name.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_audio_name(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    // a slide's audio needs a story
    if (!d_internal_needs_story(host,
                                "story_audio_name",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const size_t      audio = (_count > 1u) ? d_internal_index(_args[1]) : 1u;
    const char* const name  = d_story_audio_name(host->story,
                                                 d_internal_index(_args[0]),
                                                 audio);

    return d_awk_value_set_input(_out,
                                 name,
                                 strlen(name));
}

/**
 * @brief story_replace_audio(n, file [, k]): 1 when replaced, 0 when the slide
 *        or its k-th audio is not there, -1 when refused or failed, with
 *        story_error() saying why.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_replace_audio(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    // replacing audio needs a story to replace it in
    if (!d_internal_needs_story(host,
                                "story_replace_audio",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const size_t audio = (_count > 2u) ? d_internal_index(_args[2]) : 1u;

    host->error[0] = '\0';

    const enum dj_story_result result =
        d_story_replace_audio(host->story,
                              d_internal_index(_args[0]),
                              audio,
                              d_internal_text(_args[1]),
                              host->error,
                              sizeof(host->error));

    // a refusal or a failure is the program's to handle
    if (result == D_STORY_FAILED)
    {
        return d_internal_fail_soft(host,
                                    _out);
    }

    d_awk_value_set_number(_out,
                           (result == D_STORY_REPLACED) ? 1.0 : 0.0);

    return true;
}

/**
 * @brief An argument as a layer: 0, the base layer, and up; a value below 0, or
 *        none at all, is D_STORY_NONE, which names nothing - so a layer a
 *        program looked for and did not find is never the base layer.
 *
 * @param[in] _value  the argument.
 * @return the layer's number; D_STORY_NONE for a value below 0, or none.
 */
static
size_t
d_internal_layer_index(
    struct dj_awk_value* _value
)
{
    const double number = d_awk_value_number(_value);

    // NaN, and anything below 0, names nothing
    if (!(number >= 0.0))
    {
        return D_STORY_NONE;
    }

    return (number < 4294967296.0) ? (size_t)number : D_STORY_NONE;
}

/**
 * @brief story_layers(n), story_layer_name(n, l), story_layer_length(n [, l]):
 *        how many layers are over a slide's base layer; a layer's name, "" for
 *        the base layer; how long a layer's timeline is, in milliseconds, -1
 *        when not known or not there.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_layers(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // a slide's layers need a story
    if (!d_internal_needs_story(host,
                                "story_layers",
                                _problem,
                                _capacity))
    {
        return false;
    }

    d_awk_value_set_number(_out,
                           (double)d_story_layer_count(
                               host->story,
                               d_internal_index(_args[0])));

    return true;
}

/**
 * @brief story_layer_name(slide, layer): a layer's name.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_layer_name(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // a layer's name needs a story
    if (!d_internal_needs_story(host,
                                "story_layer_name",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const char* const name =
        d_story_layer_name(host->story,
                           d_internal_index(_args[0]),
                           d_internal_layer_index(_args[1]));

    return d_awk_value_set_input(_out,
                                 name,
                                 strlen(name));
}

/**
 * @brief story_layer_length(slide[, layer]): a layer's timeline's length, in
 *        milliseconds.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_layer_length(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    // a layer's length needs a story
    if (!d_internal_needs_story(host,
                                "story_layer_length",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const size_t layer = (_count > 1u) ? d_internal_layer_index(_args[1]) : 0u;

    d_awk_value_set_number(_out,
                           (double)d_story_layer_length(
                               host->story,
                               d_internal_index(_args[0]),
                               layer));

    return true;
}

/**
 * @brief story_layer(n, key): the layer of slide n a key names - 0 for the base
 *        layer - or -1.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_layer(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // resolving a layer needs a story to resolve it in
    if (!d_internal_needs_story(host,
                                "story_layer",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const size_t layer = d_story_resolve_layer(host->story,
                                               d_internal_index(_args[0]),
                                               d_internal_text(_args[1]));

    d_awk_value_set_number(_out,
                           (layer == D_STORY_NONE) ? -1.0 : (double)layer);

    return true;
}

/**
 * @brief story_sounds(n [, l]): the sounds on a slide's layer, the base layer
 *        when none is named.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_sounds(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    // a layer's sounds need a story
    if (!d_internal_needs_story(host,
                                "story_sounds",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const size_t layer = (_count > 1u) ? d_internal_layer_index(_args[1]) : 0u;

    d_awk_value_set_number(_out,
                           (double)d_story_sound_count(
                               host->story,
                               d_internal_index(_args[0]),
                               layer));

    return true;
}

// D_INTERNAL_SOUND_TEXT
//   macro: a host function giving one text of a sound: (n, l, k).  A macro,
//   as it writes a host function for each accessor, the functions alike but
//   for their names and what they call.
#define D_INTERNAL_SOUND_TEXT(_fn, _name, _accessor)                           \
    static                                                                     \
    bool                                                                       \
    _fn(                                                                       \
        void*                 _user,                                           \
        struct dj_awk_value** _args,                                           \
        size_t                _count,                                          \
        struct dj_awk_value*  _out,                                            \
        char*                 _problem,                                        \
        size_t                _capacity                                        \
    )                                                                          \
    {                                                                          \
        struct dj_host_story* const host = _user;                              \
                                                                               \
        (void)_count;                                                          \
                                                                               \
        if (!d_internal_needs_story(host, _name, _problem, _capacity))         \
        {                                                                      \
            return false;                                                      \
        }                                                                      \
                                                                               \
        const char* const text = _accessor(host->story,                        \
                                           d_internal_index(_args[0]),         \
                                           d_internal_layer_index(_args[1]),   \
                                           d_internal_index(_args[2]));        \
                                                                               \
        return d_awk_value_set_input(_out, text, strlen(text));                \
    }

// D_INTERNAL_SOUND_NUMBER
//   macro: a host function giving one number of a sound: (n, l, k).  A
//   macro for the reason D_INTERNAL_SOUND_TEXT is one.
#define D_INTERNAL_SOUND_NUMBER(_fn, _name, _accessor)                         \
    static                                                                     \
    bool                                                                       \
    _fn(                                                                       \
        void*                 _user,                                           \
        struct dj_awk_value** _args,                                           \
        size_t                _count,                                          \
        struct dj_awk_value*  _out,                                            \
        char*                 _problem,                                        \
        size_t                _capacity                                        \
    )                                                                          \
    {                                                                          \
        struct dj_host_story* const host = _user;                              \
                                                                               \
        (void)_count;                                                          \
                                                                               \
        if (!d_internal_needs_story(host, _name, _problem, _capacity))         \
        {                                                                      \
            return false;                                                      \
        }                                                                      \
                                                                               \
        d_awk_value_set_number(_out,                                           \
                               (double)_accessor(                              \
                                   host->story,                                \
                                   d_internal_index(_args[0]),                 \
                                   d_internal_layer_index(_args[1]),           \
                                   d_internal_index(_args[2])));               \
                                                                               \
        return true;                                                           \
    }

/**
 * @brief story_sound_name(n, l, k), story_sound_media(n, l, k),
 *        story_sound_captions(n, l, k), story_sound_start(n, l, k),
 *        story_sound_length(n, l, k): what the story says of the k-th sound on
 *        layer l of slide n - the name a reader knows it by, the media it
 *        plays, its captions' name, where it starts and how long it plays, in
 *        milliseconds; "" or -1 for one that is not there.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
D_INTERNAL_SOUND_TEXT(d_internal_story_sound_name, "story_sound_name",
                      d_story_sound_label)
D_INTERNAL_SOUND_TEXT(d_internal_story_sound_media, "story_sound_media",
                      d_story_sound_media)
D_INTERNAL_SOUND_TEXT(d_internal_story_sound_captions,
                      "story_sound_captions", d_story_sound_captions)
D_INTERNAL_SOUND_NUMBER(d_internal_story_sound_start, "story_sound_start",
                        d_story_sound_start)
D_INTERNAL_SOUND_NUMBER(d_internal_story_sound_length, "story_sound_length",
                        d_story_sound_length)

/**
 * @brief story_replace_sound(n, l, k, file): 1 when replaced, 0 when the
 *        slide, the layer or the sound is not there, -1 when refused or
 *        failed, with story_error() saying why.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_replace_sound(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // replacing a sound needs a story to replace it in
    if (!d_internal_needs_story(host,
                                "story_replace_sound",
                                _problem,
                                _capacity))
    {
        return false;
    }

    host->error[0] = '\0';

    const enum dj_story_result result =
        d_story_replace_sound(host->story,
                              d_internal_index(_args[0]),
                              d_internal_layer_index(_args[1]),
                              d_internal_index(_args[2]),
                              d_internal_text(_args[3]),
                              host->error,
                              sizeof(host->error));

    // a refusal or a failure is the program's to handle
    if (result == D_STORY_FAILED)
    {
        return d_internal_fail_soft(host,
                                    _out);
    }

    d_awk_value_set_number(_out,
                           (result == D_STORY_REPLACED) ? 1.0 : 0.0);

    return true;
}

/**
 * @brief story_add_audio(n, l, file [, start]): 1 when added to layer l of
 *        slide n, start milliseconds into its timeline (0 when not given), 0
 *        when the slide or the layer is not there, -1 when refused or failed,
 *        with story_error() saying why.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_add_audio(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    // adding audio needs a story to add it to
    if (!d_internal_needs_story(host,
                                "story_add_audio",
                                _problem,
                                _capacity))
    {
        return false;
    }

    const double start = (_count > 3u) ? d_awk_value_number(_args[3]) : 0.0;

    host->error[0] = '\0';

    const enum dj_story_result result =
        d_story_add_audio(host->story,
                          d_internal_index(_args[0]),
                          d_internal_layer_index(_args[1]),
                          d_internal_text(_args[2]),
                          ( (start >= 1.0)         &&
                            (start < 2147483647.0) )
                              ? (long)start
                              : 0L,
                          host->error,
                          sizeof(host->error));

    // a refusal or a failure is the program's to handle
    if (result == D_STORY_FAILED)
    {
        return d_internal_fail_soft(host,
                                    _out);
    }

    d_awk_value_set_number(_out,
                           (result == D_STORY_REPLACED) ? 1.0 : 0.0);

    return true;
}

/**
 * @brief story_audio_length(file): how long an audio file plays, in
 *        milliseconds, measured as a story records it; -1 for a file that
 *        cannot be read or is not MP3 or WAV audio.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 *
 * It needs no story.
 */
static
bool
d_internal_story_audio_length(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_audio_facts facts  = {0};
    size_t                length = 0u;
    const char* const     path   = d_internal_text(_args[0]);
    unsigned char* const  bytes  = ( (path) &&
                                     (path[0] != '\0') )
                                       ? d_internal_slurp(path,
                                                          &length)
                                       : NULL;

    (void)_user;
    (void)_count;
    (void)_problem;
    (void)_capacity;

    // the file is read here and measured from its bytes
    d_awk_value_set_number(_out,
                           ( (bytes) &&
                             (d_audio_facts(bytes,
                                            length,
                                            &facts)) )
                               ? (double)facts.milliseconds
                               : -1.0);

    free(bytes);

    return true;
}

/**
 * @brief story_save(path): 1 when written, -1 otherwise.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 */
static
bool
d_internal_story_save(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host = _user;

    (void)_count;

    // saving needs a story to save
    if (!d_internal_needs_story(host,
                                "story_save",
                                _problem,
                                _capacity))
    {
        return false;
    }

    host->error[0] = '\0';

    // a save that failed is the program's to handle
    if (!d_story_save(host->story,
                      d_internal_text(_args[0]),
                      host->error,
                      sizeof(host->error)))
    {
        return d_internal_fail_soft(host,
                                    _out);
    }

    d_awk_value_set_number(_out,
                           1.0);

    return true;
}

/**
 * @brief story_match(expression, name [, group]): the key a rule reads out of a
 *        file's name, or "" when it does not match.
 *
 * @param[in,out] _user      the extension's state, as it registered the
 *                           function.
 * @param[in]     _args      the call's arguments, evaluated, in the order it
 *                           gave them.
 * @param[in]     _count     how many arguments `_args` holds, within the
 *                           function's declared range.
 * @param[out]    _out       receives the result.
 * @param[out]    _problem   receives the diagnostic when the call cannot mean
 *                           anything.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true; false for a call that cannot mean anything, `_problem` saying
 *         why.
 *
 * The key is input-derived text, so "08" compares equal to 8.  A rule that does
 * not compile is a mistake in the program, and stops it.
 */
static
bool
d_internal_story_match(
    void*                 _user,
    struct dj_awk_value** _args,
    size_t                _count,
    struct dj_awk_value*  _out,
    char*                 _problem,
    size_t                _capacity
)
{
    struct dj_host_story* const host       = _user;
    const char* const           expression = d_internal_text(_args[0]);
    const size_t                group      = (_count > 2u)
                                           ? d_internal_index(_args[2])
                                           : 0u;

    // a rule other than the one compiled last is compiled in its place
    if ( (!host->expression) ||
         (strcmp(host->expression,
                 expression) != 0) )
    {
        enum dj_regex_status   status = D_REGEX_OK;
        struct dj_regex* const regex  = d_regex_compile(expression,
                                                        &status);
        char* const            copy   = d_internal_copy(expression);

        // a rule that does not compile, or cannot be kept, stops the program
        if ( (!regex) ||
             (!copy) )
        {
            d_regex_free(regex);
            free(copy);

            return d_internal_problem(_problem,
                                      _capacity,
                                      (regex) ? "out of memory"
                                              : d_regex_status_text(status),
                                      expression);
        }

        d_regex_free(host->regex);
        free(host->expression);
        host->regex      = regex;
        host->expression = copy;
    }

    char key[1024] = {0};

    // a match too costly to make stops the program as well
    if (!d_internal_match_with(host->regex,
                               d_internal_text(_args[1]),
                               group,
                               key,
                               sizeof(key),
                               _problem,
                               _capacity))
    {
        return false;
    }

    return d_awk_value_set_input(_out,
                                 key,
                                 strlen(key));
}

// D_INTERNAL_STORY_FUNCTIONS
//   constant: how many host functions the extension adds.
#define D_INTERNAL_STORY_FUNCTIONS 28

/**
 * @brief The extension's host functions, as a program calls them.
 *
 * @return the table; static.
 */
static
const struct dj_awk_host_function*
d_internal_functions(void)
{
    static const struct dj_awk_host_function functions[
        D_INTERNAL_STORY_FUNCTIONS] =
    {
        { "story_open",          1u, 1u, d_internal_story_open          },
        { "story_close",         0u, 0u, d_internal_story_close         },
        { "story_error",         0u, 0u, d_internal_story_error         },
        { "story_notes",         0u, 0u, d_internal_story_notes         },
        { "story_slides",        0u, 0u, d_internal_story_slides        },
        { "story_changes",       0u, 0u, d_internal_story_changes       },
        { "story_slide",         1u, 1u, d_internal_story_slide         },
        { "story_slide_name",    1u, 1u, d_internal_story_slide_name    },
        { "story_slide_scene",   1u, 1u, d_internal_story_slide_scene   },
        { "story_slide_number",  1u, 1u, d_internal_story_slide_number  },
        { "story_audio",         1u, 1u, d_internal_story_audio         },
        { "story_audio_name",    1u, 2u, d_internal_story_audio_name    },
        { "story_replace_audio", 2u, 3u, d_internal_story_replace_audio },
        { "story_save",          1u, 1u, d_internal_story_save          },
        { "story_match",         2u, 3u, d_internal_story_match         },
        { "story_layers",        1u, 1u, d_internal_story_layers        },
        { "story_layer",         2u, 2u, d_internal_story_layer         },
        { "story_layer_name",    2u, 2u, d_internal_story_layer_name    },
        { "story_layer_length",  1u, 2u, d_internal_story_layer_length  },
        { "story_sounds",        1u, 2u, d_internal_story_sounds        },
        { "story_sound_name",    3u, 3u, d_internal_story_sound_name    },
        { "story_sound_media",   3u, 3u, d_internal_story_sound_media   },
        { "story_sound_captions", 3u, 3u, d_internal_story_sound_captions },
        { "story_sound_start",   3u, 3u, d_internal_story_sound_start   },
        { "story_sound_length",  3u, 3u, d_internal_story_sound_length  },
        { "story_replace_sound", 4u, 4u, d_internal_story_replace_sound },
        { "story_add_audio",     3u, 4u, d_internal_story_add_audio     },
        { "story_audio_length",  1u, 1u, d_internal_story_audio_length  }
    };

    return functions;
}


//==============================================================================
// 10. THE EXTENSION
//==============================================================================

/*
d_host_story_new
  An extension with no drivers, which can open nothing until one is added.
*/
struct dj_host_story*
d_host_story_new(void)
{
    return calloc(1u,
                  sizeof(struct dj_host_story));
}

/*
d_host_story_free
  Closes the story open, unsaved changes and all.
*/
void
d_host_story_free(
    struct dj_host_story* _host
)
{
    if (_host)
    {
        d_story_free(_host->story);
        d_regex_free(_host->regex);
        free(_host->expression);
        free(_host->drivers);
        free(_host);
    }

    return;
}

/*
d_host_story_add_driver
  A driver missing any of its operations is refused, so a call through one is
never a call through NULL.
*/
bool
d_host_story_add_driver(
    struct dj_host_story*         _host,
    const struct dj_story_driver* _driver
)
{
    // parameter validation first
    if ( (!_host)             ||
         (!_driver)           ||
         (!_driver->claims)   ||
         (!_driver->open)     ||
         (!_driver->replace)  ||
         (!_driver->save) )
    {
        return false;
    }

    const struct dj_story_driver** const grown =
        realloc(_host->drivers,
                (_host->driver_count + 1u) * sizeof(*grown));

    // report the failure rather than dropping the driver
    if (!grown)
    {
        return false;
    }

    grown[_host->driver_count++] = _driver;
    _host->drivers               = grown;

    return true;
}

/*
d_host_story_install
  The functions are added with the extension as their user pointer.
*/
bool
d_host_story_install(
    struct dj_host_story* _host,
    struct dj_awk_interp* _interp
)
{
    // parameter validation first
    if ( (!_host) ||
         (!_interp) )
    {
        return false;
    }

    return d_awk_interp_add_functions(_interp,
                                      d_internal_functions(),
                                      D_INTERNAL_STORY_FUNCTIONS,
                                      _host);
}
