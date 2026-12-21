/*******************************************************************************
* djinterp [tools]                                                 dhost_story.h
*
* Storyline: the host extension for e-learning stories.
*   A story is slides in order, each holding media - audio, video, images -
* that a package stores apart from the slides. This unit is that model and no
* format: a driver reads one format into it and writes changes back, and the
* Articulate driver is one such. A program sees the model through host
* functions named story_*, and a rule for which file belongs to which slide is
* the program's own, with story_match to read a key out of a file's name.
*   A slide has layers: its base layer, 0, and the layers over it, from 1,
* each with a timeline as long as it plays. A sound is audio placed on a
* layer: where it starts, how long it plays, its captions. A sound can be
* given another file's audio, and a layer a new sound, the driver making the
* timeline long enough to hold it.
*   What the model guards, whatever the format: a story is never saved over
* the file it was read from, a media file used by two slides is not replaced
* through one of them, and audio is replaced only by a file of the same kind
* as the one it replaces. A driver can refuse more; it cannot refuse less.
*
* HOW TO USE
* ----------
*   dawk installs it when -x names it, and a program calls the functions this
* header lists:
*     dawk -x story -T audio -f place_audio.awk -v story=c.story
*   A host of its own makes the state, installs it into an interpreter it made,
* and frees it after the run:
*     struct dj_host_story* h = d_host_story_new();
*     d_host_story_install(h, interp);
*     d_host_story_free(h);
*
* OPTIONS
* -------
*   The driver that reads a file: the first, in the order given, that claims it.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/ext/story/dhost_story.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Model
         1.  dj_story
         2.  dj_story_media_kind
         3.  D_STORY_NONE
    2.  Drivers
         1.  dj_story_driver
    3.  Results
         1.  dj_story_result
    4.  Extension
         1.  dj_host_story
2.  OPERATIONS
    ----------
    1.  Building, for drivers
    2.  Opening and saving
    3.  Slides
    4.  Media
    5.  Layers and sounds
    6.  Rules
    7.  The extension
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_STORY_DHOST_STORY_H
#define DJINTERP_TOOLS_DAWK_EXT_STORY_DHOST_STORY_H 1

// std
#include <stdbool.h>     // bool
#include <stddef.h>      // size_t
// djinterp
#include "../../dinterp.h"  // dj_awk_interp


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Model
//------------------------------------------------------------------------------
// 1.1.1
// dj_story
//   struct: one story read from a file, its driver, and the changes made to
//   it since.  Layout is private.
struct dj_story;

// 1.1.2
// dj_story_media_kind
//   enum: what a media file is, by its name's extension.
enum dj_story_media_kind
{
    D_STORY_MEDIA_OTHER = 0,
    D_STORY_MEDIA_AUDIO,
    D_STORY_MEDIA_VIDEO,
    D_STORY_MEDIA_IMAGE
};

// 1.1.3
// D_STORY_NONE
//   constant: the index a builder gives when nothing could be added.
#define D_STORY_NONE ((size_t)-1)

// 1.2    Drivers
//------------------------------------------------------------------------------
// 1.2.1
// dj_story_driver
//   struct: one format.  `claims` says whether a file is the format's, from
//   its name; `open` reads it into the story through the builders below and
//   keeps whatever it needs in `*_out_state`; `replace` takes a media file's
//   new bytes, and the file they came from, for the record; `add_audio`
//   places a new file's audio on a slide's layer, `_start` milliseconds
//   into its timeline, and records it in the story with the builders - a
//   driver that cannot add audio leaves it NULL; `save` writes the story
//   with every change; `close` releases the state.  Those that can fail
//   write why into `_problem`.  Slides are numbered from 1 in story order
//   and layers from 0, the base layer, as the accessors number them; media
//   are named as the format names them, which for a package is the path
//   within it.
struct dj_story_driver
{
    const char* name;
    bool        (*claims)(const char* _path);
    bool        (*open)(struct dj_story* _story,
                        const char*     _path,
                        void**          _out_state,
                        char*           _problem,
                        size_t          _capacity);
    bool        (*replace)(void*                _state,
                           const char*          _media,
                           const unsigned char* _bytes,
                           size_t               _length,
                           const char*          _source,
                           char*                _problem,
                           size_t               _capacity);
    bool        (*add_audio)(void*                _state,
                             size_t               _slide,
                             size_t               _layer,
                             const char*          _source,
                             const unsigned char* _bytes,
                             size_t               _length,
                             long                 _start,
                             char*                _problem,
                             size_t               _capacity);
    bool        (*save)(void*       _state,
                        const char* _path,
                        char*       _problem,
                        size_t      _capacity);
    void        (*close)(void* _state);
};

// 1.3    Results
//------------------------------------------------------------------------------
// 1.3.1
// dj_story_result
//   enum: what a replacement came to.  D_STORY_ABSENT is a slide or an audio
//   index that is not there, which a rule matching every file meets often and
//   which is not a failure.
enum dj_story_result
{
    D_STORY_REPLACED = 0,
    D_STORY_ABSENT,
    D_STORY_FAILED
};

// 1.4    Extension
//------------------------------------------------------------------------------
// 1.4.1
// dj_host_story
//   struct: the extension's state behind the story_* functions: the drivers
//   it knows, the story open, the last failure.  Layout is private.
struct dj_host_story;


//==============================================================================
// 2.  OPERATIONS
//==============================================================================
// every operation that can fail writes why into a caller's buffer of
// `_capacity` bytes, which may be NULL when the reason is not wanted.

// 2.1    Building, for drivers
//------------------------------------------------------------------------------
// A driver's `open` adds the slides in story order and, after each, the media
// it holds in the slide's own order; a media file named twice is one file
// used twice.  Both return D_STORY_NONE when memory runs out, and `open`
// then fails.
/**
 * @brief Adds a slide, in story order: a driver's `open` adds the slides so,
 *        and after each the media it holds.
 *
 * @param[in,out] _story   the story.
 * @param[in]     _name    the slide's name.
 * @param[in]     _scene   its scene's number.
 * @param[in]     _number  its number in its scene.
 * @return the index, from 0, in the order added; D_STORY_NONE when memory runs
 *         out, and `open` then fails.
 */
size_t
d_story_add_slide(
    struct dj_story* _story,
    const char*      _name,
    size_t           _scene,
    size_t           _number
);

/**
 * @brief Adds a media file a slide holds, in the slide's own order; a file
 *        named twice is one file used twice.
 *
 * @param[in,out] _story  the story.
 * @param[in]     _slide  the slide's index, from 0.
 * @param[in]     _media  the media file's name.
 * @return the index, from 0, in the order added; D_STORY_NONE when memory runs
 *         out, and `open` then fails.
 */
size_t
d_story_add_media(
    struct dj_story* _story,
    size_t           _slide,
    const char*      _media
);

// d_story_note records something a reader of the result should know that is
// not a failure - an order inferred, a checksum not found - for
// story_notes() to give the program; notes accumulate, one per line.
/**
 * @brief Records something a reader of the result should know that is not a
 *        failure - an order inferred, a checksum not found - for story_notes()
 *        to give the program.
 *
 * @param[in,out] _story  the story.
 * @param[in]     _note   the note; notes accumulate, one per line.
 * @return true when recorded; false when memory runs out.
 */
bool
d_story_note(
    struct dj_story* _story,
    const char*      _note
);

// A slide's layers are added after its media, its base layer first, each
// with its timeline's length in milliseconds (-1 when the format does not
// say), and each layer's sounds after it: the media it plays, one the slide
// holds; the name a reader knows it by; its captions' name, or "" for none;
// where it starts and how long it plays, in milliseconds.  Slides, layers
// and sounds are given here from 0, in the order they were added.  The
// setters are for a driver that changed a length, or replaced a sound's
// audio with a file of another name.
/**
 * @brief Adds a layer to a slide, after its media, its base layer first.
 *
 * @param[in,out] _story   the story.
 * @param[in]     _slide   the slide's index, from 0.
 * @param[in]     _name    the layer's name.
 * @param[in]     _length  its timeline's length, in milliseconds; -1 when the
 *                         format does not say.
 * @return the index, from 0, in the order added; D_STORY_NONE when memory runs
 *         out, and `open` then fails.
 */
size_t
d_story_add_layer(
    struct dj_story* _story,
    size_t           _slide,
    const char*      _name,
    long             _length
);

/**
 * @brief Adds a sound to a layer, after the layer.
 *
 * @param[in,out] _story     the story.
 * @param[in]     _slide     the slide's index, from 0.
 * @param[in]     _layer     the layer's index, from 0.
 * @param[in]     _media     the media it plays, one the slide holds.
 * @param[in]     _label     the name a reader knows it by.
 * @param[in]     _captions  its captions' name, or "" for none.
 * @param[in]     _start     where it starts, in milliseconds.
 * @param[in]     _length    how long it plays, in milliseconds.
 * @return the index, from 0, in the order added; D_STORY_NONE when memory runs
 *         out, and `open` then fails.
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
);

/**
 * @brief Sets a layer's length, for a driver that changed it.
 *
 * @param[in,out] _story   the story.
 * @param[in]     _slide   the slide's index, from 0.
 * @param[in]     _layer   the layer's index, from 0.
 * @param[in]     _length  the length, in milliseconds.
 * @return true when set; false for a slide, a layer or a sound that is not
 *         there.
 */
bool
d_story_set_layer_length(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    long             _length
);

/**
 * @brief Sets a sound's length, for a driver that changed it.
 *
 * @param[in,out] _story   the story.
 * @param[in]     _slide   the slide's index, from 0.
 * @param[in]     _layer   the layer's index, from 0.
 * @param[in]     _sound   the sound's index, from 0.
 * @param[in]     _length  the length, in milliseconds.
 * @return true when set; false for a slide, a layer or a sound that is not
 *         there.
 */
bool
d_story_set_sound_length(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    size_t           _sound,
    long             _length
);

/**
 * @brief Sets a sound's label, for a driver that replaced its audio with a file
 *        of another name.
 *
 * @param[in,out] _story  the story.
 * @param[in]     _slide  the slide's index, from 0.
 * @param[in]     _layer  the layer's index, from 0.
 * @param[in]     _sound  the sound's index, from 0.
 * @param[in]     _label  the label.
 * @return true when set; false for a slide, a layer or a sound that is not
 *         there.  Also false when memory runs out.
 */
bool
d_story_set_sound_label(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _layer,
    size_t           _sound,
    const char*      _label
);

// 2.2    Opening and saving
//------------------------------------------------------------------------------
/**
 * @brief Opens a story with the first driver that claims the file.
 *
 * @param[in]  _path      the story's file.
 * @param[in]  _drivers   the drivers to ask, in order.
 * @param[in]  _count     how many there are.
 * @param[out] _problem   receives why it could not be opened.
 * @param[in]  _capacity  the size of `_problem`.
 * @post   The caller releases the story with `d_story_free`.
 * @return the story, or `NULL` when no driver claims the file or the one that
 *         does cannot read it.
 */
struct dj_story*
d_story_open(
    const char*                          _path,
    const struct dj_story_driver* const* _drivers,
    size_t                               _count,
    char*                                _problem,
    size_t                               _capacity
);

/**
 * @brief Releases a story, discarding unsaved changes.
 *
 * @param[in] _story  the story; may be `NULL`.
 */
void
d_story_free(
    struct dj_story* _story
);

/**
 * @brief Writes the story, with every change, to another file.
 *
 * @param[in,out] _story     the story.
 * @param[in]     _path      the file to write; the story's own is refused.
 * @param[out]    _problem   receives why it could not be written.
 * @param[in]     _capacity  the size of `_problem`.
 * @return `true` if it was written; `false` otherwise.
 */
bool
d_story_save(
    struct dj_story* _story,
    const char*      _path,
    char*            _problem,
    size_t           _capacity
);

/**
 * @brief How many changes a story has taken.
 *
 * @param[in] _story  the story.
 * @return the count; 0 for a missing story.
 */
size_t
d_story_changes(
    const struct dj_story* _story
);

/**
 * @brief The name of the driver that opened a story.
 *
 * @param[in] _story  the story.
 * @return the name; "" for a missing story.
 */
const char*
d_story_driver_name(
    const struct dj_story* _story
);

/**
 * @brief A story's notes, one per line.
 *
 * @param[in] _story  the story.
 * @return the notes; "" when there are none.
 */
const char*
d_story_notes(
    const struct dj_story* _story
);

// 2.3    Slides
//------------------------------------------------------------------------------
// slides are numbered from 1 in story order.  d_story_resolve reads a key as
// a slide: digits are the slide that many into the story, so "08" is the
// eighth; "S.N" is slide N of scene S, as Storyline shows it; anything else is
// the first slide of that name.  It gives 0 for a key that names no slide, and
// each accessor gives "" or 0 for a slide that is not there.
/**
 * @brief How many slides a story has.
 *
 * @param[in] _story  the story.
 * @return the count; 0 for a missing story.
 */
size_t
d_story_slide_count(
    const struct dj_story* _story
);

/**
 * @brief Reads a key as a slide: digits are the slide that many into the story,
 *        so "08" is the eighth; "S.N" is slide N of scene S, as Storyline shows
 *        it; anything else is the first slide of that name.
 *
 * @param[in] _story  the story.
 * @param[in] _key    the key.
 * @return the slide's number, from 1; 0 for a key that names no slide.
 */
size_t
d_story_resolve(
    const struct dj_story* _story,
    const char*            _key
);

/**
 * @brief A slide's name.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @return the name; "" for a slide that is not there.
 */
const char*
d_story_slide_name(
    const struct dj_story* _story,
    size_t                 _slide
);

/**
 * @brief A slide's scene's number.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @return the number; 0 for a slide that is not there.
 */
size_t
d_story_slide_scene(
    const struct dj_story* _story,
    size_t                 _slide
);

/**
 * @brief A slide's number in its scene.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @return the number; 0 for a slide that is not there.
 */
size_t
d_story_slide_number(
    const struct dj_story* _story,
    size_t                 _slide
);

// 2.4    Media
//------------------------------------------------------------------------------
// A slide's audio is numbered from 1 in the slide's order.
/**
 * @brief How many audio files a slide holds, numbered from 1 in the slide's
 *        order.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @return the count; 0 for a slide that is not there.
 */
size_t
d_story_audio_count(
    const struct dj_story* _story,
    size_t                 _slide
);

/**
 * @brief An audio file of a slide.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _audio  the audio's number, from 1.
 * @return its name; "" for one that is not there.
 */
const char*
d_story_audio_name(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _audio
);

/**
 * @brief Replaces one audio file of a slide with the bytes of another file.
 *
 * @note Refused, as D_STORY_FAILED: a media file another slide also uses, and
 *       a file whose extension is not the one it would replace.
 *
 * @param[in,out] _story     the story.
 * @param[in]     _slide     the slide, from 1.
 * @param[in]     _audio     which of its audio, from 1.
 * @param[in]     _source    the file whose bytes replace the audio.
 * @param[out]    _problem   receives why it was refused or failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return D_STORY_REPLACED; D_STORY_ABSENT when the slide or the audio is not
 *         there; D_STORY_FAILED otherwise.
 */
enum dj_story_result
d_story_replace_audio(
    struct dj_story* _story,
    size_t           _slide,
    size_t           _audio,
    const char*      _source,
    char*            _problem,
    size_t           _capacity
);

// 2.5    Layers and sounds
//------------------------------------------------------------------------------
// A slide's base layer is layer 0 and the layers over it are numbered from
// 1; a layer's sounds from 1, in the order the slide lists them.
// d_story_resolve_layer reads a key as a layer: "" and "base", in any case,
// are the base layer; a layer's name, in any case, is that layer; digits
// that name no layer are the layer that many over the base, 0 the base
// itself; anything else is the first layer whose name is the key's, compared
// loosely - case, the accents of Latin-1 and oe, and blanks, '-', '_', '.'
// and apostrophes, which all count as one blank, set aside - so a file can
// name "Bonnes pratiques" bonnes-pratiques.  It gives D_STORY_NONE for a key
// that names no layer, and each accessor gives "" or -1 for a layer or a
// sound that is not there.
/**
 * @brief How many layers a slide has over its base.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @return the count; 0 for a slide that is not there.
 */
size_t
d_story_layer_count(
    const struct dj_story* _story,
    size_t                 _slide
);

/**
 * @brief A layer's name.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @return the name; "" for a layer that is not there.
 */
const char*
d_story_layer_name(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer
);

/**
 * @brief A layer's timeline's length, in milliseconds.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @return the length; -1 for a layer that is not there, or whose format does
 *         not say.
 */
long
d_story_layer_length(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer
);

/**
 * @brief Reads a key as a layer: "" and "base", in any case, are the base
 *        layer; a layer's name, in any case, is that layer; digits that name no
 *        layer are the layer that many over the base; anything else is the
 *        first layer whose name is the key's, compared loosely.
 *
 * @note Loosely sets aside case, the accents of Latin-1 and oe, and blanks,
 *       '-', '_', '.' and apostrophes, which all count as one blank, so a file
 *       can name "Bonnes pratiques" bonnes-pratiques.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _key    the key.
 * @return the layer's number, 0 the base; D_STORY_NONE for a key that names no
 *         layer.
 */
size_t
d_story_resolve_layer(
    const struct dj_story* _story,
    size_t                 _slide,
    const char*            _key
);

/**
 * @brief How many sounds a layer has.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @return the count; 0 for a layer that is not there.
 */
size_t
d_story_sound_count(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer
);

/**
 * @brief A sound's label.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @param[in] _sound  the sound's number, from 1.
 * @return the label; "" for a sound that is not there.
 */
const char*
d_story_sound_label(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
);

/**
 * @brief The media a sound plays.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @param[in] _sound  the sound's number, from 1.
 * @return its name; "" for a sound that is not there.
 */
const char*
d_story_sound_media(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
);

/**
 * @brief A sound's captions' name.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @param[in] _sound  the sound's number, from 1.
 * @return the name; "" for none, or a sound that is not there.
 */
const char*
d_story_sound_captions(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
);

/**
 * @brief Where a sound starts, in milliseconds.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @param[in] _sound  the sound's number, from 1.
 * @return the start; -1 for a sound that is not there.
 */
long
d_story_sound_start(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
);

/**
 * @brief How long a sound plays, in milliseconds.
 *
 * @param[in] _story  the story.
 * @param[in] _slide  the slide's number, from 1.
 * @param[in] _layer  the layer's number: 0 the base, the layers over it from 1.
 * @param[in] _sound  the sound's number, from 1.
 * @return the length; -1 for a sound that is not there.
 */
long
d_story_sound_length(
    const struct dj_story* _story,
    size_t                 _slide,
    size_t                 _layer,
    size_t                 _sound
);

/**
 * @brief Gives a sound another file's audio: the media it plays replaced,
 *        as d_story_replace_audio replaces it.
 *
 * @param[in,out] _story     the story.
 * @param[in]     _slide     the slide's number, from 1.
 * @param[in]     _layer     the layer's number: 0 the base, the layers over it
 *                           from 1.
 * @param[in]     _sound     the sound's number, from 1.
 * @param[in]     _source    the file whose bytes replace the audio.
 * @param[out]    _problem   receives why it was refused or failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return D_STORY_REPLACED; D_STORY_ABSENT when the slide, the layer or the
 *         sound is not there; D_STORY_FAILED otherwise.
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
);

/**
 * @brief Adds a file's audio to a slide's layer, as a new sound.
 *
 * @note Refused, as D_STORY_FAILED: a file that is not audio, one that
 *       cannot be read, one the driver cannot measure or place, and any
 *       file when the driver cannot add audio.
 *
 * @param[in,out] _story     the story.
 * @param[in]     _slide     the slide, from 1.
 * @param[in]     _layer     the layer, 0 for the base layer.
 * @param[in]     _source    the audio file.
 * @param[in]     _start     where on the layer's timeline it starts, in
 *                           milliseconds; below 0 is 0.
 * @param[out]    _problem   receives why it was refused or failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return D_STORY_REPLACED when it was added; D_STORY_ABSENT when the slide
 *         or the layer is not there; D_STORY_FAILED otherwise.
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
);

// 2.6    Rules
//------------------------------------------------------------------------------
/**
 * @brief Reads a key out of a file's name with an extended regular
 *        expression, the rule for which file belongs to which slide.
 *
 * @note The expression is matched against the name's last part, after any
 *       `/` or `\`. The key is the last run of digits within the match, the
 *       name's extension left out, so `^filename_[0-9]+\.(mp3|wav)$` gives
 *       "08" for filename_08.mp3. A group is the key only when it is asked
 *       for by number, since ERE has no group that does not capture and an
 *       alternation would otherwise become the key.
 *
 * @param[in]  _expression  the rule.
 * @param[in]  _path        the file.
 * @param[in]  _group       0 for the digits; n for the text of group n.
 * @param[out] _key         receives the key, terminated; "" when the name
 *                          does not match or the match holds no key.
 * @param[in]  _key_size    the size of `_key`.
 * @param[out] _problem     receives why the expression would not compile.
 * @param[in]  _capacity    the size of `_problem`.
 * @return `true` when the expression compiled, matched or not; `false`
 *         otherwise.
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
);

// 2.7    The extension
//------------------------------------------------------------------------------
// d_host_story_install adds the story_* functions to an interpreter, which
// then calls into the extension until it is freed; the extension outlives the
// interpreter.  Drivers are borrowed, and asked in the order they were added.
/**
 * @brief Makes the story extension's state: no story open yet.
 *
 * @return the state; NULL when it cannot be allocated.
 */
struct dj_host_story*
d_host_story_new(void);

/**
 * @brief Releases the story extension's state and every story it holds open.
 *
 * @param[in,out] _host  the state; NULL is accepted.
 */
void
d_host_story_free(
    struct dj_host_story* _host
);

/**
 * @brief Adds a driver; drivers are borrowed, and asked in the order they were
 *        added.
 *
 * @param[in,out] _host    the extension's state.
 * @param[in]     _driver  the driver.
 * @return true when added; false when memory runs out.
 */
bool
d_host_story_add_driver(
    struct dj_host_story*         _host,
    const struct dj_story_driver* _driver
);

/**
 * @brief Installs the story extension's host functions into an interpreter.
 *
 * @param[in,out] _host    the state the functions share.
 * @param[in,out] _interp  the interpreter.
 * @return true when installed; false when the interpreter refuses a function.
 */
bool
d_host_story_install(
    struct dj_host_story* _host,
    struct dj_awk_interp* _interp
);


#endif  // DJINTERP_TOOLS_DAWK_EXT_STORY_DHOST_STORY_H
