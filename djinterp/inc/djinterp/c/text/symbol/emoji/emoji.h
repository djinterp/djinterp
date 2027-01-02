/*******************************************************************************
* djinterp [text]                                                        emoji.h
*
* Emoji as UTF-8 string literals, and encoders for code points and sequences.
*   About a thousand named emoji in groups by subject, each a string literal of
* escaped bytes with its code point beside it, so that a source using them stays
* ASCII. The keycaps are built by D_EMOJI_KEYCAP from unicode.h's selector and
* keycap mark, and concatenate as the rest do. emoji_flags.h, which this header
* includes, holds the flags.
*   d_text_emoji_utf8_encode writes any code point's UTF-8 into the caller's
* buffer. Where the compiler offers thread-local storage, d_text_emoji_utf8 and
* d_text_emoji_utf8_seq, and the D_EMOJI_UTF8 and D_EMOJI_SEQ macros over them,
* return a code point or a sequence as a string in a buffer of the calling
* thread's own.
*   The names the comments give the characters are Unicode's. Its licence is in
* docs/unicode_license.txt, and has to go with this file.
*
* HOW TO USE
* ----------
*   Concatenate the literals with other string literals:
*     printf("done " D_EMOJI_SYMBOL_CHECK_MARK_BUTTON "\n");
*   For a code point with no name, call d_text_emoji_utf8_encode, or write
* D_EMOJI_UTF8(0x1F389u) where thread-local storage exists;
* D_EMOJI_SEQ(0x1F469u, 0x200Du, 0x1F4BBu) encodes a sequence where variadic
* macros exist as well. A string from either lasts until the thread's next call
* of the same function, so two in one printf's arguments share a buffer: copy
* the first, or print them in separate calls.
*   Output must be read as UTF-8; a Windows console needs `chcp 65001`, or
* SetConsoleOutputCP(CP_UTF8) in the program.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/symbol/emoji/emoji.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.22
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FACES
    -----
2.  PEOPLE
    ------
3.  ANIMALS
    -------
4.  NATURE
    ------
5.  GLOBES
    ------
6.  FOOD AND DRINK
    --------------
7.  SPORTS
    ------
8.  MUSIC
    -----
9.  TRANSPORT
    ---------
10. TRAVEL AND PLACES
    -----------------
11. OBJECTS
    -------
12. SYMBOLS
    -------
13. KEYCAPS AND SQUARED LETTERS
    ---------------------------
14. FLAGS
    -----
15. UTF-8 ENCODING
    --------------
*/

#ifndef DJINTERP_C_TEXT_SYMBOL_EMOJI_H
#define DJINTERP_C_TEXT_SYMBOL_EMOJI_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../djinterp.h"                        // framework root
#include "../../unicode/unicode.h"                    // D_UNICODE_ZWJ,
                                                      // D_UNICODE_VS16
#include "./emoji_flags.h"                            // the flag sequences,
                                                      // for this header's users
#include "../../../../env/c/env_vendor_attributes.h"  // D_THREAD_LOCAL_*
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FACES
//==============================================================================

// core smileys
//   U+1F600-U+1F637

// D_EMOJI_FACE_GRINNING
//   constant: U+1F600, grinning face, in UTF-8.
#define D_EMOJI_FACE_GRINNING                    "\xF0\x9F\x98\x80"  // U+1F600

// D_EMOJI_FACE_BEAMING
//   constant: U+1F601, grinning face with smiling eyes, in UTF-8.
#define D_EMOJI_FACE_BEAMING                     "\xF0\x9F\x98\x81"  // U+1F601

// D_EMOJI_FACE_TEARS_OF_JOY
//   constant: U+1F602, face with tears of joy, in UTF-8.
#define D_EMOJI_FACE_TEARS_OF_JOY                "\xF0\x9F\x98\x82"  // U+1F602

// D_EMOJI_FACE_GRINNING_BIG_EYES
//   constant: U+1F603, smiling face with open mouth, in UTF-8.
#define D_EMOJI_FACE_GRINNING_BIG_EYES           "\xF0\x9F\x98\x83"  // U+1F603

// D_EMOJI_FACE_GRINNING_SMILING_EYES
//   constant: U+1F604, smiling face with open mouth and smiling eyes, in UTF-8.
#define D_EMOJI_FACE_GRINNING_SMILING_EYES       "\xF0\x9F\x98\x84"  // U+1F604

// D_EMOJI_FACE_GRINNING_SWEAT
//   constant: U+1F605, smiling face with open mouth and cold sweat, in UTF-8.
#define D_EMOJI_FACE_GRINNING_SWEAT              "\xF0\x9F\x98\x85"  // U+1F605

// D_EMOJI_FACE_GRINNING_SQUINTING
//   constant: U+1F606, smiling face with open mouth and tightly-closed eyes, in
// UTF-8.
#define D_EMOJI_FACE_GRINNING_SQUINTING          "\xF0\x9F\x98\x86"  // U+1F606

// D_EMOJI_FACE_SMILING_HALO
//   constant: U+1F607, smiling face with halo, in UTF-8.
#define D_EMOJI_FACE_SMILING_HALO                "\xF0\x9F\x98\x87"  // U+1F607

// D_EMOJI_FACE_SMILING_DEVIL
//   constant: U+1F608, smiling face with horns, in UTF-8.
#define D_EMOJI_FACE_SMILING_DEVIL               "\xF0\x9F\x98\x88"  // U+1F608

// D_EMOJI_FACE_WINK
//   constant: U+1F609, winking face, in UTF-8.
#define D_EMOJI_FACE_WINK                        "\xF0\x9F\x98\x89"  // U+1F609

// D_EMOJI_FACE_SMILING_EYES
//   constant: U+1F60A, smiling face with smiling eyes, in UTF-8.
#define D_EMOJI_FACE_SMILING_EYES                "\xF0\x9F\x98\x8A"  // U+1F60A

// D_EMOJI_FACE_SAVORING_FOOD
//   constant: U+1F60B, face savouring delicious food, in UTF-8.
#define D_EMOJI_FACE_SAVORING_FOOD               "\xF0\x9F\x98\x8B"  // U+1F60B

// D_EMOJI_FACE_RELIEVED
//   constant: U+1F60C, relieved face, in UTF-8.
#define D_EMOJI_FACE_RELIEVED                    "\xF0\x9F\x98\x8C"  // U+1F60C

// D_EMOJI_FACE_HEART_EYES
//   constant: U+1F60D, smiling face with heart-shaped eyes, in UTF-8.
#define D_EMOJI_FACE_HEART_EYES                  "\xF0\x9F\x98\x8D"  // U+1F60D

// D_EMOJI_FACE_SUNGLASSES
//   constant: U+1F60E, smiling face with sunglasses, in UTF-8.
#define D_EMOJI_FACE_SUNGLASSES                  "\xF0\x9F\x98\x8E"  // U+1F60E

// D_EMOJI_FACE_SMIRK
//   constant: U+1F60F, smirking face, in UTF-8.
#define D_EMOJI_FACE_SMIRK                       "\xF0\x9F\x98\x8F"  // U+1F60F

// D_EMOJI_FACE_NEUTRAL
//   constant: U+1F610, neutral face, in UTF-8.
#define D_EMOJI_FACE_NEUTRAL                     "\xF0\x9F\x98\x90"  // U+1F610

// D_EMOJI_FACE_EXPRESSIONLESS
//   constant: U+1F611, expressionless face, in UTF-8.
#define D_EMOJI_FACE_EXPRESSIONLESS              "\xF0\x9F\x98\x91"  // U+1F611

// D_EMOJI_FACE_UNAMUSED
//   constant: U+1F612, unamused face, in UTF-8.
#define D_EMOJI_FACE_UNAMUSED                    "\xF0\x9F\x98\x92"  // U+1F612

// D_EMOJI_FACE_DOWNCAST_SWEAT
//   constant: U+1F613, face with cold sweat, in UTF-8.
#define D_EMOJI_FACE_DOWNCAST_SWEAT              "\xF0\x9F\x98\x93"  // U+1F613

// D_EMOJI_FACE_PENSIVE
//   constant: U+1F614, pensive face, in UTF-8.
#define D_EMOJI_FACE_PENSIVE                     "\xF0\x9F\x98\x94"  // U+1F614

// D_EMOJI_FACE_CONFUSED
//   constant: U+1F615, confused face, in UTF-8.
#define D_EMOJI_FACE_CONFUSED                    "\xF0\x9F\x98\x95"  // U+1F615

// D_EMOJI_FACE_CONFOUNDED
//   constant: U+1F616, confounded face, in UTF-8.
#define D_EMOJI_FACE_CONFOUNDED                  "\xF0\x9F\x98\x96"  // U+1F616

// D_EMOJI_FACE_KISSING
//   constant: U+1F617, kissing face, in UTF-8.
#define D_EMOJI_FACE_KISSING                     "\xF0\x9F\x98\x97"  // U+1F617

// D_EMOJI_FACE_KISS_HEART
//   constant: U+1F618, face throwing a kiss, in UTF-8.
#define D_EMOJI_FACE_KISS_HEART                  "\xF0\x9F\x98\x98"  // U+1F618

// D_EMOJI_FACE_KISSING_SMILING_EYES
//   constant: U+1F619, kissing face with smiling eyes, in UTF-8.
#define D_EMOJI_FACE_KISSING_SMILING_EYES        "\xF0\x9F\x98\x99"  // U+1F619

// D_EMOJI_FACE_KISSING_CLOSED_EYES
//   constant: U+1F61A, kissing face with closed eyes, in UTF-8.
#define D_EMOJI_FACE_KISSING_CLOSED_EYES         "\xF0\x9F\x98\x9A"  // U+1F61A

// D_EMOJI_FACE_TONGUE
//   constant: U+1F61B, face with stuck-out tongue, in UTF-8.
#define D_EMOJI_FACE_TONGUE                      "\xF0\x9F\x98\x9B"  // U+1F61B

// D_EMOJI_FACE_WINK_TONGUE
//   constant: U+1F61C, face with stuck-out tongue and winking eye, in UTF-8.
#define D_EMOJI_FACE_WINK_TONGUE                 "\xF0\x9F\x98\x9C"  // U+1F61C

// D_EMOJI_FACE_SQUINT_TONGUE
//   constant: U+1F61D, face with stuck-out tongue and tightly-closed eyes, in
// UTF-8.
#define D_EMOJI_FACE_SQUINT_TONGUE               "\xF0\x9F\x98\x9D"  // U+1F61D

// D_EMOJI_FACE_DISAPPOINTED
//   constant: U+1F61E, disappointed face, in UTF-8.
#define D_EMOJI_FACE_DISAPPOINTED                "\xF0\x9F\x98\x9E"  // U+1F61E

// D_EMOJI_FACE_WORRIED
//   constant: U+1F61F, worried face, in UTF-8.
#define D_EMOJI_FACE_WORRIED                     "\xF0\x9F\x98\x9F"  // U+1F61F

// D_EMOJI_FACE_ANGRY
//   constant: U+1F620, angry face, in UTF-8.
#define D_EMOJI_FACE_ANGRY                       "\xF0\x9F\x98\xA0"  // U+1F620

// D_EMOJI_FACE_POUTING
//   constant: U+1F621, pouting face, in UTF-8.
#define D_EMOJI_FACE_POUTING                     "\xF0\x9F\x98\xA1"  // U+1F621

// D_EMOJI_FACE_CRYING
//   constant: U+1F622, crying face, in UTF-8.
#define D_EMOJI_FACE_CRYING                      "\xF0\x9F\x98\xA2"  // U+1F622

// D_EMOJI_FACE_PERSEVERING
//   constant: U+1F623, persevering face, in UTF-8.
#define D_EMOJI_FACE_PERSEVERING                 "\xF0\x9F\x98\xA3"  // U+1F623

// D_EMOJI_FACE_TRIUMPH
//   constant: U+1F624, face with look of triumph, in UTF-8.
#define D_EMOJI_FACE_TRIUMPH                     "\xF0\x9F\x98\xA4"  // U+1F624

// D_EMOJI_FACE_DISAPPOINTED_RELIEVED
//   constant: U+1F625, disappointed but relieved face, in UTF-8.
#define D_EMOJI_FACE_DISAPPOINTED_RELIEVED       "\xF0\x9F\x98\xA5"  // U+1F625

// D_EMOJI_FACE_FROWNING
//   constant: U+1F626, frowning face with open mouth, in UTF-8.
#define D_EMOJI_FACE_FROWNING                    "\xF0\x9F\x98\xA6"  // U+1F626

// D_EMOJI_FACE_ANGUISHED
//   constant: U+1F627, anguished face, in UTF-8.
#define D_EMOJI_FACE_ANGUISHED                   "\xF0\x9F\x98\xA7"  // U+1F627

// D_EMOJI_FACE_FEARFUL
//   constant: U+1F628, fearful face, in UTF-8.
#define D_EMOJI_FACE_FEARFUL                     "\xF0\x9F\x98\xA8"  // U+1F628

// D_EMOJI_FACE_WEARY
//   constant: U+1F629, weary face, in UTF-8.
#define D_EMOJI_FACE_WEARY                       "\xF0\x9F\x98\xA9"  // U+1F629

// D_EMOJI_FACE_SLEEPY
//   constant: U+1F62A, sleepy face, in UTF-8.
#define D_EMOJI_FACE_SLEEPY                      "\xF0\x9F\x98\xAA"  // U+1F62A

// D_EMOJI_FACE_TIRED
//   constant: U+1F62B, tired face, in UTF-8.
#define D_EMOJI_FACE_TIRED                       "\xF0\x9F\x98\xAB"  // U+1F62B

// D_EMOJI_FACE_GRIMACING
//   constant: U+1F62C, grimacing face, in UTF-8.
#define D_EMOJI_FACE_GRIMACING                   "\xF0\x9F\x98\xAC"  // U+1F62C

// D_EMOJI_FACE_LOUDLY_CRYING
//   constant: U+1F62D, loudly crying face, in UTF-8.
#define D_EMOJI_FACE_LOUDLY_CRYING               "\xF0\x9F\x98\xAD"  // U+1F62D

// D_EMOJI_FACE_OPEN_MOUTH
//   constant: U+1F62E, face with open mouth, in UTF-8.
#define D_EMOJI_FACE_OPEN_MOUTH                  "\xF0\x9F\x98\xAE"  // U+1F62E

// D_EMOJI_FACE_HUSHED
//   constant: U+1F62F, hushed face, in UTF-8.
#define D_EMOJI_FACE_HUSHED                      "\xF0\x9F\x98\xAF"  // U+1F62F

// D_EMOJI_FACE_COLD_SWEAT
//   constant: U+1F630, face with open mouth and cold sweat, in UTF-8.
#define D_EMOJI_FACE_COLD_SWEAT                  "\xF0\x9F\x98\xB0"  // U+1F630

// D_EMOJI_FACE_SCREAM
//   constant: U+1F631, face screaming in fear, in UTF-8.
#define D_EMOJI_FACE_SCREAM                      "\xF0\x9F\x98\xB1"  // U+1F631

// D_EMOJI_FACE_ASTONISHED
//   constant: U+1F632, astonished face, in UTF-8.
#define D_EMOJI_FACE_ASTONISHED                  "\xF0\x9F\x98\xB2"  // U+1F632

// D_EMOJI_FACE_FLUSHED
//   constant: U+1F633, flushed face, in UTF-8.
#define D_EMOJI_FACE_FLUSHED                     "\xF0\x9F\x98\xB3"  // U+1F633

// D_EMOJI_FACE_SLEEPING
//   constant: U+1F634, sleeping face, in UTF-8.
#define D_EMOJI_FACE_SLEEPING                    "\xF0\x9F\x98\xB4"  // U+1F634

// D_EMOJI_FACE_DIZZY_FACE
//   constant: U+1F635, dizzy face, in UTF-8.
#define D_EMOJI_FACE_DIZZY_FACE                  "\xF0\x9F\x98\xB5"  // U+1F635

// D_EMOJI_FACE_NO_MOUTH
//   constant: U+1F636, face without mouth, in UTF-8.
#define D_EMOJI_FACE_NO_MOUTH                    "\xF0\x9F\x98\xB6"  // U+1F636

// D_EMOJI_FACE_MASK
//   constant: U+1F637, face with medical mask, in UTF-8.
#define D_EMOJI_FACE_MASK                        "\xF0\x9F\x98\xB7"  // U+1F637
// additional commonly-used faces:
//   U+1F641-U+1F644
//   U+1F914,
//   U+1F917
//   U+1F928
//   U+1F970-U+1F971
//   U+1F929
//   U+1F92A-U+1F92E

// D_EMOJI_FACE_SLIGHTLY_FROWNING
//   constant: U+1F641, slightly frowning face, in UTF-8.
#define D_EMOJI_FACE_SLIGHTLY_FROWNING           "\xF0\x9F\x99\x81"  // U+1F641

// D_EMOJI_FACE_SLIGHTLY_SMILING
//   constant: U+1F642, slightly smiling face, in UTF-8.
#define D_EMOJI_FACE_SLIGHTLY_SMILING            "\xF0\x9F\x99\x82"  // U+1F642

// D_EMOJI_FACE_UPSIDE_DOWN
//   constant: U+1F643, upside-down face, in UTF-8.
#define D_EMOJI_FACE_UPSIDE_DOWN                 "\xF0\x9F\x99\x83"  // U+1F643

// D_EMOJI_FACE_ROLLING_EYES
//   constant: U+1F644, face with rolling eyes, in UTF-8.
#define D_EMOJI_FACE_ROLLING_EYES                "\xF0\x9F\x99\x84"  // U+1F644

// D_EMOJI_FACE_THINKING
//   constant: U+1F914, thinking face, in UTF-8.
#define D_EMOJI_FACE_THINKING                    "\xF0\x9F\xA4\x94"  // U+1F914

// D_EMOJI_FACE_HUGGING
//   constant: U+1F917, hugging face, in UTF-8.
#define D_EMOJI_FACE_HUGGING                     "\xF0\x9F\xA4\x97"  // U+1F917

// D_EMOJI_FACE_RAISED_EYEBROW
//   constant: U+1F928, face with one eyebrow raised, in UTF-8.
#define D_EMOJI_FACE_RAISED_EYEBROW              "\xF0\x9F\xA4\xA8"  // U+1F928

// D_EMOJI_FACE_STAR_STRUCK
//   constant: U+1F929, grinning face with star eyes, in UTF-8.
#define D_EMOJI_FACE_STAR_STRUCK                 "\xF0\x9F\xA4\xA9"  // U+1F929

// D_EMOJI_FACE_ZANY
//   constant: U+1F92A, grinning face with one large and one small eye, in
// UTF-8.
#define D_EMOJI_FACE_ZANY                        "\xF0\x9F\xA4\xAA"  // U+1F92A

// D_EMOJI_FACE_SHUSHING
//   constant: U+1F92B, face with finger covering closed lips, in UTF-8.
#define D_EMOJI_FACE_SHUSHING                    "\xF0\x9F\xA4\xAB"  // U+1F92B

// D_EMOJI_FACE_VOMIT
//   constant: U+1F92E, face with open mouth vomiting, in UTF-8.
#define D_EMOJI_FACE_VOMIT                       "\xF0\x9F\xA4\xAE"  // U+1F92E

// D_EMOJI_FACE_SMILING_WITH_HEARTS
//   constant: U+1F970, smiling face with smiling eyes and three hearts, in
// UTF-8.
#define D_EMOJI_FACE_SMILING_WITH_HEARTS         "\xF0\x9F\xA5\xB0"  // U+1F970

// D_EMOJI_FACE_YAWNING
//   constant: U+1F971, yawning face, in UTF-8.
#define D_EMOJI_FACE_YAWNING                     "\xF0\x9F\xA5\xB1"  // U+1F971

// D_EMOJI_FACE_DISTORTED
//   constant: U+1FAEA, distorted face, in UTF-8 (Unicode 17.0).
#define D_EMOJI_FACE_DISTORTED                   "\xF0\x9F\xAB\xAA"  // U+1FAEA


//==============================================================================
// 2.  PEOPLE
//==============================================================================

// basic people

// D_EMOJI_PEOPLE_BABY
//   constant: U+1F476, baby, in UTF-8.
#define D_EMOJI_PEOPLE_BABY                      "\xF0\x9F\x91\xB6"  // U+1F476

// D_EMOJI_PEOPLE_CHILD
//   constant: U+1F9D2, child, in UTF-8.
#define D_EMOJI_PEOPLE_CHILD                     "\xF0\x9F\xA7\x92"  // U+1F9D2

// D_EMOJI_PEOPLE_BOY
//   constant: U+1F466, boy, in UTF-8.
#define D_EMOJI_PEOPLE_BOY                       "\xF0\x9F\x91\xA6"  // U+1F466

// D_EMOJI_PEOPLE_GIRL
//   constant: U+1F467, girl, in UTF-8.
#define D_EMOJI_PEOPLE_GIRL                      "\xF0\x9F\x91\xA7"  // U+1F467

// D_EMOJI_PEOPLE_PERSON
//   constant: U+1F9D1, adult, in UTF-8.
#define D_EMOJI_PEOPLE_PERSON                    "\xF0\x9F\xA7\x91"  // U+1F9D1

// D_EMOJI_PEOPLE_MAN
//   constant: U+1F468, man, in UTF-8.
#define D_EMOJI_PEOPLE_MAN                       "\xF0\x9F\x91\xA8"  // U+1F468

// D_EMOJI_PEOPLE_WOMAN
//   constant: U+1F469, woman, in UTF-8.
#define D_EMOJI_PEOPLE_WOMAN                     "\xF0\x9F\x91\xA9"  // U+1F469

// D_EMOJI_PEOPLE_OLDER_PERSON
//   constant: U+1F9D3, older adult, in UTF-8.
#define D_EMOJI_PEOPLE_OLDER_PERSON              "\xF0\x9F\xA7\x93"  // U+1F9D3

// D_EMOJI_PEOPLE_OLD_MAN
//   constant: U+1F474, older man, in UTF-8.
#define D_EMOJI_PEOPLE_OLD_MAN                   "\xF0\x9F\x91\xB4"  // U+1F474

// D_EMOJI_PEOPLE_OLD_WOMAN
//   constant: U+1F475, older woman, in UTF-8.
#define D_EMOJI_PEOPLE_OLD_WOMAN                 "\xF0\x9F\x91\xB5"  // U+1F475
// hand gestures

// D_EMOJI_HAND_WAVING
//   constant: U+1F44B, waving hand sign, in UTF-8.
#define D_EMOJI_HAND_WAVING                      "\xF0\x9F\x91\x8B"  // U+1F44B

// D_EMOJI_HAND_RAISED_PALM
//   constant: U+270B, raised hand, in UTF-8.
#define D_EMOJI_HAND_RAISED_PALM                 "\xE2\x9C\x8B"      // U+270B

// D_EMOJI_HAND_VULCAN_SALUTE
//   constant: U+1F596, raised hand with part between middle and ring fingers,
// in UTF-8.
#define D_EMOJI_HAND_VULCAN_SALUTE               "\xF0\x9F\x96\x96"  // U+1F596

// D_EMOJI_HAND_OK
//   constant: U+1F44C, ok hand sign, in UTF-8.
#define D_EMOJI_HAND_OK                          "\xF0\x9F\x91\x8C"  // U+1F44C

// D_EMOJI_HAND_PEACE_VICTORY
//   constant: U+270C, victory hand, in UTF-8.
#define D_EMOJI_HAND_PEACE_VICTORY               "\xE2\x9C\x8C"      // U+270C

// D_EMOJI_HAND_LOVE_YOU
//   constant: U+1F91F, i love you hand sign, in UTF-8.
#define D_EMOJI_HAND_LOVE_YOU                    "\xF0\x9F\xA4\x9F"  // U+1F91F

// D_EMOJI_HAND_HORNS
//   constant: U+1F918, sign of the horns, in UTF-8.
#define D_EMOJI_HAND_HORNS                       "\xF0\x9F\xA4\x98"  // U+1F918

// D_EMOJI_HAND_CALL_ME
//   constant: U+1F919, call me hand, in UTF-8.
#define D_EMOJI_HAND_CALL_ME                     "\xF0\x9F\xA4\x99"  // U+1F919

// D_EMOJI_HAND_POINT_LEFT
//   constant: U+1F448, white left pointing backhand index, in UTF-8.
#define D_EMOJI_HAND_POINT_LEFT                  "\xF0\x9F\x91\x88"  // U+1F448

// D_EMOJI_HAND_POINT_RIGHT
//   constant: U+1F449, white right pointing backhand index, in UTF-8.
#define D_EMOJI_HAND_POINT_RIGHT                 "\xF0\x9F\x91\x89"  // U+1F449

// D_EMOJI_HAND_POINT_UP_2
//   constant: U+1F446, white up pointing backhand index, in UTF-8.
#define D_EMOJI_HAND_POINT_UP_2                  "\xF0\x9F\x91\x86"  // U+1F446

// D_EMOJI_HAND_POINT_DOWN
//   constant: U+1F447, white down pointing backhand index, in UTF-8.
#define D_EMOJI_HAND_POINT_DOWN                  "\xF0\x9F\x91\x87"  // U+1F447

// D_EMOJI_HAND_POINT_UP
//   constant: U+261D, white up pointing index, in UTF-8.
#define D_EMOJI_HAND_POINT_UP                    "\xE2\x98\x9D"      // U+261D

// D_EMOJI_HAND_THUMBS_UP
//   constant: U+1F44D, thumbs up sign, in UTF-8.
#define D_EMOJI_HAND_THUMBS_UP                   "\xF0\x9F\x91\x8D"  // U+1F44D

// D_EMOJI_HAND_THUMBS_DOWN
//   constant: U+1F44E, thumbs down sign, in UTF-8.
#define D_EMOJI_HAND_THUMBS_DOWN                 "\xF0\x9F\x91\x8E"  // U+1F44E

// D_EMOJI_HAND_FIST_RAISED
//   constant: U+270A, raised fist, in UTF-8.
#define D_EMOJI_HAND_FIST_RAISED                 "\xE2\x9C\x8A"      // U+270A

// D_EMOJI_HAND_FIST_ONCOMING
//   constant: U+1F44A, fisted hand sign, in UTF-8.
#define D_EMOJI_HAND_FIST_ONCOMING               "\xF0\x9F\x91\x8A"  // U+1F44A

// D_EMOJI_HAND_CLAP
//   constant: U+1F44F, clapping hands sign, in UTF-8.
#define D_EMOJI_HAND_CLAP                        "\xF0\x9F\x91\x8F"  // U+1F44F

// D_EMOJI_HAND_OPEN_HANDS
//   constant: U+1F450, open hands sign, in UTF-8.
#define D_EMOJI_HAND_OPEN_HANDS                  "\xF0\x9F\x91\x90"  // U+1F450

// D_EMOJI_HAND_PALMS_UP
//   constant: U+1F932, palms up together, in UTF-8.
#define D_EMOJI_HAND_PALMS_UP                    "\xF0\x9F\xA4\xB2"  // U+1F932

// D_EMOJI_HANDSHAKE
//   constant: U+1F91D, handshake, in UTF-8.
#define D_EMOJI_HANDSHAKE                        "\xF0\x9F\xA4\x9D"  // U+1F91D

// D_EMOJI_HANDS_FOLDED
//   constant: U+1F64F, person with folded hands, in UTF-8.
#define D_EMOJI_HANDS_FOLDED                     "\xF0\x9F\x99\x8F"  // U+1F64F
// body parts

// D_EMOJI_BODY_FLEXED_BICEP
//   constant: U+1F4AA, flexed biceps, in UTF-8.
#define D_EMOJI_BODY_FLEXED_BICEP                "\xF0\x9F\x92\xAA"  // U+1F4AA

// D_EMOJI_BODY_MECHANICAL_ARM
//   constant: U+1F9BE, mechanical arm, in UTF-8.
#define D_EMOJI_BODY_MECHANICAL_ARM              "\xF0\x9F\xA6\xBE"  // U+1F9BE

// D_EMOJI_BODY_MECHANICAL_LEG
//   constant: U+1F9BF, mechanical leg, in UTF-8.
#define D_EMOJI_BODY_MECHANICAL_LEG              "\xF0\x9F\xA6\xBF"  // U+1F9BF

// D_EMOJI_BODY_LEG
//   constant: U+1F9B5, leg, in UTF-8.
#define D_EMOJI_BODY_LEG                         "\xF0\x9F\xA6\xB5"  // U+1F9B5

// D_EMOJI_BODY_FOOT
//   constant: U+1F9B6, foot, in UTF-8.
#define D_EMOJI_BODY_FOOT                        "\xF0\x9F\xA6\xB6"  // U+1F9B6

// D_EMOJI_BODY_EAR
//   constant: U+1F442, ear, in UTF-8.
#define D_EMOJI_BODY_EAR                         "\xF0\x9F\x91\x82"  // U+1F442

// D_EMOJI_BODY_EAR_WITH_HEARING_AID
//   constant: U+1F9BB, ear with hearing aid, in UTF-8.
#define D_EMOJI_BODY_EAR_WITH_HEARING_AID        "\xF0\x9F\xA6\xBB"  // U+1F9BB

// D_EMOJI_BODY_NOSE
//   constant: U+1F443, nose, in UTF-8.
#define D_EMOJI_BODY_NOSE                        "\xF0\x9F\x91\x83"  // U+1F443

// D_EMOJI_BODY_BRAIN
//   constant: U+1F9E0, brain, in UTF-8.
#define D_EMOJI_BODY_BRAIN                       "\xF0\x9F\xA7\xA0"  // U+1F9E0

// D_EMOJI_BODY_ANATOMICAL_HEART
//   constant: U+1FAC0, anatomical heart, in UTF-8.
#define D_EMOJI_BODY_ANATOMICAL_HEART            "\xF0\x9F\xAB\x80"  // U+1FAC0

// D_EMOJI_BODY_LUNGS
//   constant: U+1FAC1, lungs, in UTF-8.
#define D_EMOJI_BODY_LUNGS                       "\xF0\x9F\xAB\x81"  // U+1FAC1

// D_EMOJI_BODY_TOOTH
//   constant: U+1F9B7, tooth, in UTF-8.
#define D_EMOJI_BODY_TOOTH                       "\xF0\x9F\xA6\xB7"  // U+1F9B7

// D_EMOJI_BODY_BONE
//   constant: U+1F9B4, bone, in UTF-8.
#define D_EMOJI_BODY_BONE                        "\xF0\x9F\xA6\xB4"  // U+1F9B4

// D_EMOJI_BODY_EYES
//   constant: U+1F440, eyes, in UTF-8.
#define D_EMOJI_BODY_EYES                        "\xF0\x9F\x91\x80"  // U+1F440

// D_EMOJI_BODY_EYE
//   constant: U+1F441, eye, in UTF-8.
#define D_EMOJI_BODY_EYE                         "\xF0\x9F\x91\x81"  // U+1F441

// D_EMOJI_BODY_TONGUE
//   constant: U+1F445, tongue, in UTF-8.
#define D_EMOJI_BODY_TONGUE                      "\xF0\x9F\x91\x85"  // U+1F445

// D_EMOJI_BODY_LIPS
//   constant: U+1F444, mouth, in UTF-8.
#define D_EMOJI_BODY_LIPS                        "\xF0\x9F\x91\x84"  // U+1F444
// gestures and poses

// D_EMOJI_GESTURE_PERSON_FACEPALM
//   constant: U+1F926, face palm, in UTF-8.
#define D_EMOJI_GESTURE_PERSON_FACEPALM          "\xF0\x9F\xA4\xA6"  // U+1F926

// D_EMOJI_GESTURE_PERSON_SHRUG
//   constant: U+1F937, shrug, in UTF-8.
#define D_EMOJI_GESTURE_PERSON_SHRUG             "\xF0\x9F\xA4\xB7"  // U+1F937

// D_EMOJI_GESTURE_PERSON_GESTURING_NO
//   constant: U+1F645, face with no good gesture, in UTF-8.
#define D_EMOJI_GESTURE_PERSON_GESTURING_NO      "\xF0\x9F\x99\x85"  // U+1F645

// D_EMOJI_GESTURE_PERSON_GESTURING_OK
//   constant: U+1F646, face with ok gesture, in UTF-8.
#define D_EMOJI_GESTURE_PERSON_GESTURING_OK      "\xF0\x9F\x99\x86"  // U+1F646

// D_EMOJI_GESTURE_PERSON_TIPPING_HAND
//   constant: U+1F481, information desk person, in UTF-8.
#define D_EMOJI_GESTURE_PERSON_TIPPING_HAND      "\xF0\x9F\x92\x81"  // U+1F481

// D_EMOJI_GESTURE_PERSON_RAISING_HAND
//   constant: U+1F64B, happy person raising one hand, in UTF-8.
#define D_EMOJI_GESTURE_PERSON_RAISING_HAND      "\xF0\x9F\x99\x8B"  // U+1F64B

// D_EMOJI_GESTURE_DEAF_PERSON
//   constant: U+1F9CF, deaf person, in UTF-8.
#define D_EMOJI_GESTURE_DEAF_PERSON              "\xF0\x9F\xA7\x8F"  // U+1F9CF

// D_EMOJI_GESTURE_PERSON_BOWING
//   constant: U+1F647, person bowing deeply, in UTF-8.
#define D_EMOJI_GESTURE_PERSON_BOWING            "\xF0\x9F\x99\x87"  // U+1F647
// professions

// D_EMOJI_PROFESSION_HEALTH_WORKER
//   constant: U+1F9D1 U+200D U+2695 U+FE0F, adult, ZWJ, staff of aesculapius,
// VS16, in UTF-8.
#define D_EMOJI_PROFESSION_HEALTH_WORKER         "\xF0\x9F\xA7\x91\xE2\x80\x8D\xE2\x9A\x95\xEF\xB8\x8F"  // U+1F9D1 U+200D U+2695 U+FE0F

// D_EMOJI_PROFESSION_DOCTOR
//   constant: U+1F468 U+200D U+2695 U+FE0F, man, ZWJ, staff of aesculapius,
// VS16, in UTF-8.
#define D_EMOJI_PROFESSION_DOCTOR                "\xF0\x9F\x91\xA8\xE2\x80\x8D\xE2\x9A\x95\xEF\xB8\x8F"  // U+1F468 U+200D U+2695 U+FE0F

// D_EMOJI_PROFESSION_NURSE
//   constant: U+1F469 U+200D U+2695 U+FE0F, woman, ZWJ, staff of aesculapius,
// VS16, in UTF-8.
#define D_EMOJI_PROFESSION_NURSE                 "\xF0\x9F\x91\xA9\xE2\x80\x8D\xE2\x9A\x95\xEF\xB8\x8F"  // U+1F469 U+200D U+2695 U+FE0F

// D_EMOJI_PROFESSION_TEACHER
//   constant: U+1F9D1 U+200D U+1F3EB, adult, ZWJ, school, in UTF-8.
#define D_EMOJI_PROFESSION_TEACHER               "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x8F\xAB"  // U+1F9D1 U+200D U+1F3EB

// D_EMOJI_PROFESSION_JUDGE
//   constant: U+1F9D1 U+200D U+2696 U+FE0F, adult, ZWJ, scales, VS16, in UTF-8.
#define D_EMOJI_PROFESSION_JUDGE                 "\xF0\x9F\xA7\x91\xE2\x80\x8D\xE2\x9A\x96\xEF\xB8\x8F"  // U+1F9D1 U+200D U+2696 U+FE0F

// D_EMOJI_PROFESSION_FARMER
//   constant: U+1F9D1 U+200D U+1F33E, adult, ZWJ, ear of rice, in UTF-8.
#define D_EMOJI_PROFESSION_FARMER                "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x8C\xBE"  // U+1F9D1 U+200D U+1F33E

// D_EMOJI_PROFESSION_COOK
//   constant: U+1F9D1 U+200D U+1F373, adult, ZWJ, cooking, in UTF-8.
#define D_EMOJI_PROFESSION_COOK                  "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x8D\xB3"  // U+1F9D1 U+200D U+1F373

// D_EMOJI_PROFESSION_MECHANIC
//   constant: U+1F9D1 U+200D U+1F527, adult, ZWJ, wrench, in UTF-8.
#define D_EMOJI_PROFESSION_MECHANIC              "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x94\xA7"  // U+1F9D1 U+200D U+1F527

// D_EMOJI_PROFESSION_FACTORY_WORKER
//   constant: U+1F9D1 U+200D U+1F3ED, adult, ZWJ, factory, in UTF-8.
#define D_EMOJI_PROFESSION_FACTORY_WORKER        "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x8F\xAD"  // U+1F9D1 U+200D U+1F3ED

// D_EMOJI_PROFESSION_OFFICE_WORKER
//   constant: U+1F9D1 U+200D U+1F4BC, adult, ZWJ, briefcase, in UTF-8.
#define D_EMOJI_PROFESSION_OFFICE_WORKER         "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x92\xBC"  // U+1F9D1 U+200D U+1F4BC

// D_EMOJI_PROFESSION_SCIENTIST
//   constant: U+1F9D1 U+200D U+1F52C, adult, ZWJ, microscope, in UTF-8.
#define D_EMOJI_PROFESSION_SCIENTIST             "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x94\xAC"  // U+1F9D1 U+200D U+1F52C

// D_EMOJI_PROFESSION_TECHNOLOGIST
//   constant: U+1F9D1 U+200D U+1F4BB, adult, ZWJ, personal computer, in UTF-8.
#define D_EMOJI_PROFESSION_TECHNOLOGIST          "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x92\xBB"  // U+1F9D1 U+200D U+1F4BB

// D_EMOJI_PROFESSION_SINGER
//   constant: U+1F9D1 U+200D U+1F3A4, adult, ZWJ, microphone, in UTF-8.
#define D_EMOJI_PROFESSION_SINGER                "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x8E\xA4"  // U+1F9D1 U+200D U+1F3A4

// D_EMOJI_PROFESSION_ARTIST
//   constant: U+1F9D1 U+200D U+1F3A8, adult, ZWJ, artist palette, in UTF-8.
#define D_EMOJI_PROFESSION_ARTIST                "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x8E\xA8"  // U+1F9D1 U+200D U+1F3A8

// D_EMOJI_PROFESSION_PILOT
//   constant: U+1F9D1 U+200D U+2708 U+FE0F, adult, ZWJ, airplane, VS16, in
// UTF-8.
#define D_EMOJI_PROFESSION_PILOT                 "\xF0\x9F\xA7\x91\xE2\x80\x8D\xE2\x9C\x88\xEF\xB8\x8F"  // U+1F9D1 U+200D U+2708 U+FE0F

// D_EMOJI_PROFESSION_ASTRONAUT
//   constant: U+1F9D1 U+200D U+1F680, adult, ZWJ, rocket, in UTF-8.
#define D_EMOJI_PROFESSION_ASTRONAUT             "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x9A\x80"  // U+1F9D1 U+200D U+1F680

// D_EMOJI_PROFESSION_FIREFIGHTER
//   constant: U+1F9D1 U+200D U+1F692, adult, ZWJ, fire engine, in UTF-8.
#define D_EMOJI_PROFESSION_FIREFIGHTER           "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x9A\x92"  // U+1F9D1 U+200D U+1F692

// D_EMOJI_PROFESSION_STUDENT
//   constant: U+1F9D1 U+200D U+1F393, adult, ZWJ, graduation cap, in UTF-8.
#define D_EMOJI_PROFESSION_STUDENT               "\xF0\x9F\xA7\x91\xE2\x80\x8D\xF0\x9F\x8E\x93"  // U+1F9D1 U+200D U+1F393

// D_EMOJI_PROFESSION_POLICE_OFFICER
//   constant: U+1F46E, police officer, in UTF-8.
#define D_EMOJI_PROFESSION_POLICE_OFFICER        "\xF0\x9F\x91\xAE"  // U+1F46E

// D_EMOJI_PROFESSION_DETECTIVE
//   constant: U+1F575, sleuth or spy, in UTF-8.
#define D_EMOJI_PROFESSION_DETECTIVE             "\xF0\x9F\x95\xB5"  // U+1F575

// D_EMOJI_PROFESSION_GUARD
//   constant: U+1F482, guardsman, in UTF-8.
#define D_EMOJI_PROFESSION_GUARD                 "\xF0\x9F\x92\x82"  // U+1F482

// D_EMOJI_PROFESSION_CONSTRUCTION_WORKER
//   constant: U+1F477, construction worker, in UTF-8.
#define D_EMOJI_PROFESSION_CONSTRUCTION_WORKER   "\xF0\x9F\x91\xB7"  // U+1F477

// D_EMOJI_PROFESSION_PRINCE
//   constant: U+1F934, prince, in UTF-8.
#define D_EMOJI_PROFESSION_PRINCE                "\xF0\x9F\xA4\xB4"  // U+1F934

// D_EMOJI_PROFESSION_PRINCESS
//   constant: U+1F478, princess, in UTF-8.
#define D_EMOJI_PROFESSION_PRINCESS              "\xF0\x9F\x91\xB8"  // U+1F478

// D_EMOJI_PROFESSION_PERSON_TURBAN
//   constant: U+1F473, man with turban, in UTF-8.
#define D_EMOJI_PROFESSION_PERSON_TURBAN         "\xF0\x9F\x91\xB3"  // U+1F473

// D_EMOJI_PROFESSION_PERSON_SKULLCAP
//   constant: U+1F472, man with gua pi mao, in UTF-8.
#define D_EMOJI_PROFESSION_PERSON_SKULLCAP       "\xF0\x9F\x91\xB2"  // U+1F472

// D_EMOJI_PROFESSION_BABY_ANGEL
//   constant: U+1F47C, baby angel, in UTF-8.
#define D_EMOJI_PROFESSION_BABY_ANGEL            "\xF0\x9F\x91\xBC"  // U+1F47C
// fantasy/roleplay

// D_EMOJI_FANTASY_MAGE
//   constant: U+1F9D9, mage, in UTF-8.
#define D_EMOJI_FANTASY_MAGE                     "\xF0\x9F\xA7\x99"  // U+1F9D9

// D_EMOJI_FANTASY_FAIRY
//   constant: U+1F9DA, fairy, in UTF-8.
#define D_EMOJI_FANTASY_FAIRY                    "\xF0\x9F\xA7\x9A"  // U+1F9DA

// D_EMOJI_FANTASY_VAMPIRE
//   constant: U+1F9DB, vampire, in UTF-8.
#define D_EMOJI_FANTASY_VAMPIRE                  "\xF0\x9F\xA7\x9B"  // U+1F9DB

// D_EMOJI_FANTASY_MERPERSON
//   constant: U+1F9DC, merperson, in UTF-8.
#define D_EMOJI_FANTASY_MERPERSON                "\xF0\x9F\xA7\x9C"  // U+1F9DC

// D_EMOJI_FANTASY_ELF
//   constant: U+1F9DD, elf, in UTF-8.
#define D_EMOJI_FANTASY_ELF                      "\xF0\x9F\xA7\x9D"  // U+1F9DD

// D_EMOJI_FANTASY_GENIE
//   constant: U+1F9DE, genie, in UTF-8.
#define D_EMOJI_FANTASY_GENIE                    "\xF0\x9F\xA7\x9E"  // U+1F9DE

// D_EMOJI_FANTASY_ZOMBIE
//   constant: U+1F9DF, zombie, in UTF-8.
#define D_EMOJI_FANTASY_ZOMBIE                   "\xF0\x9F\xA7\x9F"  // U+1F9DF

// D_EMOJI_FANTASY_HAIRY_CREATURE
//   constant: U+1FAC8, hairy creature, in UTF-8 (Unicode 17.0).
#define D_EMOJI_FANTASY_HAIRY_CREATURE           "\xF0\x9F\xAB\x88"  // U+1FAC8
// activities

// D_EMOJI_ACTIVITY_PERSON_WALKING
//   constant: U+1F6B6, pedestrian, in UTF-8.
#define D_EMOJI_ACTIVITY_PERSON_WALKING          "\xF0\x9F\x9A\xB6"  // U+1F6B6

// D_EMOJI_ACTIVITY_PERSON_RUNNING
//   constant: U+1F3C3, runner, in UTF-8.
#define D_EMOJI_ACTIVITY_PERSON_RUNNING          "\xF0\x9F\x8F\x83"  // U+1F3C3

// D_EMOJI_ACTIVITY_PERSON_DANCING
//   constant: U+1F57A, man dancing, in UTF-8.
#define D_EMOJI_ACTIVITY_PERSON_DANCING          "\xF0\x9F\x95\xBA"  // U+1F57A

// D_EMOJI_ACTIVITY_WOMAN_DANCING
//   constant: U+1F483, dancer, in UTF-8.
#define D_EMOJI_ACTIVITY_WOMAN_DANCING           "\xF0\x9F\x92\x83"  // U+1F483

// D_EMOJI_ACTIVITY_PEOPLE_DANCING
//   constant: U+1F46F, woman with bunny ears, in UTF-8.
#define D_EMOJI_ACTIVITY_PEOPLE_DANCING          "\xF0\x9F\x91\xAF"  // U+1F46F
// family groups
// traditional families (man-woman + children)

// D_EMOJI_FAMILY_MAN_WOMAN_BOY
//   pre-defined constant: emoji code for family - man, woman, boy
// Equivalent to:
//   U+1F468 U+200D U+1F469 U+200D U+1F466
//   \xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA6
#define D_EMOJI_FAMILY_MAN_WOMAN_BOY                                           \
    D_EMOJI_PEOPLE_MAN D_UNICODE_ZWJ D_EMOJI_PEOPLE_WOMAN D_UNICODE_ZWJ        \
    D_EMOJI_PEOPLE_BOY

// D_EMOJI_FAMILY_MAN_WOMAN_GIRL
//   constant: U+1F468 U+200D U+1F469 U+200D U+1F467, man, ZWJ, woman, ZWJ,
// girl, in UTF-8.
#define D_EMOJI_FAMILY_MAN_WOMAN_GIRL            "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F468 U+200D U+1F469 U+200D U+1F467

// D_EMOJI_FAMILY_MAN_WOMAN_GIRL_BOY
//   constant: U+1F468 U+200D U+1F469 U+200D U+1F467 U+200D U+1F466, man, ZWJ,
// woman, ZWJ, girl, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_MAN_WOMAN_GIRL_BOY        "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F469 U+200D U+1F467 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_WOMAN_BOY_BOY
//   constant: U+1F468 U+200D U+1F469 U+200D U+1F466 U+200D U+1F466, man, ZWJ,
// woman, ZWJ, boy, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_MAN_WOMAN_BOY_BOY         "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA6\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F469 U+200D U+1F466 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_WOMAN_GIRL_GIRL
//   constant: U+1F468 U+200D U+1F469 U+200D U+1F467 U+200D U+1F467, man, ZWJ,
// woman, ZWJ, girl, ZWJ, girl, in UTF-8.
#define D_EMOJI_FAMILY_MAN_WOMAN_GIRL_GIRL       "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F468 U+200D U+1F469 U+200D U+1F467 U+200D U+1F467
// same-sex families (man-man + children)

// D_EMOJI_FAMILY_MAN_MAN_BOY
//   constant: U+1F468 U+200D U+1F468 U+200D U+1F466, man, ZWJ, man, ZWJ, boy,
// in UTF-8.
#define D_EMOJI_FAMILY_MAN_MAN_BOY               "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F468 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_MAN_GIRL
//   constant: U+1F468 U+200D U+1F468 U+200D U+1F467, man, ZWJ, man, ZWJ, girl,
// in UTF-8.
#define D_EMOJI_FAMILY_MAN_MAN_GIRL              "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F468 U+200D U+1F468 U+200D U+1F467

// D_EMOJI_FAMILY_MAN_MAN_GIRL_BOY
//   constant: U+1F468 U+200D U+1F468 U+200D U+1F467 U+200D U+1F466, man, ZWJ,
// man, ZWJ, girl, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_MAN_MAN_GIRL_BOY          "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F468 U+200D U+1F467 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_MAN_BOY_BOY
//   constant: U+1F468 U+200D U+1F468 U+200D U+1F466 U+200D U+1F466, man, ZWJ,
// man, ZWJ, boy, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_MAN_MAN_BOY_BOY           "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA6\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F468 U+200D U+1F466 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_MAN_GIRL_GIRL
//   constant: U+1F468 U+200D U+1F468 U+200D U+1F467 U+200D U+1F467, man, ZWJ,
// man, ZWJ, girl, ZWJ, girl, in UTF-8.
#define D_EMOJI_FAMILY_MAN_MAN_GIRL_GIRL         "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F468 U+200D U+1F468 U+200D U+1F467 U+200D U+1F467
// same-sex families (woman-woman + children)

// D_EMOJI_FAMILY_WOMAN_WOMAN_BOY
//   constant: U+1F469 U+200D U+1F469 U+200D U+1F466, woman, ZWJ, woman, ZWJ,
// boy, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_WOMAN_BOY           "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F469 U+200D U+1F469 U+200D U+1F466

// D_EMOJI_FAMILY_WOMAN_WOMAN_GIRL
//   constant: U+1F469 U+200D U+1F469 U+200D U+1F467, woman, ZWJ, woman, ZWJ,
// girl, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_WOMAN_GIRL          "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F469 U+200D U+1F469 U+200D U+1F467

// D_EMOJI_FAMILY_WOMAN_WOMAN_GIRL_BOY
//   constant: U+1F469 U+200D U+1F469 U+200D U+1F467 U+200D U+1F466, woman, ZWJ,
// woman, ZWJ, girl, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_WOMAN_GIRL_BOY      "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F469 U+200D U+1F469 U+200D U+1F467 U+200D U+1F466

// D_EMOJI_FAMILY_WOMAN_WOMAN_BOY_BOY
//   constant: U+1F469 U+200D U+1F469 U+200D U+1F466 U+200D U+1F466, woman, ZWJ,
// woman, ZWJ, boy, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_WOMAN_BOY_BOY       "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA6\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F469 U+200D U+1F469 U+200D U+1F466 U+200D U+1F466

// D_EMOJI_FAMILY_WOMAN_WOMAN_GIRL_GIRL
//   constant: U+1F469 U+200D U+1F469 U+200D U+1F467 U+200D U+1F467, woman, ZWJ,
// woman, ZWJ, girl, ZWJ, girl, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_WOMAN_GIRL_GIRL     "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F469 U+200D U+1F469 U+200D U+1F467 U+200D U+1F467
// single parent families

// D_EMOJI_FAMILY_MAN_BOY
//   constant: U+1F468 U+200D U+1F466, man, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_MAN_BOY                   "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_GIRL
//   constant: U+1F468 U+200D U+1F467, man, ZWJ, girl, in UTF-8.
#define D_EMOJI_FAMILY_MAN_GIRL                  "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F468 U+200D U+1F467

// D_EMOJI_FAMILY_MAN_GIRL_BOY
//   constant: U+1F468 U+200D U+1F467 U+200D U+1F466, man, ZWJ, girl, ZWJ, boy,
// in UTF-8.
#define D_EMOJI_FAMILY_MAN_GIRL_BOY              "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F467 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_BOY_BOY
//   constant: U+1F468 U+200D U+1F466 U+200D U+1F466, man, ZWJ, boy, ZWJ, boy,
// in UTF-8.
#define D_EMOJI_FAMILY_MAN_BOY_BOY               "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA6\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F468 U+200D U+1F466 U+200D U+1F466

// D_EMOJI_FAMILY_MAN_GIRL_GIRL
//   constant: U+1F468 U+200D U+1F467 U+200D U+1F467, man, ZWJ, girl, ZWJ, girl,
// in UTF-8.
#define D_EMOJI_FAMILY_MAN_GIRL_GIRL             "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F468 U+200D U+1F467 U+200D U+1F467

// D_EMOJI_FAMILY_WOMAN_BOY
//   constant: U+1F469 U+200D U+1F466, woman, ZWJ, boy, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_BOY                 "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F469 U+200D U+1F466

// D_EMOJI_FAMILY_WOMAN_GIRL
//   constant: U+1F469 U+200D U+1F467, woman, ZWJ, girl, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_GIRL                "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F469 U+200D U+1F467

// D_EMOJI_FAMILY_WOMAN_GIRL_BOY
//   constant: U+1F469 U+200D U+1F467 U+200D U+1F466, woman, ZWJ, girl, ZWJ,
// boy, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_GIRL_BOY            "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F469 U+200D U+1F467 U+200D U+1F466

// D_EMOJI_FAMILY_WOMAN_BOY_BOY
//   constant: U+1F469 U+200D U+1F466 U+200D U+1F466, woman, ZWJ, boy, ZWJ, boy,
// in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_BOY_BOY             "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA6\xE2\x80\x8D\xF0\x9F\x91\xA6"  // U+1F469 U+200D U+1F466 U+200D U+1F466

// D_EMOJI_FAMILY_WOMAN_GIRL_GIRL
//   constant: U+1F469 U+200D U+1F467 U+200D U+1F467, woman, ZWJ, girl, ZWJ,
// girl, in UTF-8.
#define D_EMOJI_FAMILY_WOMAN_GIRL_GIRL           "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7\xE2\x80\x8D\xF0\x9F\x91\xA7"  // U+1F469 U+200D U+1F467 U+200D U+1F467
// couples

// D_EMOJI_COUPLE_KISS
//   constant: U+1F48F, kiss, in UTF-8.
#define D_EMOJI_COUPLE_KISS                      "\xF0\x9F\x92\x8F"  // U+1F48F

// D_EMOJI_COUPLE_WITH_HEART
//   constant: U+1F491, couple with heart, in UTF-8.
#define D_EMOJI_COUPLE_WITH_HEART                "\xF0\x9F\x92\x91"  // U+1F491


//==============================================================================
// 3.  ANIMALS
//==============================================================================

// mammals (land)

// D_EMOJI_ANIMAL_MONKEY_FACE
//   constant: U+1F435, monkey face, in UTF-8.
#define D_EMOJI_ANIMAL_MONKEY_FACE               "\xF0\x9F\x90\xB5"  // U+1F435

// D_EMOJI_ANIMAL_MONKEY
//   constant: U+1F412, monkey, in UTF-8.
#define D_EMOJI_ANIMAL_MONKEY                    "\xF0\x9F\x90\x92"  // U+1F412

// D_EMOJI_ANIMAL_GORILLA
//   constant: U+1F98D, gorilla, in UTF-8.
#define D_EMOJI_ANIMAL_GORILLA                   "\xF0\x9F\xA6\x8D"  // U+1F98D

// D_EMOJI_ANIMAL_ORANGUTAN
//   constant: U+1F9A7, orangutan, in UTF-8.
#define D_EMOJI_ANIMAL_ORANGUTAN                 "\xF0\x9F\xA6\xA7"  // U+1F9A7

// D_EMOJI_ANIMAL_DOG_FACE
//   constant: U+1F436, dog face, in UTF-8.
#define D_EMOJI_ANIMAL_DOG_FACE                  "\xF0\x9F\x90\xB6"  // U+1F436

// D_EMOJI_ANIMAL_DOG
//   constant: U+1F415, dog, in UTF-8.
#define D_EMOJI_ANIMAL_DOG                       "\xF0\x9F\x90\x95"  // U+1F415

// D_EMOJI_ANIMAL_GUIDE_DOG
//   constant: U+1F9AE, guide dog, in UTF-8.
#define D_EMOJI_ANIMAL_GUIDE_DOG                 "\xF0\x9F\xA6\xAE"  // U+1F9AE

// D_EMOJI_ANIMAL_SERVICE_DOG
//   constant: U+1F415 U+200D U+1F9BA, dog, ZWJ, safety vest, in UTF-8.
#define D_EMOJI_ANIMAL_SERVICE_DOG               "\xF0\x9F\x90\x95\xE2\x80\x8D\xF0\x9F\xA6\xBA"  // U+1F415 U+200D U+1F9BA

// D_EMOJI_ANIMAL_POODLE
//   constant: U+1F429, poodle, in UTF-8.
#define D_EMOJI_ANIMAL_POODLE                    "\xF0\x9F\x90\xA9"  // U+1F429

// D_EMOJI_ANIMAL_WOLF
//   constant: U+1F43A, wolf face, in UTF-8.
#define D_EMOJI_ANIMAL_WOLF                      "\xF0\x9F\x90\xBA"  // U+1F43A

// D_EMOJI_ANIMAL_FOX_FACE
//   constant: U+1F98A, fox face, in UTF-8.
#define D_EMOJI_ANIMAL_FOX_FACE                  "\xF0\x9F\xA6\x8A"  // U+1F98A

// D_EMOJI_ANIMAL_RACCOON
//   constant: U+1F99D, raccoon, in UTF-8.
#define D_EMOJI_ANIMAL_RACCOON                   "\xF0\x9F\xA6\x9D"  // U+1F99D

// D_EMOJI_ANIMAL_CAT_FACE
//   constant: U+1F431, cat face, in UTF-8.
#define D_EMOJI_ANIMAL_CAT_FACE                  "\xF0\x9F\x90\xB1"  // U+1F431

// D_EMOJI_ANIMAL_CAT
//   constant: U+1F408, cat, in UTF-8.
#define D_EMOJI_ANIMAL_CAT                       "\xF0\x9F\x90\x88"  // U+1F408

// D_EMOJI_ANIMAL_BLACK_CAT
//   constant: U+1F408 U+200D U+2B1B, cat, ZWJ, black large square, in UTF-8.
#define D_EMOJI_ANIMAL_BLACK_CAT                 "\xF0\x9F\x90\x88\xE2\x80\x8D\xE2\xAC\x9B"  // U+1F408 U+200D U+2B1B

// D_EMOJI_ANIMAL_LION
//   constant: U+1F981, lion face, in UTF-8.
#define D_EMOJI_ANIMAL_LION                      "\xF0\x9F\xA6\x81"  // U+1F981

// D_EMOJI_ANIMAL_TIGER_FACE
//   constant: U+1F42F, tiger face, in UTF-8.
#define D_EMOJI_ANIMAL_TIGER_FACE                "\xF0\x9F\x90\xAF"  // U+1F42F

// D_EMOJI_ANIMAL_TIGER
//   constant: U+1F405, tiger, in UTF-8.
#define D_EMOJI_ANIMAL_TIGER                     "\xF0\x9F\x90\x85"  // U+1F405

// D_EMOJI_ANIMAL_LEOPARD
//   constant: U+1F406, leopard, in UTF-8.
#define D_EMOJI_ANIMAL_LEOPARD                   "\xF0\x9F\x90\x86"  // U+1F406

// D_EMOJI_ANIMAL_HORSE_FACE
//   constant: U+1F434, horse face, in UTF-8.
#define D_EMOJI_ANIMAL_HORSE_FACE                "\xF0\x9F\x90\xB4"  // U+1F434

// D_EMOJI_ANIMAL_HORSE
//   constant: U+1F40E, horse, in UTF-8.
#define D_EMOJI_ANIMAL_HORSE                     "\xF0\x9F\x90\x8E"  // U+1F40E

// D_EMOJI_ANIMAL_UNICORN
//   constant: U+1F984, unicorn face, in UTF-8.
#define D_EMOJI_ANIMAL_UNICORN                   "\xF0\x9F\xA6\x84"  // U+1F984

// D_EMOJI_ANIMAL_ZEBRA
//   constant: U+1F993, zebra face, in UTF-8.
#define D_EMOJI_ANIMAL_ZEBRA                     "\xF0\x9F\xA6\x93"  // U+1F993

// D_EMOJI_ANIMAL_DEER
//   constant: U+1F98C, deer, in UTF-8.
#define D_EMOJI_ANIMAL_DEER                      "\xF0\x9F\xA6\x8C"  // U+1F98C

// D_EMOJI_ANIMAL_BISON
//   constant: U+1F9AC, bison, in UTF-8.
#define D_EMOJI_ANIMAL_BISON                     "\xF0\x9F\xA6\xAC"  // U+1F9AC

// D_EMOJI_ANIMAL_COW_FACE
//   constant: U+1F42E, cow face, in UTF-8.
#define D_EMOJI_ANIMAL_COW_FACE                  "\xF0\x9F\x90\xAE"  // U+1F42E

// D_EMOJI_ANIMAL_OX
//   constant: U+1F402, ox, in UTF-8.
#define D_EMOJI_ANIMAL_OX                        "\xF0\x9F\x90\x82"  // U+1F402

// D_EMOJI_ANIMAL_WATER_BUFFALO
//   constant: U+1F403, water buffalo, in UTF-8.
#define D_EMOJI_ANIMAL_WATER_BUFFALO             "\xF0\x9F\x90\x83"  // U+1F403

// D_EMOJI_ANIMAL_COW
//   constant: U+1F404, cow, in UTF-8.
#define D_EMOJI_ANIMAL_COW                       "\xF0\x9F\x90\x84"  // U+1F404

// D_EMOJI_ANIMAL_PIG_FACE
//   constant: U+1F437, pig face, in UTF-8.
#define D_EMOJI_ANIMAL_PIG_FACE                  "\xF0\x9F\x90\xB7"  // U+1F437

// D_EMOJI_ANIMAL_PIG
//   constant: U+1F416, pig, in UTF-8.
#define D_EMOJI_ANIMAL_PIG                       "\xF0\x9F\x90\x96"  // U+1F416

// D_EMOJI_ANIMAL_BOAR
//   constant: U+1F417, boar, in UTF-8.
#define D_EMOJI_ANIMAL_BOAR                      "\xF0\x9F\x90\x97"  // U+1F417

// D_EMOJI_ANIMAL_PIG_NOSE
//   constant: U+1F43D, pig nose, in UTF-8.
#define D_EMOJI_ANIMAL_PIG_NOSE                  "\xF0\x9F\x90\xBD"  // U+1F43D

// D_EMOJI_ANIMAL_RAM
//   constant: U+1F40F, ram, in UTF-8.
#define D_EMOJI_ANIMAL_RAM                       "\xF0\x9F\x90\x8F"  // U+1F40F

// D_EMOJI_ANIMAL_EWE
//   constant: U+1F411, sheep, in UTF-8.
#define D_EMOJI_ANIMAL_EWE                       "\xF0\x9F\x90\x91"  // U+1F411

// D_EMOJI_ANIMAL_GOAT
//   constant: U+1F410, goat, in UTF-8.
#define D_EMOJI_ANIMAL_GOAT                      "\xF0\x9F\x90\x90"  // U+1F410

// D_EMOJI_ANIMAL_CAMEL
//   constant: U+1F42A, dromedary camel, in UTF-8.
#define D_EMOJI_ANIMAL_CAMEL                     "\xF0\x9F\x90\xAA"  // U+1F42A

// D_EMOJI_ANIMAL_TWO_HUMP_CAMEL
//   constant: U+1F42B, bactrian camel, in UTF-8.
#define D_EMOJI_ANIMAL_TWO_HUMP_CAMEL            "\xF0\x9F\x90\xAB"  // U+1F42B

// D_EMOJI_ANIMAL_LLAMA
//   constant: U+1F999, llama, in UTF-8.
#define D_EMOJI_ANIMAL_LLAMA                     "\xF0\x9F\xA6\x99"  // U+1F999

// D_EMOJI_ANIMAL_GIRAFFE
//   constant: U+1F992, giraffe face, in UTF-8.
#define D_EMOJI_ANIMAL_GIRAFFE                   "\xF0\x9F\xA6\x92"  // U+1F992

// D_EMOJI_ANIMAL_ELEPHANT
//   constant: U+1F418, elephant, in UTF-8.
#define D_EMOJI_ANIMAL_ELEPHANT                  "\xF0\x9F\x90\x98"  // U+1F418

// D_EMOJI_ANIMAL_MAMMOTH
//   constant: U+1F9A3, mammoth, in UTF-8.
#define D_EMOJI_ANIMAL_MAMMOTH                   "\xF0\x9F\xA6\xA3"  // U+1F9A3

// D_EMOJI_ANIMAL_RHINOCEROS
//   constant: U+1F98F, rhinoceros, in UTF-8.
#define D_EMOJI_ANIMAL_RHINOCEROS                "\xF0\x9F\xA6\x8F"  // U+1F98F

// D_EMOJI_ANIMAL_HIPPOPOTAMUS
//   constant: U+1F99B, hippopotamus, in UTF-8.
#define D_EMOJI_ANIMAL_HIPPOPOTAMUS              "\xF0\x9F\xA6\x9B"  // U+1F99B

// D_EMOJI_ANIMAL_MOUSE_FACE
//   constant: U+1F42D, mouse face, in UTF-8.
#define D_EMOJI_ANIMAL_MOUSE_FACE                "\xF0\x9F\x90\xAD"  // U+1F42D

// D_EMOJI_ANIMAL_MOUSE
//   constant: U+1F401, mouse, in UTF-8.
#define D_EMOJI_ANIMAL_MOUSE                     "\xF0\x9F\x90\x81"  // U+1F401

// D_EMOJI_ANIMAL_RAT
//   constant: U+1F400, rat, in UTF-8.
#define D_EMOJI_ANIMAL_RAT                       "\xF0\x9F\x90\x80"  // U+1F400

// D_EMOJI_ANIMAL_HAMSTER
//   constant: U+1F439, hamster face, in UTF-8.
#define D_EMOJI_ANIMAL_HAMSTER                   "\xF0\x9F\x90\xB9"  // U+1F439

// D_EMOJI_ANIMAL_RABBIT_FACE
//   constant: U+1F430, rabbit face, in UTF-8.
#define D_EMOJI_ANIMAL_RABBIT_FACE               "\xF0\x9F\x90\xB0"  // U+1F430

// D_EMOJI_ANIMAL_RABBIT
//   constant: U+1F407, rabbit, in UTF-8.
#define D_EMOJI_ANIMAL_RABBIT                    "\xF0\x9F\x90\x87"  // U+1F407

// D_EMOJI_ANIMAL_CHIPMUNK
//   constant: U+1F43F, chipmunk, in UTF-8.
#define D_EMOJI_ANIMAL_CHIPMUNK                  "\xF0\x9F\x90\xBF"  // U+1F43F

// D_EMOJI_ANIMAL_BEAVER
//   constant: U+1F9AB, beaver, in UTF-8.
#define D_EMOJI_ANIMAL_BEAVER                    "\xF0\x9F\xA6\xAB"  // U+1F9AB

// D_EMOJI_ANIMAL_HEDGEHOG
//   constant: U+1F994, hedgehog, in UTF-8.
#define D_EMOJI_ANIMAL_HEDGEHOG                  "\xF0\x9F\xA6\x94"  // U+1F994

// D_EMOJI_ANIMAL_BAT
//   constant: U+1F987, bat, in UTF-8.
#define D_EMOJI_ANIMAL_BAT                       "\xF0\x9F\xA6\x87"  // U+1F987

// D_EMOJI_ANIMAL_BEAR
//   constant: U+1F43B, bear face, in UTF-8.
#define D_EMOJI_ANIMAL_BEAR                      "\xF0\x9F\x90\xBB"  // U+1F43B

// D_EMOJI_ANIMAL_POLAR_BEAR
//   constant: U+1F43B U+200D U+2744 U+FE0F, bear face, ZWJ, snowflake, VS16, in
// UTF-8.
#define D_EMOJI_ANIMAL_POLAR_BEAR                "\xF0\x9F\x90\xBB\xE2\x80\x8D\xE2\x9D\x84\xEF\xB8\x8F"  // U+1F43B U+200D U+2744 U+FE0F

// D_EMOJI_ANIMAL_KOALA
//   constant: U+1F428, koala, in UTF-8.
#define D_EMOJI_ANIMAL_KOALA                     "\xF0\x9F\x90\xA8"  // U+1F428

// D_EMOJI_ANIMAL_PANDA
//   constant: U+1F43C, panda face, in UTF-8.
#define D_EMOJI_ANIMAL_PANDA                     "\xF0\x9F\x90\xBC"  // U+1F43C

// D_EMOJI_ANIMAL_SLOTH
//   constant: U+1F9A5, sloth, in UTF-8.
#define D_EMOJI_ANIMAL_SLOTH                     "\xF0\x9F\xA6\xA5"  // U+1F9A5

// D_EMOJI_ANIMAL_OTTER
//   constant: U+1F9A6, otter, in UTF-8.
#define D_EMOJI_ANIMAL_OTTER                     "\xF0\x9F\xA6\xA6"  // U+1F9A6

// D_EMOJI_ANIMAL_SKUNK
//   constant: U+1F9A8, skunk, in UTF-8.
#define D_EMOJI_ANIMAL_SKUNK                     "\xF0\x9F\xA6\xA8"  // U+1F9A8

// D_EMOJI_ANIMAL_KANGAROO
//   constant: U+1F998, kangaroo, in UTF-8.
#define D_EMOJI_ANIMAL_KANGAROO                  "\xF0\x9F\xA6\x98"  // U+1F998

// D_EMOJI_ANIMAL_BADGER
//   constant: U+1F9A1, badger, in UTF-8.
#define D_EMOJI_ANIMAL_BADGER                    "\xF0\x9F\xA6\xA1"  // U+1F9A1
// mammals (primates)

// D_EMOJI_MONKEY_SEE_NO_EVIL
//   constant: U+1F648, see-no-evil monkey, in UTF-8.
#define D_EMOJI_MONKEY_SEE_NO_EVIL               "\xF0\x9F\x99\x88"  // U+1F648

// D_EMOJI_MONKEY_HEAR_NO_EVIL
//   constant: U+1F649, hear-no-evil monkey, in UTF-8.
#define D_EMOJI_MONKEY_HEAR_NO_EVIL              "\xF0\x9F\x99\x89"  // U+1F649

// D_EMOJI_MONKEY_SPEAK_NO_EVIL
//   constant: U+1F64A, speak-no-evil monkey, in UTF-8.
#define D_EMOJI_MONKEY_SPEAK_NO_EVIL             "\xF0\x9F\x99\x8A"  // U+1F64A
// aquatic animals

// D_EMOJI_ANIMAL_WHALE
//   constant: U+1F433, spouting whale, in UTF-8.
#define D_EMOJI_ANIMAL_WHALE                     "\xF0\x9F\x90\xB3"  // U+1F433

// D_EMOJI_ANIMAL_SPERM_WHALE
//   constant: U+1F40B, whale, in UTF-8.
#define D_EMOJI_ANIMAL_SPERM_WHALE               "\xF0\x9F\x90\x8B"  // U+1F40B

// D_EMOJI_ANIMAL_DOLPHIN
//   constant: U+1F42C, dolphin, in UTF-8.
#define D_EMOJI_ANIMAL_DOLPHIN                   "\xF0\x9F\x90\xAC"  // U+1F42C

// D_EMOJI_ANIMAL_ORCA
//   constant: U+1FACD, orca, in UTF-8 (Unicode 17.0).
#define D_EMOJI_ANIMAL_ORCA                      "\xF0\x9F\xAB\x8D"  // U+1FACD

// D_EMOJI_ANIMAL_SEAL
//   constant: U+1F9AD, seal, in UTF-8.
#define D_EMOJI_ANIMAL_SEAL                      "\xF0\x9F\xA6\xAD"  // U+1F9AD

// D_EMOJI_ANIMAL_FISH
//   constant: U+1F41F, fish, in UTF-8.
#define D_EMOJI_ANIMAL_FISH                      "\xF0\x9F\x90\x9F"  // U+1F41F

// D_EMOJI_ANIMAL_TROPICAL_FISH
//   constant: U+1F420, tropical fish, in UTF-8.
#define D_EMOJI_ANIMAL_TROPICAL_FISH             "\xF0\x9F\x90\xA0"  // U+1F420

// D_EMOJI_ANIMAL_BLOWFISH
//   constant: U+1F421, blowfish, in UTF-8.
#define D_EMOJI_ANIMAL_BLOWFISH                  "\xF0\x9F\x90\xA1"  // U+1F421

// D_EMOJI_ANIMAL_SHARK
//   constant: U+1F988, shark, in UTF-8.
#define D_EMOJI_ANIMAL_SHARK                     "\xF0\x9F\xA6\x88"  // U+1F988

// D_EMOJI_ANIMAL_OCTOPUS
//   constant: U+1F419, octopus, in UTF-8.
#define D_EMOJI_ANIMAL_OCTOPUS                   "\xF0\x9F\x90\x99"  // U+1F419

// D_EMOJI_ANIMAL_SPIRAL_SHELL
//   constant: U+1F41A, spiral shell, in UTF-8.
#define D_EMOJI_ANIMAL_SPIRAL_SHELL              "\xF0\x9F\x90\x9A"  // U+1F41A

// D_EMOJI_ANIMAL_SNAIL
//   constant: U+1F40C, snail, in UTF-8.
#define D_EMOJI_ANIMAL_SNAIL                     "\xF0\x9F\x90\x8C"  // U+1F40C

// D_EMOJI_ANIMAL_BUTTERFLY
//   constant: U+1F98B, butterfly, in UTF-8.
#define D_EMOJI_ANIMAL_BUTTERFLY                 "\xF0\x9F\xA6\x8B"  // U+1F98B

// D_EMOJI_ANIMAL_BUG
//   constant: U+1F41B, bug, in UTF-8.
#define D_EMOJI_ANIMAL_BUG                       "\xF0\x9F\x90\x9B"  // U+1F41B

// D_EMOJI_ANIMAL_ANT
//   constant: U+1F41C, ant, in UTF-8.
#define D_EMOJI_ANIMAL_ANT                       "\xF0\x9F\x90\x9C"  // U+1F41C

// D_EMOJI_ANIMAL_HONEYBEE
//   constant: U+1F41D, honeybee, in UTF-8.
#define D_EMOJI_ANIMAL_HONEYBEE                  "\xF0\x9F\x90\x9D"  // U+1F41D

// D_EMOJI_ANIMAL_BEETLE
//   constant: U+1F41E, lady beetle, in UTF-8.
#define D_EMOJI_ANIMAL_BEETLE                    "\xF0\x9F\x90\x9E"  // U+1F41E

// D_EMOJI_ANIMAL_CRICKET
//   constant: U+1F997, cricket, in UTF-8.
#define D_EMOJI_ANIMAL_CRICKET                   "\xF0\x9F\xA6\x97"  // U+1F997

// D_EMOJI_ANIMAL_COCKROACH
//   constant: U+1FAB3, cockroach, in UTF-8.
#define D_EMOJI_ANIMAL_COCKROACH                 "\xF0\x9F\xAA\xB3"  // U+1FAB3

// D_EMOJI_ANIMAL_SPIDER
//   constant: U+1F577, spider, in UTF-8.
#define D_EMOJI_ANIMAL_SPIDER                    "\xF0\x9F\x95\xB7"  // U+1F577

// D_EMOJI_ANIMAL_SPIDER_WEB
//   constant: U+1F578, spider web, in UTF-8.
#define D_EMOJI_ANIMAL_SPIDER_WEB                "\xF0\x9F\x95\xB8"  // U+1F578

// D_EMOJI_ANIMAL_SCORPION
//   constant: U+1F982, scorpion, in UTF-8.
#define D_EMOJI_ANIMAL_SCORPION                  "\xF0\x9F\xA6\x82"  // U+1F982

// D_EMOJI_ANIMAL_MOSQUITO
//   constant: U+1F99F, mosquito, in UTF-8.
#define D_EMOJI_ANIMAL_MOSQUITO                  "\xF0\x9F\xA6\x9F"  // U+1F99F

// D_EMOJI_ANIMAL_FLY
//   constant: U+1FAB0, fly, in UTF-8.
#define D_EMOJI_ANIMAL_FLY                       "\xF0\x9F\xAA\xB0"  // U+1FAB0

// D_EMOJI_ANIMAL_WORM
//   constant: U+1FAB1, worm, in UTF-8.
#define D_EMOJI_ANIMAL_WORM                      "\xF0\x9F\xAA\xB1"  // U+1FAB1

// D_EMOJI_ANIMAL_MICROBE
//   constant: U+1F9A0, microbe, in UTF-8.
#define D_EMOJI_ANIMAL_MICROBE                   "\xF0\x9F\xA6\xA0"  // U+1F9A0
// marine life

// D_EMOJI_ANIMAL_SHRIMP
//   constant: U+1F990, shrimp, in UTF-8.
#define D_EMOJI_ANIMAL_SHRIMP                    "\xF0\x9F\xA6\x90"  // U+1F990

// D_EMOJI_ANIMAL_SQUID
//   constant: U+1F991, squid, in UTF-8.
#define D_EMOJI_ANIMAL_SQUID                     "\xF0\x9F\xA6\x91"  // U+1F991

// D_EMOJI_ANIMAL_OYSTER
//   constant: U+1F9AA, oyster, in UTF-8.
#define D_EMOJI_ANIMAL_OYSTER                    "\xF0\x9F\xA6\xAA"  // U+1F9AA

// D_EMOJI_ANIMAL_CRAB
//   constant: U+1F980, crab, in UTF-8.
#define D_EMOJI_ANIMAL_CRAB                      "\xF0\x9F\xA6\x80"  // U+1F980

// D_EMOJI_ANIMAL_LOBSTER
//   constant: U+1F99E, lobster, in UTF-8.
#define D_EMOJI_ANIMAL_LOBSTER                   "\xF0\x9F\xA6\x9E"  // U+1F99E

// D_EMOJI_ANIMAL_JELLYFISH
//   constant: U+1FABC, jellyfish, in UTF-8.
#define D_EMOJI_ANIMAL_JELLYFISH                 "\xF0\x9F\xAA\xBC"  // U+1FABC
// birds

// D_EMOJI_ANIMAL_BIRD
//   constant: U+1F426, bird, in UTF-8.
#define D_EMOJI_ANIMAL_BIRD                      "\xF0\x9F\x90\xA6"  // U+1F426

// D_EMOJI_ANIMAL_BLACK_BIRD
//   constant: U+1F426 U+200D U+2B1B, bird, ZWJ, black large square, in UTF-8.
#define D_EMOJI_ANIMAL_BLACK_BIRD                "\xF0\x9F\x90\xA6\xE2\x80\x8D\xE2\xAC\x9B"  // U+1F426 U+200D U+2B1B

// D_EMOJI_ANIMAL_PENGUIN
//   constant: U+1F427, penguin, in UTF-8.
#define D_EMOJI_ANIMAL_PENGUIN                   "\xF0\x9F\x90\xA7"  // U+1F427

// D_EMOJI_ANIMAL_DOVE
//   constant: U+1F54A, dove of peace, in UTF-8.
#define D_EMOJI_ANIMAL_DOVE                      "\xF0\x9F\x95\x8A"  // U+1F54A

// D_EMOJI_ANIMAL_EAGLE
//   constant: U+1F985, eagle, in UTF-8.
#define D_EMOJI_ANIMAL_EAGLE                     "\xF0\x9F\xA6\x85"  // U+1F985

// D_EMOJI_ANIMAL_DUCK
//   constant: U+1F986, duck, in UTF-8.
#define D_EMOJI_ANIMAL_DUCK                      "\xF0\x9F\xA6\x86"  // U+1F986

// D_EMOJI_ANIMAL_SWAN
//   constant: U+1F9A2, swan, in UTF-8.
#define D_EMOJI_ANIMAL_SWAN                      "\xF0\x9F\xA6\xA2"  // U+1F9A2

// D_EMOJI_ANIMAL_OWL
//   constant: U+1F989, owl, in UTF-8.
#define D_EMOJI_ANIMAL_OWL                       "\xF0\x9F\xA6\x89"  // U+1F989

// D_EMOJI_ANIMAL_DODO
//   constant: U+1F9A4, dodo, in UTF-8.
#define D_EMOJI_ANIMAL_DODO                      "\xF0\x9F\xA6\xA4"  // U+1F9A4

// D_EMOJI_ANIMAL_FEATHER
//   constant: U+1FAB6, feather, in UTF-8.
#define D_EMOJI_ANIMAL_FEATHER                   "\xF0\x9F\xAA\xB6"  // U+1FAB6

// D_EMOJI_ANIMAL_FLAMINGO
//   constant: U+1F9A9, flamingo, in UTF-8.
#define D_EMOJI_ANIMAL_FLAMINGO                  "\xF0\x9F\xA6\xA9"  // U+1F9A9

// D_EMOJI_ANIMAL_PEACOCK
//   constant: U+1F99A, peacock, in UTF-8.
#define D_EMOJI_ANIMAL_PEACOCK                   "\xF0\x9F\xA6\x9A"  // U+1F99A

// D_EMOJI_ANIMAL_PARROT
//   constant: U+1F99C, parrot, in UTF-8.
#define D_EMOJI_ANIMAL_PARROT                    "\xF0\x9F\xA6\x9C"  // U+1F99C

// D_EMOJI_ANIMAL_TURKEY
//   constant: U+1F983, turkey, in UTF-8.
#define D_EMOJI_ANIMAL_TURKEY                    "\xF0\x9F\xA6\x83"  // U+1F983

// D_EMOJI_ANIMAL_CHICKEN
//   constant: U+1F414, chicken, in UTF-8.
#define D_EMOJI_ANIMAL_CHICKEN                   "\xF0\x9F\x90\x94"  // U+1F414

// D_EMOJI_ANIMAL_ROOSTER
//   constant: U+1F413, rooster, in UTF-8.
#define D_EMOJI_ANIMAL_ROOSTER                   "\xF0\x9F\x90\x93"  // U+1F413

// D_EMOJI_ANIMAL_HATCHING_CHICK
//   constant: U+1F423, hatching chick, in UTF-8.
#define D_EMOJI_ANIMAL_HATCHING_CHICK            "\xF0\x9F\x90\xA3"  // U+1F423

// D_EMOJI_ANIMAL_BABY_CHICK
//   constant: U+1F424, baby chick, in UTF-8.
#define D_EMOJI_ANIMAL_BABY_CHICK                "\xF0\x9F\x90\xA4"  // U+1F424

// D_EMOJI_ANIMAL_FRONT_FACING_CHICK
//   constant: U+1F425, front-facing baby chick, in UTF-8.
#define D_EMOJI_ANIMAL_FRONT_FACING_CHICK        "\xF0\x9F\x90\xA5"  // U+1F425
// reptiles/amphibians

// D_EMOJI_ANIMAL_TURTLE
//   constant: U+1F422, turtle, in UTF-8.
#define D_EMOJI_ANIMAL_TURTLE                    "\xF0\x9F\x90\xA2"  // U+1F422

// D_EMOJI_ANIMAL_LIZARD
//   constant: U+1F98E, lizard, in UTF-8.
#define D_EMOJI_ANIMAL_LIZARD                    "\xF0\x9F\xA6\x8E"  // U+1F98E

// D_EMOJI_ANIMAL_SNAKE
//   constant: U+1F40D, snake, in UTF-8.
#define D_EMOJI_ANIMAL_SNAKE                     "\xF0\x9F\x90\x8D"  // U+1F40D

// D_EMOJI_ANIMAL_DRAGON_FACE
//   constant: U+1F432, dragon face, in UTF-8.
#define D_EMOJI_ANIMAL_DRAGON_FACE               "\xF0\x9F\x90\xB2"  // U+1F432

// D_EMOJI_ANIMAL_DRAGON
//   constant: U+1F409, dragon, in UTF-8.
#define D_EMOJI_ANIMAL_DRAGON                    "\xF0\x9F\x90\x89"  // U+1F409

// D_EMOJI_ANIMAL_SAUROPOD
//   constant: U+1F995, sauropod, in UTF-8.
#define D_EMOJI_ANIMAL_SAUROPOD                  "\xF0\x9F\xA6\x95"  // U+1F995

// D_EMOJI_ANIMAL_T_REX
//   constant: U+1F996, t-rex, in UTF-8.
#define D_EMOJI_ANIMAL_T_REX                     "\xF0\x9F\xA6\x96"  // U+1F996

// D_EMOJI_ANIMAL_FROG
//   constant: U+1F438, frog face, in UTF-8.
#define D_EMOJI_ANIMAL_FROG                      "\xF0\x9F\x90\xB8"  // U+1F438

// D_EMOJI_ANIMAL_CROCODILE
//   constant: U+1F40A, crocodile, in UTF-8.
#define D_EMOJI_ANIMAL_CROCODILE                 "\xF0\x9F\x90\x8A"  // U+1F40A
// mythical/extinct

// D_EMOJI_ANIMAL_DRAGON_MYTHICAL
//   constant: U+1F409, dragon (same as dragon, but in mythical context), in
// UTF-8.
#define D_EMOJI_ANIMAL_DRAGON_MYTHICAL           "\xF0\x9F\x90\x89"  // U+1F409 (same as dragon, but in mythical context)
// paw prints

// D_EMOJI_ANIMAL_PAW_PRINTS
//   constant: U+1F43E, paw prints, in UTF-8.
#define D_EMOJI_ANIMAL_PAW_PRINTS                "\xF0\x9F\x90\xBE"  // U+1F43E


//==============================================================================
// 4.  NATURE
//==============================================================================

// weather/sky

// D_EMOJI_NATURE_SUN
//   constant: U+2600, black sun with rays, in UTF-8.
#define D_EMOJI_NATURE_SUN                       "\xE2\x98\x80"      // U+2600

// D_EMOJI_NATURE_CLOUD
//   constant: U+2601, cloud, in UTF-8.
#define D_EMOJI_NATURE_CLOUD                     "\xE2\x98\x81"      // U+2601

// D_EMOJI_NATURE_UMBRELLA
//   constant: U+2602, umbrella, in UTF-8.
#define D_EMOJI_NATURE_UMBRELLA                  "\xE2\x98\x82"      // U+2602

// D_EMOJI_NATURE_SNOWMAN
//   constant: U+2603, snowman, in UTF-8.
#define D_EMOJI_NATURE_SNOWMAN                   "\xE2\x98\x83"      // U+2603

// D_EMOJI_NATURE_COMET
//   constant: U+2604, comet, in UTF-8.
#define D_EMOJI_NATURE_COMET                     "\xE2\x98\x84"      // U+2604

// D_EMOJI_NATURE_UMBRELLA_RAIN
//   constant: U+2614, umbrella with rain drops, in UTF-8.
#define D_EMOJI_NATURE_UMBRELLA_RAIN             "\xE2\x98\x94"      // U+2614

// D_EMOJI_NATURE_HIGH_VOLTAGE
//   constant: U+26A1, high voltage sign, in UTF-8.
#define D_EMOJI_NATURE_HIGH_VOLTAGE              "\xE2\x9A\xA1"      // U+26A1

// D_EMOJI_NATURE_SNOWFLAKE
//   constant: U+2744, snowflake, in UTF-8.
#define D_EMOJI_NATURE_SNOWFLAKE                 "\xE2\x9D\x84"      // U+2744

// D_EMOJI_NATURE_SNOWMAN_NO_SNOW
//   constant: U+26C4, snowman without snow, in UTF-8.
#define D_EMOJI_NATURE_SNOWMAN_NO_SNOW           "\xE2\x9B\x84"      // U+26C4

// D_EMOJI_NATURE_SUN_BEHIND_CLOUD
//   constant: U+26C5, sun behind cloud, in UTF-8.
#define D_EMOJI_NATURE_SUN_BEHIND_CLOUD          "\xE2\x9B\x85"      // U+26C5

// D_EMOJI_NATURE_THUNDER_CLOUD_RAIN
//   constant: U+26C8, thunder cloud and rain, in UTF-8.
#define D_EMOJI_NATURE_THUNDER_CLOUD_RAIN        "\xE2\x9B\x88"      // U+26C8

// D_EMOJI_NATURE_SUN_WITH_FACE
//   constant: U+1F31E, sun with face, in UTF-8.
#define D_EMOJI_NATURE_SUN_WITH_FACE             "\xF0\x9F\x8C\x9E"  // U+1F31E

// D_EMOJI_NATURE_CRESCENT_MOON
//   constant: U+1F319, crescent moon, in UTF-8.
#define D_EMOJI_NATURE_CRESCENT_MOON             "\xF0\x9F\x8C\x99"  // U+1F319

// D_EMOJI_NATURE_FIRST_QUARTER_MOON
//   constant: U+1F31B, first quarter moon with face, in UTF-8.
#define D_EMOJI_NATURE_FIRST_QUARTER_MOON        "\xF0\x9F\x8C\x9B"  // U+1F31B

// D_EMOJI_NATURE_LAST_QUARTER_MOON
//   constant: U+1F31C, last quarter moon with face, in UTF-8.
#define D_EMOJI_NATURE_LAST_QUARTER_MOON         "\xF0\x9F\x8C\x9C"  // U+1F31C

// D_EMOJI_NATURE_NEW_MOON_FACE
//   constant: U+1F31A, new moon with face, in UTF-8.
#define D_EMOJI_NATURE_NEW_MOON_FACE             "\xF0\x9F\x8C\x9A"  // U+1F31A

// D_EMOJI_NATURE_FULL_MOON
//   constant: U+1F315, full moon symbol, in UTF-8.
#define D_EMOJI_NATURE_FULL_MOON                 "\xF0\x9F\x8C\x95"  // U+1F315

// D_EMOJI_NATURE_WANING_GIBBOUS_MOON
//   constant: U+1F316, waning gibbous moon symbol, in UTF-8.
#define D_EMOJI_NATURE_WANING_GIBBOUS_MOON       "\xF0\x9F\x8C\x96"  // U+1F316

// D_EMOJI_NATURE_LAST_QUARTER_MOON2
//   constant: U+1F317, last quarter moon symbol, in UTF-8.
#define D_EMOJI_NATURE_LAST_QUARTER_MOON2        "\xF0\x9F\x8C\x97"  // U+1F317

// D_EMOJI_NATURE_WANING_CRESCENT_MOON
//   constant: U+1F318, waning crescent moon symbol, in UTF-8.
#define D_EMOJI_NATURE_WANING_CRESCENT_MOON      "\xF0\x9F\x8C\x98"  // U+1F318

// D_EMOJI_NATURE_NEW_MOON
//   constant: U+1F311, new moon symbol, in UTF-8.
#define D_EMOJI_NATURE_NEW_MOON                  "\xF0\x9F\x8C\x91"  // U+1F311

// D_EMOJI_NATURE_WAXING_CRESCENT_MOON
//   constant: U+1F312, waxing crescent moon symbol, in UTF-8.
#define D_EMOJI_NATURE_WAXING_CRESCENT_MOON      "\xF0\x9F\x8C\x92"  // U+1F312

// D_EMOJI_NATURE_FIRST_QUARTER_MOON2
//   constant: U+1F313, first quarter moon symbol, in UTF-8.
#define D_EMOJI_NATURE_FIRST_QUARTER_MOON2       "\xF0\x9F\x8C\x93"  // U+1F313

// D_EMOJI_NATURE_WAXING_GIBBOUS_MOON
//   constant: U+1F314, waxing gibbous moon symbol, in UTF-8.
#define D_EMOJI_NATURE_WAXING_GIBBOUS_MOON       "\xF0\x9F\x8C\x94"  // U+1F314

// D_EMOJI_NATURE_STAR
//   constant: U+2B50, white medium star, in UTF-8.
#define D_EMOJI_NATURE_STAR                      "\xE2\xAD\x90"      // U+2B50

// D_EMOJI_NATURE_GLOWING_STAR
//   constant: U+1F31F, glowing star, in UTF-8.
#define D_EMOJI_NATURE_GLOWING_STAR              "\xF0\x9F\x8C\x9F"  // U+1F31F

// D_EMOJI_NATURE_DIZZY
//   constant: U+1F4AB, dizzy symbol, in UTF-8.
#define D_EMOJI_NATURE_DIZZY                     "\xF0\x9F\x92\xAB"  // U+1F4AB

// D_EMOJI_NATURE_SPARKLES
//   constant: U+2728, sparkles, in UTF-8.
#define D_EMOJI_NATURE_SPARKLES                  "\xE2\x9C\xA8"      // U+2728

// D_EMOJI_NATURE_SHOOTING_STAR
//   constant: U+1F320, shooting star, in UTF-8.
#define D_EMOJI_NATURE_SHOOTING_STAR             "\xF0\x9F\x8C\xA0"  // U+1F320

// D_EMOJI_NATURE_MILKY_WAY
//   constant: U+1F30C, milky way, in UTF-8.
#define D_EMOJI_NATURE_MILKY_WAY                 "\xF0\x9F\x8C\x8C"  // U+1F30C

// D_EMOJI_NATURE_PARTLY_SUNNY
//   constant: U+1F324, white sun with small cloud, in UTF-8.
#define D_EMOJI_NATURE_PARTLY_SUNNY              "\xF0\x9F\x8C\xA4"  // U+1F324

// D_EMOJI_NATURE_SUN_SMALL_CLOUD
//   constant: U+1F325, white sun behind cloud, in UTF-8.
#define D_EMOJI_NATURE_SUN_SMALL_CLOUD           "\xF0\x9F\x8C\xA5"  // U+1F325

// D_EMOJI_NATURE_SUN_BEHIND_RAIN_CLOUD
//   constant: U+1F326, white sun behind cloud with rain, in UTF-8.
#define D_EMOJI_NATURE_SUN_BEHIND_RAIN_CLOUD     "\xF0\x9F\x8C\xA6"  // U+1F326

// D_EMOJI_NATURE_CLOUD_WITH_RAIN
//   constant: U+1F327, cloud with rain, in UTF-8.
#define D_EMOJI_NATURE_CLOUD_WITH_RAIN           "\xF0\x9F\x8C\xA7"  // U+1F327

// D_EMOJI_NATURE_CLOUD_WITH_SNOW
//   constant: U+1F328, cloud with snow, in UTF-8.
#define D_EMOJI_NATURE_CLOUD_WITH_SNOW           "\xF0\x9F\x8C\xA8"  // U+1F328

// D_EMOJI_NATURE_CLOUD_WITH_LIGHTNING
//   constant: U+1F329, cloud with lightning, in UTF-8.
#define D_EMOJI_NATURE_CLOUD_WITH_LIGHTNING      "\xF0\x9F\x8C\xA9"  // U+1F329

// D_EMOJI_NATURE_TORNADO
//   constant: U+1F32A, cloud with tornado, in UTF-8.
#define D_EMOJI_NATURE_TORNADO                   "\xF0\x9F\x8C\xAA"  // U+1F32A

// D_EMOJI_NATURE_FOG
//   constant: U+1F32B, fog, in UTF-8.
#define D_EMOJI_NATURE_FOG                       "\xF0\x9F\x8C\xAB"  // U+1F32B

// D_EMOJI_NATURE_WIND_FACE
//   constant: U+1F32C, wind blowing face, in UTF-8.
#define D_EMOJI_NATURE_WIND_FACE                 "\xF0\x9F\x8C\xAC"  // U+1F32C

// D_EMOJI_NATURE_CYCLONE
//   constant: U+1F300, cyclone, in UTF-8.
#define D_EMOJI_NATURE_CYCLONE                   "\xF0\x9F\x8C\x80"  // U+1F300

// D_EMOJI_NATURE_RAINBOW
//   constant: U+1F308, rainbow, in UTF-8.
#define D_EMOJI_NATURE_RAINBOW                   "\xF0\x9F\x8C\x88"  // U+1F308

// D_EMOJI_NATURE_CLOSED_UMBRELLA
//   constant: U+1F302, closed umbrella, in UTF-8.
#define D_EMOJI_NATURE_CLOSED_UMBRELLA           "\xF0\x9F\x8C\x82"  // U+1F302

// D_EMOJI_NATURE_DROPLET
//   constant: U+1F4A7, droplet, in UTF-8.
#define D_EMOJI_NATURE_DROPLET                   "\xF0\x9F\x92\xA7"  // U+1F4A7

// D_EMOJI_NATURE_SWEAT_DROPS
//   constant: U+1F4A6, splashing sweat symbol, in UTF-8.
#define D_EMOJI_NATURE_SWEAT_DROPS               "\xF0\x9F\x92\xA6"  // U+1F4A6
// fire/energy

// D_EMOJI_NATURE_FIRE
//   constant: U+1F525, fire, in UTF-8.
#define D_EMOJI_NATURE_FIRE                      "\xF0\x9F\x94\xA5"  // U+1F525

// D_EMOJI_NATURE_COLLISION
//   constant: U+1F4A5, collision symbol, in UTF-8.
#define D_EMOJI_NATURE_COLLISION                 "\xF0\x9F\x92\xA5"  // U+1F4A5

// D_EMOJI_NATURE_LANDSLIDE
//   constant: U+1F6D8, landslide, in UTF-8 (Unicode 17.0).
#define D_EMOJI_NATURE_LANDSLIDE                 "\xF0\x9F\x9B\x98"  // U+1F6D8
// plants/trees

// D_EMOJI_NATURE_EVERGREEN_TREE
//   constant: U+1F332, evergreen tree, in UTF-8.
#define D_EMOJI_NATURE_EVERGREEN_TREE            "\xF0\x9F\x8C\xB2"  // U+1F332

// D_EMOJI_NATURE_DECIDUOUS_TREE
//   constant: U+1F333, deciduous tree, in UTF-8.
#define D_EMOJI_NATURE_DECIDUOUS_TREE            "\xF0\x9F\x8C\xB3"  // U+1F333

// D_EMOJI_NATURE_PALM_TREE
//   constant: U+1F334, palm tree, in UTF-8.
#define D_EMOJI_NATURE_PALM_TREE                 "\xF0\x9F\x8C\xB4"  // U+1F334

// D_EMOJI_NATURE_CACTUS
//   constant: U+1F335, cactus, in UTF-8.
#define D_EMOJI_NATURE_CACTUS                    "\xF0\x9F\x8C\xB5"  // U+1F335

// D_EMOJI_NATURE_HERB
//   constant: U+1F33F, herb, in UTF-8.
#define D_EMOJI_NATURE_HERB                      "\xF0\x9F\x8C\xBF"  // U+1F33F

// D_EMOJI_NATURE_SHAMROCK
//   constant: U+2618, shamrock, in UTF-8.
#define D_EMOJI_NATURE_SHAMROCK                  "\xE2\x98\x98"      // U+2618

// D_EMOJI_NATURE_FOUR_LEAF_CLOVER
//   constant: U+1F340, four leaf clover, in UTF-8.
#define D_EMOJI_NATURE_FOUR_LEAF_CLOVER          "\xF0\x9F\x8D\x80"  // U+1F340

// D_EMOJI_NATURE_MAPLE_LEAF
//   constant: U+1F341, maple leaf, in UTF-8.
#define D_EMOJI_NATURE_MAPLE_LEAF                "\xF0\x9F\x8D\x81"  // U+1F341

// D_EMOJI_NATURE_FALLEN_LEAVES
//   constant: U+1F342, fallen leaf, in UTF-8.
#define D_EMOJI_NATURE_FALLEN_LEAVES             "\xF0\x9F\x8D\x82"  // U+1F342

// D_EMOJI_NATURE_LEAF_FLUTTERING
//   constant: U+1F343, leaf fluttering in wind, in UTF-8.
#define D_EMOJI_NATURE_LEAF_FLUTTERING           "\xF0\x9F\x8D\x83"  // U+1F343

// D_EMOJI_NATURE_MUSHROOM
//   constant: U+1F344, mushroom, in UTF-8.
#define D_EMOJI_NATURE_MUSHROOM                  "\xF0\x9F\x8D\x84"  // U+1F344

// D_EMOJI_NATURE_EAR_OF_RICE
//   constant: U+1F33E, ear of rice, in UTF-8.
#define D_EMOJI_NATURE_EAR_OF_RICE               "\xF0\x9F\x8C\xBE"  // U+1F33E

// D_EMOJI_NATURE_SHEAF_OF_RICE
//   constant: U+1F33E, ear of rice, in UTF-8.
#define D_EMOJI_NATURE_SHEAF_OF_RICE             "\xF0\x9F\x8C\xBE"  // U+1F33E
// flowers

// D_EMOJI_NATURE_CHERRY_BLOSSOM
//   constant: U+1F338, cherry blossom, in UTF-8.
#define D_EMOJI_NATURE_CHERRY_BLOSSOM            "\xF0\x9F\x8C\xB8"  // U+1F338

// D_EMOJI_NATURE_ROSE
//   constant: U+1F339, rose, in UTF-8.
#define D_EMOJI_NATURE_ROSE                      "\xF0\x9F\x8C\xB9"  // U+1F339

// D_EMOJI_NATURE_HIBISCUS
//   constant: U+1F33A, hibiscus, in UTF-8.
#define D_EMOJI_NATURE_HIBISCUS                  "\xF0\x9F\x8C\xBA"  // U+1F33A

// D_EMOJI_NATURE_SUNFLOWER
//   constant: U+1F33B, sunflower, in UTF-8.
#define D_EMOJI_NATURE_SUNFLOWER                 "\xF0\x9F\x8C\xBB"  // U+1F33B

// D_EMOJI_NATURE_BLOSSOM
//   constant: U+1F33C, blossom, in UTF-8.
#define D_EMOJI_NATURE_BLOSSOM                   "\xF0\x9F\x8C\xBC"  // U+1F33C

// D_EMOJI_NATURE_TULIP
//   constant: U+1F337, tulip, in UTF-8.
#define D_EMOJI_NATURE_TULIP                     "\xF0\x9F\x8C\xB7"  // U+1F337

// D_EMOJI_NATURE_BOUQUET
//   constant: U+1F490, bouquet, in UTF-8.
#define D_EMOJI_NATURE_BOUQUET                   "\xF0\x9F\x92\x90"  // U+1F490

// D_EMOJI_NATURE_WILTED_FLOWER
//   constant: U+1F940, wilted flower, in UTF-8.
#define D_EMOJI_NATURE_WILTED_FLOWER             "\xF0\x9F\xA5\x80"  // U+1F940

// D_EMOJI_NATURE_WHITE_FLOWER
//   constant: U+1F4AE, white flower, in UTF-8.
#define D_EMOJI_NATURE_WHITE_FLOWER              "\xF0\x9F\x92\xAE"  // U+1F4AE

// D_EMOJI_NATURE_LOTUS_FLOWER
//   constant: U+1FAB7, lotus, in UTF-8.
#define D_EMOJI_NATURE_LOTUS_FLOWER              "\xF0\x9F\xAA\xB7"  // U+1FAB7
// landscapes

// D_EMOJI_NATURE_MOUNTAIN
//   constant: U+26F0, mountain, in UTF-8.
#define D_EMOJI_NATURE_MOUNTAIN                  "\xE2\x9B\xB0"      // U+26F0

// D_EMOJI_NATURE_SNOW_CAPPED_MOUNTAIN
//   constant: U+1F3D4, snow capped mountain, in UTF-8.
#define D_EMOJI_NATURE_SNOW_CAPPED_MOUNTAIN      "\xF0\x9F\x8F\x94"  // U+1F3D4

// D_EMOJI_NATURE_VOLCANO
//   constant: U+1F30B, volcano, in UTF-8.
#define D_EMOJI_NATURE_VOLCANO                   "\xF0\x9F\x8C\x8B"  // U+1F30B

// D_EMOJI_NATURE_MOUNT_FUJI
//   constant: U+1F5FB, mount fuji, in UTF-8.
#define D_EMOJI_NATURE_MOUNT_FUJI                "\xF0\x9F\x97\xBB"  // U+1F5FB

// D_EMOJI_NATURE_CAMPING
//   constant: U+1F3D5, camping, in UTF-8.
#define D_EMOJI_NATURE_CAMPING                   "\xF0\x9F\x8F\x95"  // U+1F3D5

// D_EMOJI_NATURE_BEACH_UMBRELLA
//   constant: U+1F3D6, beach with umbrella, in UTF-8.
#define D_EMOJI_NATURE_BEACH_UMBRELLA            "\xF0\x9F\x8F\x96"  // U+1F3D6

// D_EMOJI_NATURE_DESERT
//   constant: U+1F3DC, desert, in UTF-8.
#define D_EMOJI_NATURE_DESERT                    "\xF0\x9F\x8F\x9C"  // U+1F3DC

// D_EMOJI_NATURE_DESERT_ISLAND
//   constant: U+1F3DD, desert island, in UTF-8.
#define D_EMOJI_NATURE_DESERT_ISLAND             "\xF0\x9F\x8F\x9D"  // U+1F3DD

// D_EMOJI_NATURE_NATIONAL_PARK
//   constant: U+1F3DE, national park, in UTF-8.
#define D_EMOJI_NATURE_NATIONAL_PARK             "\xF0\x9F\x8F\x9E"  // U+1F3DE
// water features

// D_EMOJI_NATURE_WATER_WAVE
//   constant: U+1F30A, water wave, in UTF-8.
#define D_EMOJI_NATURE_WATER_WAVE                "\xF0\x9F\x8C\x8A"  // U+1F30A

// D_EMOJI_NATURE_OCEAN
//   constant: U+1F30A, water wave, in UTF-8.
#define D_EMOJI_NATURE_OCEAN                     "\xF0\x9F\x8C\x8A"  // U+1F30A


//==============================================================================
// 5.  GLOBES
//==============================================================================

// globes

// D_EMOJI_GLOBE_EUROPE_AFRICA
//   constant: U+1F30D, earth globe europe-africa, in UTF-8.
#define D_EMOJI_GLOBE_EUROPE_AFRICA              "\xF0\x9F\x8C\x8D"  // U+1F30D

// D_EMOJI_GLOBE_AMERICAS
//   constant: U+1F30E, earth globe americas, in UTF-8.
#define D_EMOJI_GLOBE_AMERICAS                   "\xF0\x9F\x8C\x8E"  // U+1F30E

// D_EMOJI_GLOBE_ASIA_AUSTRALIA
//   constant: U+1F30F, earth globe asia-australia, in UTF-8.
#define D_EMOJI_GLOBE_ASIA_AUSTRALIA             "\xF0\x9F\x8C\x8F"  // U+1F30F

// D_EMOJI_GLOBE_WITH_MERIDIANS
//   constant: U+1F310, globe with meridians, in UTF-8.
#define D_EMOJI_GLOBE_WITH_MERIDIANS             "\xF0\x9F\x8C\x90"  // U+1F310


//==============================================================================
// 6.  FOOD AND DRINK
//==============================================================================

// fruits

// D_EMOJI_FOOD_GRAPES
//   constant: U+1F347, grapes, in UTF-8.
#define D_EMOJI_FOOD_GRAPES                      "\xF0\x9F\x8D\x87"  // U+1F347

// D_EMOJI_FOOD_MELON
//   constant: U+1F348, melon, in UTF-8.
#define D_EMOJI_FOOD_MELON                       "\xF0\x9F\x8D\x88"  // U+1F348

// D_EMOJI_FOOD_WATERMELON
//   constant: U+1F349, watermelon, in UTF-8.
#define D_EMOJI_FOOD_WATERMELON                  "\xF0\x9F\x8D\x89"  // U+1F349

// D_EMOJI_FOOD_ORANGE
//   constant: U+1F34A, tangerine, in UTF-8.
#define D_EMOJI_FOOD_ORANGE                      "\xF0\x9F\x8D\x8A"  // U+1F34A

// D_EMOJI_FOOD_LEMON
//   constant: U+1F34B, lemon, in UTF-8.
#define D_EMOJI_FOOD_LEMON                       "\xF0\x9F\x8D\x8B"  // U+1F34B

// D_EMOJI_FOOD_BANANA
//   constant: U+1F34C, banana, in UTF-8.
#define D_EMOJI_FOOD_BANANA                      "\xF0\x9F\x8D\x8C"  // U+1F34C

// D_EMOJI_FOOD_PINEAPPLE
//   constant: U+1F34D, pineapple, in UTF-8.
#define D_EMOJI_FOOD_PINEAPPLE                   "\xF0\x9F\x8D\x8D"  // U+1F34D

// D_EMOJI_FOOD_MANGO
//   constant: U+1F96D, mango, in UTF-8.
#define D_EMOJI_FOOD_MANGO                       "\xF0\x9F\xA5\xAD"  // U+1F96D

// D_EMOJI_FOOD_RED_APPLE
//   constant: U+1F34E, red apple, in UTF-8.
#define D_EMOJI_FOOD_RED_APPLE                   "\xF0\x9F\x8D\x8E"  // U+1F34E

// D_EMOJI_FOOD_GREEN_APPLE
//   constant: U+1F34F, green apple, in UTF-8.
#define D_EMOJI_FOOD_GREEN_APPLE                 "\xF0\x9F\x8D\x8F"  // U+1F34F

// D_EMOJI_FOOD_PEAR
//   constant: U+1F350, pear, in UTF-8.
#define D_EMOJI_FOOD_PEAR                        "\xF0\x9F\x8D\x90"  // U+1F350

// D_EMOJI_FOOD_PEACH
//   constant: U+1F351, peach, in UTF-8.
#define D_EMOJI_FOOD_PEACH                       "\xF0\x9F\x8D\x91"  // U+1F351

// D_EMOJI_FOOD_CHERRIES
//   constant: U+1F352, cherries, in UTF-8.
#define D_EMOJI_FOOD_CHERRIES                    "\xF0\x9F\x8D\x92"  // U+1F352

// D_EMOJI_FOOD_STRAWBERRY
//   constant: U+1F353, strawberry, in UTF-8.
#define D_EMOJI_FOOD_STRAWBERRY                  "\xF0\x9F\x8D\x93"  // U+1F353

// D_EMOJI_FOOD_BLUEBERRIES
//   constant: U+1FAD0, blueberries, in UTF-8.
#define D_EMOJI_FOOD_BLUEBERRIES                 "\xF0\x9F\xAB\x90"  // U+1FAD0

// D_EMOJI_FOOD_KIWI_FRUIT
//   constant: U+1F95D, kiwifruit, in UTF-8.
#define D_EMOJI_FOOD_KIWI_FRUIT                  "\xF0\x9F\xA5\x9D"  // U+1F95D

// D_EMOJI_FOOD_AVOCADO
//   constant: U+1F951, avocado, in UTF-8.
#define D_EMOJI_FOOD_AVOCADO                     "\xF0\x9F\xA5\x91"  // U+1F951

// D_EMOJI_FOOD_COCONUT
//   constant: U+1F965, coconut, in UTF-8.
#define D_EMOJI_FOOD_COCONUT                     "\xF0\x9F\xA5\xA5"  // U+1F965
// vegetables

// D_EMOJI_FOOD_TOMATO
//   constant: U+1F345, tomato, in UTF-8.
#define D_EMOJI_FOOD_TOMATO                      "\xF0\x9F\x8D\x85"  // U+1F345

// D_EMOJI_FOOD_EGGPLANT
//   constant: U+1F346, aubergine, in UTF-8.
#define D_EMOJI_FOOD_EGGPLANT                    "\xF0\x9F\x8D\x86"  // U+1F346

// D_EMOJI_FOOD_CARROT
//   constant: U+1F955, carrot, in UTF-8.
#define D_EMOJI_FOOD_CARROT                      "\xF0\x9F\xA5\x95"  // U+1F955

// D_EMOJI_FOOD_CORN
//   constant: U+1F33D, ear of maize, in UTF-8.
#define D_EMOJI_FOOD_CORN                        "\xF0\x9F\x8C\xBD"  // U+1F33D

// D_EMOJI_FOOD_HOT_PEPPER
//   constant: U+1F336, hot pepper, in UTF-8.
#define D_EMOJI_FOOD_HOT_PEPPER                  "\xF0\x9F\x8C\xB6"  // U+1F336

// D_EMOJI_FOOD_BELL_PEPPER
//   constant: U+1FAD1, bell pepper, in UTF-8.
#define D_EMOJI_FOOD_BELL_PEPPER                 "\xF0\x9F\xAB\x91"  // U+1FAD1

// D_EMOJI_FOOD_CUCUMBER
//   constant: U+1F952, cucumber, in UTF-8.
#define D_EMOJI_FOOD_CUCUMBER                    "\xF0\x9F\xA5\x92"  // U+1F952

// D_EMOJI_FOOD_LEAFY_GREENS
//   constant: U+1F96C, leafy green, in UTF-8.
#define D_EMOJI_FOOD_LEAFY_GREENS                "\xF0\x9F\xA5\xAC"  // U+1F96C

// D_EMOJI_FOOD_BROCCOLI
//   constant: U+1F966, broccoli, in UTF-8.
#define D_EMOJI_FOOD_BROCCOLI                    "\xF0\x9F\xA5\xA6"  // U+1F966

// D_EMOJI_FOOD_GARLIC
//   constant: U+1F9C4, garlic, in UTF-8.
#define D_EMOJI_FOOD_GARLIC                      "\xF0\x9F\xA7\x84"  // U+1F9C4

// D_EMOJI_FOOD_ONION
//   constant: U+1F9C5, onion, in UTF-8.
#define D_EMOJI_FOOD_ONION                       "\xF0\x9F\xA7\x85"  // U+1F9C5

// D_EMOJI_FOOD_POTATO
//   constant: U+1F954, potato, in UTF-8.
#define D_EMOJI_FOOD_POTATO                      "\xF0\x9F\xA5\x94"  // U+1F954

// D_EMOJI_FOOD_SWEET_POTATO
//   constant: U+1F360, roasted sweet potato, in UTF-8.
#define D_EMOJI_FOOD_SWEET_POTATO                "\xF0\x9F\x8D\xA0"  // U+1F360
// prepared foods

// D_EMOJI_FOOD_BREAD
//   constant: U+1F35E, bread, in UTF-8.
#define D_EMOJI_FOOD_BREAD                       "\xF0\x9F\x8D\x9E"  // U+1F35E

// D_EMOJI_FOOD_CROISSANT
//   constant: U+1F950, croissant, in UTF-8.
#define D_EMOJI_FOOD_CROISSANT                   "\xF0\x9F\xA5\x90"  // U+1F950

// D_EMOJI_FOOD_BAGUETTE_BREAD
//   constant: U+1F956, baguette bread, in UTF-8.
#define D_EMOJI_FOOD_BAGUETTE_BREAD              "\xF0\x9F\xA5\x96"  // U+1F956

// D_EMOJI_FOOD_FLATBREAD
//   constant: U+1FAD3, flatbread, in UTF-8.
#define D_EMOJI_FOOD_FLATBREAD                   "\xF0\x9F\xAB\x93"  // U+1FAD3

// D_EMOJI_FOOD_PRETZEL
//   constant: U+1F968, pretzel, in UTF-8.
#define D_EMOJI_FOOD_PRETZEL                     "\xF0\x9F\xA5\xA8"  // U+1F968

// D_EMOJI_FOOD_BAGEL
//   constant: U+1F96F, bagel, in UTF-8.
#define D_EMOJI_FOOD_BAGEL                       "\xF0\x9F\xA5\xAF"  // U+1F96F

// D_EMOJI_FOOD_PANCAKES
//   constant: U+1F95E, pancakes, in UTF-8.
#define D_EMOJI_FOOD_PANCAKES                    "\xF0\x9F\xA5\x9E"  // U+1F95E

// D_EMOJI_FOOD_WAFFLE
//   constant: U+1F9C7, waffle, in UTF-8.
#define D_EMOJI_FOOD_WAFFLE                      "\xF0\x9F\xA7\x87"  // U+1F9C7

// D_EMOJI_FOOD_CHEESE_WEDGE
//   constant: U+1F9C0, cheese wedge, in UTF-8.
#define D_EMOJI_FOOD_CHEESE_WEDGE                "\xF0\x9F\xA7\x80"  // U+1F9C0

// D_EMOJI_FOOD_MEAT_ON_BONE
//   constant: U+1F356, meat on bone, in UTF-8.
#define D_EMOJI_FOOD_MEAT_ON_BONE                "\xF0\x9F\x8D\x96"  // U+1F356

// D_EMOJI_FOOD_POULTRY_LEG
//   constant: U+1F357, poultry leg, in UTF-8.
#define D_EMOJI_FOOD_POULTRY_LEG                 "\xF0\x9F\x8D\x97"  // U+1F357

// D_EMOJI_FOOD_CUT_OF_MEAT
//   constant: U+1F969, cut of meat, in UTF-8.
#define D_EMOJI_FOOD_CUT_OF_MEAT                 "\xF0\x9F\xA5\xA9"  // U+1F969

// D_EMOJI_FOOD_BACON
//   constant: U+1F953, bacon, in UTF-8.
#define D_EMOJI_FOOD_BACON                       "\xF0\x9F\xA5\x93"  // U+1F953

// D_EMOJI_FOOD_HAMBURGER
//   constant: U+1F354, hamburger, in UTF-8.
#define D_EMOJI_FOOD_HAMBURGER                   "\xF0\x9F\x8D\x94"  // U+1F354

// D_EMOJI_FOOD_FRENCH_FRIES
//   constant: U+1F35F, french fries, in UTF-8.
#define D_EMOJI_FOOD_FRENCH_FRIES                "\xF0\x9F\x8D\x9F"  // U+1F35F

// D_EMOJI_FOOD_PIZZA
//   constant: U+1F355, slice of pizza, in UTF-8.
#define D_EMOJI_FOOD_PIZZA                       "\xF0\x9F\x8D\x95"  // U+1F355

// D_EMOJI_FOOD_HOT_DOG
//   constant: U+1F32D, hot dog, in UTF-8.
#define D_EMOJI_FOOD_HOT_DOG                     "\xF0\x9F\x8C\xAD"  // U+1F32D

// D_EMOJI_FOOD_SANDWICH
//   constant: U+1F96A, sandwich, in UTF-8.
#define D_EMOJI_FOOD_SANDWICH                    "\xF0\x9F\xA5\xAA"  // U+1F96A

// D_EMOJI_FOOD_TACO
//   constant: U+1F32E, taco, in UTF-8.
#define D_EMOJI_FOOD_TACO                        "\xF0\x9F\x8C\xAE"  // U+1F32E

// D_EMOJI_FOOD_BURRITO
//   constant: U+1F32F, burrito, in UTF-8.
#define D_EMOJI_FOOD_BURRITO                     "\xF0\x9F\x8C\xAF"  // U+1F32F

// D_EMOJI_FOOD_TAMALE
//   constant: U+1FAD4, tamale, in UTF-8.
#define D_EMOJI_FOOD_TAMALE                      "\xF0\x9F\xAB\x94"  // U+1FAD4

// D_EMOJI_FOOD_STUFFED_FLATBREAD
//   constant: U+1F959, stuffed flatbread, in UTF-8.
#define D_EMOJI_FOOD_STUFFED_FLATBREAD           "\xF0\x9F\xA5\x99"  // U+1F959

// D_EMOJI_FOOD_FALAFEL
//   constant: U+1F9C6, falafel, in UTF-8.
#define D_EMOJI_FOOD_FALAFEL                     "\xF0\x9F\xA7\x86"  // U+1F9C6

// D_EMOJI_FOOD_EGG
//   constant: U+1F95A, egg, in UTF-8.
#define D_EMOJI_FOOD_EGG                         "\xF0\x9F\xA5\x9A"  // U+1F95A
// cooked dishes/rice

// D_EMOJI_FOOD_COOKED_RICE
//   constant: U+1F35A, cooked rice, in UTF-8.
#define D_EMOJI_FOOD_COOKED_RICE                 "\xF0\x9F\x8D\x9A"  // U+1F35A

// D_EMOJI_FOOD_RICE_BALL
//   constant: U+1F359, rice ball, in UTF-8.
#define D_EMOJI_FOOD_RICE_BALL                   "\xF0\x9F\x8D\x99"  // U+1F359

// D_EMOJI_FOOD_RICE_CRACKER
//   constant: U+1F358, rice cracker, in UTF-8.
#define D_EMOJI_FOOD_RICE_CRACKER                "\xF0\x9F\x8D\x98"  // U+1F358

// D_EMOJI_FOOD_CURRY_RICE
//   constant: U+1F35B, curry and rice, in UTF-8.
#define D_EMOJI_FOOD_CURRY_RICE                  "\xF0\x9F\x8D\x9B"  // U+1F35B

// D_EMOJI_FOOD_STEAMING_BOWL
//   constant: U+1F35C, steaming bowl, in UTF-8.
#define D_EMOJI_FOOD_STEAMING_BOWL               "\xF0\x9F\x8D\x9C"  // U+1F35C

// D_EMOJI_FOOD_SPAGHETTI
//   constant: U+1F35D, spaghetti, in UTF-8.
#define D_EMOJI_FOOD_SPAGHETTI                   "\xF0\x9F\x8D\x9D"  // U+1F35D

// D_EMOJI_FOOD_POT_OF_FOOD
//   constant: U+1F372, pot of food, in UTF-8.
#define D_EMOJI_FOOD_POT_OF_FOOD                 "\xF0\x9F\x8D\xB2"  // U+1F372
// seafood

// D_EMOJI_FOOD_FRIED_SHRIMP
//   constant: U+1F364, fried shrimp, in UTF-8.
#define D_EMOJI_FOOD_FRIED_SHRIMP                "\xF0\x9F\x8D\xA4"  // U+1F364

// D_EMOJI_FOOD_FISH_CAKE
//   constant: U+1F365, fish cake with swirl design, in UTF-8.
#define D_EMOJI_FOOD_FISH_CAKE                   "\xF0\x9F\x8D\xA5"  // U+1F365

// D_EMOJI_FOOD_SUSHI
//   constant: U+1F363, sushi, in UTF-8.
#define D_EMOJI_FOOD_SUSHI                       "\xF0\x9F\x8D\xA3"  // U+1F363

// D_EMOJI_FOOD_BENTO_BOX
//   constant: U+1F371, bento box, in UTF-8.
#define D_EMOJI_FOOD_BENTO_BOX                   "\xF0\x9F\x8D\xB1"  // U+1F371
// snacks

// D_EMOJI_FOOD_POPCORN
//   constant: U+1F37F, popcorn, in UTF-8.
#define D_EMOJI_FOOD_POPCORN                     "\xF0\x9F\x8D\xBF"  // U+1F37F

// D_EMOJI_FOOD_BUTTER
//   constant: U+1F9C8, butter, in UTF-8.
#define D_EMOJI_FOOD_BUTTER                      "\xF0\x9F\xA7\x88"  // U+1F9C8

// D_EMOJI_FOOD_SALT
//   constant: U+1F9C2, salt shaker, in UTF-8.
#define D_EMOJI_FOOD_SALT                        "\xF0\x9F\xA7\x82"  // U+1F9C2

// D_EMOJI_FOOD_CANNED_FOOD
//   constant: U+1F96B, canned food, in UTF-8.
#define D_EMOJI_FOOD_CANNED_FOOD                 "\xF0\x9F\xA5\xAB"  // U+1F96B
// desserts/sweets

// D_EMOJI_FOOD_SOFT_ICE_CREAM
//   constant: U+1F366, soft ice cream, in UTF-8.
#define D_EMOJI_FOOD_SOFT_ICE_CREAM              "\xF0\x9F\x8D\xA6"  // U+1F366

// D_EMOJI_FOOD_SHAVED_ICE
//   constant: U+1F367, shaved ice, in UTF-8.
#define D_EMOJI_FOOD_SHAVED_ICE                  "\xF0\x9F\x8D\xA7"  // U+1F367

// D_EMOJI_FOOD_ICE_CREAM
//   constant: U+1F368, ice cream, in UTF-8.
#define D_EMOJI_FOOD_ICE_CREAM                   "\xF0\x9F\x8D\xA8"  // U+1F368

// D_EMOJI_FOOD_DOUGHNUT
//   constant: U+1F369, doughnut, in UTF-8.
#define D_EMOJI_FOOD_DOUGHNUT                    "\xF0\x9F\x8D\xA9"  // U+1F369

// D_EMOJI_FOOD_COOKIE
//   constant: U+1F36A, cookie, in UTF-8.
#define D_EMOJI_FOOD_COOKIE                      "\xF0\x9F\x8D\xAA"  // U+1F36A

// D_EMOJI_FOOD_BIRTHDAY_CAKE
//   constant: U+1F382, birthday cake, in UTF-8.
#define D_EMOJI_FOOD_BIRTHDAY_CAKE               "\xF0\x9F\x8E\x82"  // U+1F382

// D_EMOJI_FOOD_SHORTCAKE
//   constant: U+1F370, shortcake, in UTF-8.
#define D_EMOJI_FOOD_SHORTCAKE                   "\xF0\x9F\x8D\xB0"  // U+1F370

// D_EMOJI_FOOD_CUPCAKE
//   constant: U+1F9C1, cupcake, in UTF-8.
#define D_EMOJI_FOOD_CUPCAKE                     "\xF0\x9F\xA7\x81"  // U+1F9C1

// D_EMOJI_FOOD_PIE
//   constant: U+1F967, pie, in UTF-8.
#define D_EMOJI_FOOD_PIE                         "\xF0\x9F\xA5\xA7"  // U+1F967

// D_EMOJI_FOOD_CHOCOLATE_BAR
//   constant: U+1F36B, chocolate bar, in UTF-8.
#define D_EMOJI_FOOD_CHOCOLATE_BAR               "\xF0\x9F\x8D\xAB"  // U+1F36B

// D_EMOJI_FOOD_CANDY
//   constant: U+1F36C, candy, in UTF-8.
#define D_EMOJI_FOOD_CANDY                       "\xF0\x9F\x8D\xAC"  // U+1F36C

// D_EMOJI_FOOD_LOLLIPOP
//   constant: U+1F36D, lollipop, in UTF-8.
#define D_EMOJI_FOOD_LOLLIPOP                    "\xF0\x9F\x8D\xAD"  // U+1F36D

// D_EMOJI_FOOD_CUSTARD
//   constant: U+1F36E, custard, in UTF-8.
#define D_EMOJI_FOOD_CUSTARD                     "\xF0\x9F\x8D\xAE"  // U+1F36E

// D_EMOJI_FOOD_HONEY_POT
//   constant: U+1F36F, honey pot, in UTF-8.
#define D_EMOJI_FOOD_HONEY_POT                   "\xF0\x9F\x8D\xAF"  // U+1F36F
// beverages

// D_EMOJI_DRINK_BABY_BOTTLE
//   constant: U+1F37C, baby bottle, in UTF-8.
#define D_EMOJI_DRINK_BABY_BOTTLE                "\xF0\x9F\x8D\xBC"  // U+1F37C

// D_EMOJI_DRINK_GLASS_OF_MILK
//   constant: U+1F95B, glass of milk, in UTF-8.
#define D_EMOJI_DRINK_GLASS_OF_MILK              "\xF0\x9F\xA5\x9B"  // U+1F95B

// D_EMOJI_DRINK_HOT_BEVERAGE
//   constant: U+2615, hot beverage, in UTF-8.
#define D_EMOJI_DRINK_HOT_BEVERAGE               "\xE2\x98\x95"      // U+2615

// D_EMOJI_DRINK_TEAPOT
//   constant: U+1FAD6, teapot, in UTF-8.
#define D_EMOJI_DRINK_TEAPOT                     "\xF0\x9F\xAB\x96"  // U+1FAD6

// D_EMOJI_DRINK_TEACUP_WITHOUT_HANDLE
//   constant: U+1F375, teacup without handle, in UTF-8.
#define D_EMOJI_DRINK_TEACUP_WITHOUT_HANDLE      "\xF0\x9F\x8D\xB5"  // U+1F375

// D_EMOJI_DRINK_SAKE
//   constant: U+1F376, sake bottle and cup, in UTF-8.
#define D_EMOJI_DRINK_SAKE                       "\xF0\x9F\x8D\xB6"  // U+1F376

// D_EMOJI_DRINK_BOTTLE_WITH_POPPING_CORK
//   constant: U+1F37E, bottle with popping cork, in UTF-8.
#define D_EMOJI_DRINK_BOTTLE_WITH_POPPING_CORK   "\xF0\x9F\x8D\xBE"  // U+1F37E

// D_EMOJI_DRINK_WINE_GLASS
//   constant: U+1F377, wine glass, in UTF-8.
#define D_EMOJI_DRINK_WINE_GLASS                 "\xF0\x9F\x8D\xB7"  // U+1F377

// D_EMOJI_DRINK_COCKTAIL_GLASS
//   constant: U+1F378, cocktail glass, in UTF-8.
#define D_EMOJI_DRINK_COCKTAIL_GLASS             "\xF0\x9F\x8D\xB8"  // U+1F378

// D_EMOJI_DRINK_TROPICAL_DRINK
//   constant: U+1F379, tropical drink, in UTF-8.
#define D_EMOJI_DRINK_TROPICAL_DRINK             "\xF0\x9F\x8D\xB9"  // U+1F379

// D_EMOJI_DRINK_BEER_MUG
//   constant: U+1F37A, beer mug, in UTF-8.
#define D_EMOJI_DRINK_BEER_MUG                   "\xF0\x9F\x8D\xBA"  // U+1F37A

// D_EMOJI_DRINK_CLINKING_BEER_MUGS
//   constant: U+1F37B, clinking beer mugs, in UTF-8.
#define D_EMOJI_DRINK_CLINKING_BEER_MUGS         "\xF0\x9F\x8D\xBB"  // U+1F37B

// D_EMOJI_DRINK_CLINKING_GLASSES
//   constant: U+1F942, clinking glasses, in UTF-8.
#define D_EMOJI_DRINK_CLINKING_GLASSES           "\xF0\x9F\xA5\x82"  // U+1F942

// D_EMOJI_DRINK_TUMBLER_GLASS
//   constant: U+1F943, tumbler glass, in UTF-8.
#define D_EMOJI_DRINK_TUMBLER_GLASS              "\xF0\x9F\xA5\x83"  // U+1F943

// D_EMOJI_DRINK_CUP_WITH_STRAW
//   constant: U+1F964, cup with straw, in UTF-8.
#define D_EMOJI_DRINK_CUP_WITH_STRAW             "\xF0\x9F\xA5\xA4"  // U+1F964

// D_EMOJI_DRINK_BUBBLE_TEA
//   constant: U+1F9CB, bubble tea, in UTF-8.
#define D_EMOJI_DRINK_BUBBLE_TEA                 "\xF0\x9F\xA7\x8B"  // U+1F9CB

// D_EMOJI_DRINK_BEVERAGE_BOX
//   constant: U+1F9C3, beverage box, in UTF-8.
#define D_EMOJI_DRINK_BEVERAGE_BOX               "\xF0\x9F\xA7\x83"  // U+1F9C3

// D_EMOJI_DRINK_MATE
//   constant: U+1F9C9, mate drink, in UTF-8.
#define D_EMOJI_DRINK_MATE                       "\xF0\x9F\xA7\x89"  // U+1F9C9

// D_EMOJI_DRINK_ICE
//   constant: U+1F9CA, ice cube, in UTF-8.
#define D_EMOJI_DRINK_ICE                        "\xF0\x9F\xA7\x8A"  // U+1F9CA
// utensils

// D_EMOJI_FOOD_FORK_AND_KNIFE
//   constant: U+1F374, fork and knife, in UTF-8.
#define D_EMOJI_FOOD_FORK_AND_KNIFE              "\xF0\x9F\x8D\xB4"  // U+1F374

// D_EMOJI_FOOD_SPOON
//   constant: U+1F944, spoon, in UTF-8.
#define D_EMOJI_FOOD_SPOON                       "\xF0\x9F\xA5\x84"  // U+1F944

// D_EMOJI_FOOD_KITCHEN_KNIFE
//   constant: U+1F52A, hocho, in UTF-8.
#define D_EMOJI_FOOD_KITCHEN_KNIFE               "\xF0\x9F\x94\xAA"  // U+1F52A

// D_EMOJI_FOOD_AMPHORA
//   constant: U+1F3FA, amphora, in UTF-8.
#define D_EMOJI_FOOD_AMPHORA                     "\xF0\x9F\x8F\xBA"  // U+1F3FA


//==============================================================================
// 7.  SPORTS
//==============================================================================

// ball sports

// D_EMOJI_SPORT_SOCCER_BALL
//   constant: U+26BD, soccer ball, in UTF-8.
#define D_EMOJI_SPORT_SOCCER_BALL                "\xE2\x9A\xBD"      // U+26BD

// D_EMOJI_SPORT_BASKETBALL
//   constant: U+1F3C0, basketball and hoop, in UTF-8.
#define D_EMOJI_SPORT_BASKETBALL                 "\xF0\x9F\x8F\x80"  // U+1F3C0

// D_EMOJI_SPORT_AMERICAN_FOOTBALL
//   constant: U+1F3C8, american football, in UTF-8.
#define D_EMOJI_SPORT_AMERICAN_FOOTBALL          "\xF0\x9F\x8F\x88"  // U+1F3C8

// D_EMOJI_SPORT_BASEBALL
//   constant: U+26BE, baseball, in UTF-8.
#define D_EMOJI_SPORT_BASEBALL                   "\xE2\x9A\xBE"      // U+26BE

// D_EMOJI_SPORT_SOFTBALL
//   constant: U+1F94E, softball, in UTF-8.
#define D_EMOJI_SPORT_SOFTBALL                   "\xF0\x9F\xA5\x8E"  // U+1F94E

// D_EMOJI_SPORT_TENNIS
//   constant: U+1F3BE, tennis racquet and ball, in UTF-8.
#define D_EMOJI_SPORT_TENNIS                     "\xF0\x9F\x8E\xBE"  // U+1F3BE

// D_EMOJI_SPORT_VOLLEYBALL
//   constant: U+1F3D0, volleyball, in UTF-8.
#define D_EMOJI_SPORT_VOLLEYBALL                 "\xF0\x9F\x8F\x90"  // U+1F3D0

// D_EMOJI_SPORT_RUGBY_FOOTBALL
//   constant: U+1F3C9, rugby football, in UTF-8.
#define D_EMOJI_SPORT_RUGBY_FOOTBALL             "\xF0\x9F\x8F\x89"  // U+1F3C9

// D_EMOJI_SPORT_PING_PONG
//   constant: U+1F3D3, table tennis paddle and ball, in UTF-8.
#define D_EMOJI_SPORT_PING_PONG                  "\xF0\x9F\x8F\x93"  // U+1F3D3

// D_EMOJI_SPORT_BADMINTON
//   constant: U+1F3F8, badminton racquet and shuttlecock, in UTF-8.
#define D_EMOJI_SPORT_BADMINTON                  "\xF0\x9F\x8F\xB8"  // U+1F3F8

// D_EMOJI_SPORT_LACROSSE
//   constant: U+1F94D, lacrosse stick and ball, in UTF-8.
#define D_EMOJI_SPORT_LACROSSE                   "\xF0\x9F\xA5\x8D"  // U+1F94D

// D_EMOJI_SPORT_FIELD_HOCKEY
//   constant: U+1F3D1, field hockey stick and ball, in UTF-8.
#define D_EMOJI_SPORT_FIELD_HOCKEY               "\xF0\x9F\x8F\x91"  // U+1F3D1

// D_EMOJI_SPORT_ICE_HOCKEY
//   constant: U+1F3D2, ice hockey stick and puck, in UTF-8.
#define D_EMOJI_SPORT_ICE_HOCKEY                 "\xF0\x9F\x8F\x92"  // U+1F3D2

// D_EMOJI_SPORT_CRICKET_GAME
//   constant: U+1F3CF, cricket bat and ball, in UTF-8.
#define D_EMOJI_SPORT_CRICKET_GAME               "\xF0\x9F\x8F\x8F"  // U+1F3CF
// water sports

// D_EMOJI_SPORT_SWIMMING
//   constant: U+1F3CA, swimmer, in UTF-8.
#define D_EMOJI_SPORT_SWIMMING                   "\xF0\x9F\x8F\x8A"  // U+1F3CA

// D_EMOJI_SPORT_WATER_POLO
//   constant: U+1F93D, water polo, in UTF-8.
#define D_EMOJI_SPORT_WATER_POLO                 "\xF0\x9F\xA4\xBD"  // U+1F93D

// D_EMOJI_SPORT_SURFING
//   constant: U+1F3C4, surfer, in UTF-8.
#define D_EMOJI_SPORT_SURFING                    "\xF0\x9F\x8F\x84"  // U+1F3C4

// D_EMOJI_SPORT_ROWING_BOAT
//   constant: U+1F6A3, rowboat, in UTF-8.
#define D_EMOJI_SPORT_ROWING_BOAT                "\xF0\x9F\x9A\xA3"  // U+1F6A3
// track and field

// D_EMOJI_SPORT_RUNNING
//   constant: U+1F3C3, runner, in UTF-8.
#define D_EMOJI_SPORT_RUNNING                    "\xF0\x9F\x8F\x83"  // U+1F3C3

// D_EMOJI_SPORT_WALKING
//   constant: U+1F6B6, pedestrian, in UTF-8.
#define D_EMOJI_SPORT_WALKING                    "\xF0\x9F\x9A\xB6"  // U+1F6B6

// D_EMOJI_SPORT_RACING_CAR
//   constant: U+1F3CE, racing car, in UTF-8.
#define D_EMOJI_SPORT_RACING_CAR                 "\xF0\x9F\x8F\x8E"  // U+1F3CE

// D_EMOJI_SPORT_MOTORCYCLE
//   constant: U+1F3CD, racing motorcycle, in UTF-8.
#define D_EMOJI_SPORT_MOTORCYCLE                 "\xF0\x9F\x8F\x8D"  // U+1F3CD

// D_EMOJI_SPORT_BICYCLE
//   constant: U+1F6B2, bicycle, in UTF-8.
#define D_EMOJI_SPORT_BICYCLE                    "\xF0\x9F\x9A\xB2"  // U+1F6B2

// D_EMOJI_SPORT_MOUNTAIN_BICYCLING
//   constant: U+1F6B5, mountain bicyclist, in UTF-8.
#define D_EMOJI_SPORT_MOUNTAIN_BICYCLING         "\xF0\x9F\x9A\xB5"  // U+1F6B5

// D_EMOJI_SPORT_PERSON_BIKING
//   constant: U+1F6B4, bicyclist, in UTF-8.
#define D_EMOJI_SPORT_PERSON_BIKING              "\xF0\x9F\x9A\xB4"  // U+1F6B4
// winter sports

// D_EMOJI_SPORT_SKIER
//   constant: U+26F7, skier, in UTF-8.
#define D_EMOJI_SPORT_SKIER                      "\xE2\x9B\xB7"      // U+26F7

// D_EMOJI_SPORT_SNOWBOARDER
//   constant: U+1F3C2, snowboarder, in UTF-8.
#define D_EMOJI_SPORT_SNOWBOARDER                "\xF0\x9F\x8F\x82"  // U+1F3C2

// D_EMOJI_SPORT_ICE_SKATE
//   constant: U+26F8, ice skate, in UTF-8.
#define D_EMOJI_SPORT_ICE_SKATE                  "\xE2\x9B\xB8"      // U+26F8

// D_EMOJI_SPORT_CURLING_STONE
//   constant: U+1F94C, curling stone, in UTF-8.
#define D_EMOJI_SPORT_CURLING_STONE              "\xF0\x9F\xA5\x8C"  // U+1F94C
// combat sports

// D_EMOJI_SPORT_BOXING_GLOVE
//   constant: U+1F94A, boxing glove, in UTF-8.
#define D_EMOJI_SPORT_BOXING_GLOVE               "\xF0\x9F\xA5\x8A"  // U+1F94A

// D_EMOJI_SPORT_MARTIAL_ARTS_UNIFORM
//   constant: U+1F94B, martial arts uniform, in UTF-8.
#define D_EMOJI_SPORT_MARTIAL_ARTS_UNIFORM       "\xF0\x9F\xA5\x8B"  // U+1F94B

// D_EMOJI_SPORT_FENCING
//   constant: U+1F93A, fencer, in UTF-8.
#define D_EMOJI_SPORT_FENCING                    "\xF0\x9F\xA4\xBA"  // U+1F93A

// D_EMOJI_SPORT_WRESTLING
//   constant: U+1F93C, wrestlers, in UTF-8.
#define D_EMOJI_SPORT_WRESTLING                  "\xF0\x9F\xA4\xBC"  // U+1F93C
// gymnastics and acrobatics

// D_EMOJI_SPORT_GYMNASTICS
//   constant: U+1F938, person doing cartwheel, in UTF-8.
#define D_EMOJI_SPORT_GYMNASTICS                 "\xF0\x9F\xA4\xB8"  // U+1F938

// D_EMOJI_SPORT_JUGGLING
//   constant: U+1F939, juggling, in UTF-8.
#define D_EMOJI_SPORT_JUGGLING                   "\xF0\x9F\xA4\xB9"  // U+1F939
// target sports

// D_EMOJI_SPORT_BOW_AND_ARROW
//   constant: U+1F3F9, bow and arrow, in UTF-8.
#define D_EMOJI_SPORT_BOW_AND_ARROW              "\xF0\x9F\x8F\xB9"  // U+1F3F9

// D_EMOJI_SPORT_DIRECT_HIT
//   constant: U+1F3AF, direct hit, in UTF-8.
#define D_EMOJI_SPORT_DIRECT_HIT                 "\xF0\x9F\x8E\xAF"  // U+1F3AF
// climbing

// D_EMOJI_SPORT_CLIMBING
//   constant: U+1F9D7, person climbing, in UTF-8.
#define D_EMOJI_SPORT_CLIMBING                   "\xF0\x9F\xA7\x97"  // U+1F9D7
// golf

// D_EMOJI_SPORT_GOLF
//   constant: U+26F3, flag in hole, in UTF-8.
#define D_EMOJI_SPORT_GOLF                       "\xE2\x9B\xB3"      // U+26F3

// D_EMOJI_SPORT_FLAG_IN_HOLE
//   constant: U+26F3, flag in hole, in UTF-8.
#define D_EMOJI_SPORT_FLAG_IN_HOLE               "\xE2\x9B\xB3"      // U+26F3
// weightlifting

// D_EMOJI_SPORT_WEIGHT_LIFTING
//   constant: U+1F3CB, weight lifter, in UTF-8.
#define D_EMOJI_SPORT_WEIGHT_LIFTING             "\xF0\x9F\x8F\x8B"  // U+1F3CB
// racing

// D_EMOJI_SPORT_AUTO_RACING
//   constant: U+1F3C1, chequered flag, in UTF-8.
#define D_EMOJI_SPORT_AUTO_RACING                "\xF0\x9F\x8F\x81"  // U+1F3C1

// D_EMOJI_SPORT_HORSE_RACING
//   constant: U+1F3C7, horse racing, in UTF-8.
#define D_EMOJI_SPORT_HORSE_RACING               "\xF0\x9F\x8F\x87"  // U+1F3C7
// entertainment sports

// D_EMOJI_SPORT_BOWLING
//   constant: U+1F3B3, bowling, in UTF-8.
#define D_EMOJI_SPORT_BOWLING                    "\xF0\x9F\x8E\xB3"  // U+1F3B3

// D_EMOJI_SPORT_FLYING_DISC
//   constant: U+1F94F, flying disc, in UTF-8.
#define D_EMOJI_SPORT_FLYING_DISC                "\xF0\x9F\xA5\x8F"  // U+1F94F

// D_EMOJI_SPORT_KITE
//   constant: U+1FA81, kite, in UTF-8.
#define D_EMOJI_SPORT_KITE                       "\xF0\x9F\xAA\x81"  // U+1FA81

// D_EMOJI_SPORT_YO_YO
//   constant: U+1FA80, yo-yo, in UTF-8.
#define D_EMOJI_SPORT_YO_YO                      "\xF0\x9F\xAA\x80"  // U+1FA80
// sports equipment

// D_EMOJI_SPORT_FISHING_POLE
//   constant: U+1F3A3, fishing pole and fish, in UTF-8.
#define D_EMOJI_SPORT_FISHING_POLE               "\xF0\x9F\x8E\xA3"  // U+1F3A3

// D_EMOJI_SPORT_SLED
//   constant: U+1F6F7, sled, in UTF-8.
#define D_EMOJI_SPORT_SLED                       "\xF0\x9F\x9B\xB7"  // U+1F6F7

// D_EMOJI_SPORT_PARACHUTE
//   constant: U+1FA82, parachute, in UTF-8.
#define D_EMOJI_SPORT_PARACHUTE                  "\xF0\x9F\xAA\x82"  // U+1FA82
// awards and achievements

// D_EMOJI_SPORT_TROPHY
//   constant: U+1F3C6, trophy, in UTF-8.
#define D_EMOJI_SPORT_TROPHY                     "\xF0\x9F\x8F\x86"  // U+1F3C6

// D_EMOJI_SPORT_MEDAL
//   constant: U+1F3C5, sports medal, in UTF-8.
#define D_EMOJI_SPORT_MEDAL                      "\xF0\x9F\x8F\x85"  // U+1F3C5

// D_EMOJI_SPORT_FIRST_PLACE_MEDAL
//   constant: U+1F947, first place medal, in UTF-8.
#define D_EMOJI_SPORT_FIRST_PLACE_MEDAL          "\xF0\x9F\xA5\x87"  // U+1F947

// D_EMOJI_SPORT_SECOND_PLACE_MEDAL
//   constant: U+1F948, second place medal, in UTF-8.
#define D_EMOJI_SPORT_SECOND_PLACE_MEDAL         "\xF0\x9F\xA5\x88"  // U+1F948

// D_EMOJI_SPORT_THIRD_PLACE_MEDAL
//   constant: U+1F949, third place medal, in UTF-8.
#define D_EMOJI_SPORT_THIRD_PLACE_MEDAL          "\xF0\x9F\xA5\x89"  // U+1F949
// stadium and venues

// D_EMOJI_SPORT_STADIUM
//   constant: U+1F3DF, stadium, in UTF-8.
#define D_EMOJI_SPORT_STADIUM                    "\xF0\x9F\x8F\x9F"  // U+1F3DF

// D_EMOJI_SPORT_COLOSSEUM
//   constant: U+1F3DB, classical building, in UTF-8.
#define D_EMOJI_SPORT_COLOSSEUM                  "\xF0\x9F\x8F\x9B"  // U+1F3DB
// fan items

// D_EMOJI_TICKET
//   constant: U+1F3AB, ticket, in UTF-8.
#define D_EMOJI_TICKET                           "\xF0\x9F\x8E\xAB"  // U+1F3AB


//==============================================================================
// 8.  MUSIC
//==============================================================================

// string instruments

// D_EMOJI_MUSIC_GUITAR
//   constant: U+1F3B8, guitar, in UTF-8.
#define D_EMOJI_MUSIC_GUITAR                     "\xF0\x9F\x8E\xB8"  // U+1F3B8

// D_EMOJI_MUSIC_VIOLIN
//   constant: U+1F3BB, violin, in UTF-8.
#define D_EMOJI_MUSIC_VIOLIN                     "\xF0\x9F\x8E\xBB"  // U+1F3BB

// D_EMOJI_MUSIC_BANJO
//   constant: U+1FA95, banjo, in UTF-8.
#define D_EMOJI_MUSIC_BANJO                      "\xF0\x9F\xAA\x95"  // U+1FA95

// D_EMOJI_MUSIC_LONG_DRUM
//   constant: U+1FA98, long drum, in UTF-8.
#define D_EMOJI_MUSIC_LONG_DRUM                  "\xF0\x9F\xAA\x98"  // U+1FA98
// wind instruments

// D_EMOJI_MUSIC_TRUMPET
//   constant: U+1F3BA, trumpet, in UTF-8.
#define D_EMOJI_MUSIC_TRUMPET                    "\xF0\x9F\x8E\xBA"  // U+1F3BA

// D_EMOJI_MUSIC_SAXOPHONE
//   constant: U+1F3B7, saxophone, in UTF-8.
#define D_EMOJI_MUSIC_SAXOPHONE                  "\xF0\x9F\x8E\xB7"  // U+1F3B7

// D_EMOJI_MUSIC_FLUTE
//   constant: U+1FA88, flute, in UTF-8.
#define D_EMOJI_MUSIC_FLUTE                      "\xF0\x9F\xAA\x88"  // U+1FA88

// D_EMOJI_MUSIC_ACCORDION
//   constant: U+1FA97, accordion, in UTF-8.
#define D_EMOJI_MUSIC_ACCORDION                  "\xF0\x9F\xAA\x97"  // U+1FA97

// D_EMOJI_MUSIC_TROMBONE
//   constant: U+1FA8A, trombone, in UTF-8 (Unicode 17.0).
#define D_EMOJI_MUSIC_TROMBONE                   "\xF0\x9F\xAA\x8A"  // U+1FA8A
// percussion

// D_EMOJI_MUSIC_DRUM
//   constant: U+1F941, drum with drumsticks, in UTF-8.
#define D_EMOJI_MUSIC_DRUM                       "\xF0\x9F\xA5\x81"  // U+1F941

// D_EMOJI_MUSIC_MUSICAL_KEYBOARD
//   constant: U+1F3B9, musical keyboard, in UTF-8.
#define D_EMOJI_MUSIC_MUSICAL_KEYBOARD           "\xF0\x9F\x8E\xB9"  // U+1F3B9
// audio equipment

// D_EMOJI_MUSIC_MICROPHONE
//   constant: U+1F3A4, microphone, in UTF-8.
#define D_EMOJI_MUSIC_MICROPHONE                 "\xF0\x9F\x8E\xA4"  // U+1F3A4

// D_EMOJI_MUSIC_HEADPHONE
//   constant: U+1F3A7, headphone, in UTF-8.
#define D_EMOJI_MUSIC_HEADPHONE                  "\xF0\x9F\x8E\xA7"  // U+1F3A7

// D_EMOJI_MUSIC_RADIO
//   constant: U+1F4FB, radio, in UTF-8.
#define D_EMOJI_MUSIC_RADIO                      "\xF0\x9F\x93\xBB"  // U+1F4FB

// D_EMOJI_MUSIC_SPEAKER_HIGH_VOLUME
//   constant: U+1F50A, speaker with three sound waves, in UTF-8.
#define D_EMOJI_MUSIC_SPEAKER_HIGH_VOLUME        "\xF0\x9F\x94\x8A"  // U+1F50A

// D_EMOJI_MUSIC_SPEAKER_MEDIUM_VOLUME
//   constant: U+1F509, speaker with one sound wave, in UTF-8.
#define D_EMOJI_MUSIC_SPEAKER_MEDIUM_VOLUME      "\xF0\x9F\x94\x89"  // U+1F509

// D_EMOJI_MUSIC_SPEAKER_LOW_VOLUME
//   constant: U+1F508, speaker, in UTF-8.
#define D_EMOJI_MUSIC_SPEAKER_LOW_VOLUME         "\xF0\x9F\x94\x88"  // U+1F508

// D_EMOJI_MUSIC_MUTED_SPEAKER
//   constant: U+1F507, speaker with cancellation stroke, in UTF-8.
#define D_EMOJI_MUSIC_MUTED_SPEAKER              "\xF0\x9F\x94\x87"  // U+1F507

// D_EMOJI_MUSIC_POSTAL_HORN
//   constant: U+1F4EF, postal horn, in UTF-8.
#define D_EMOJI_MUSIC_POSTAL_HORN                "\xF0\x9F\x93\xAF"  // U+1F4EF
// musical notation

// D_EMOJI_MUSIC_MUSICAL_NOTE
//   constant: U+1F3B5, musical note, in UTF-8.
#define D_EMOJI_MUSIC_MUSICAL_NOTE               "\xF0\x9F\x8E\xB5"  // U+1F3B5

// D_EMOJI_MUSIC_MUSICAL_NOTES
//   constant: U+1F3B6, multiple musical notes, in UTF-8.
#define D_EMOJI_MUSIC_MUSICAL_NOTES              "\xF0\x9F\x8E\xB6"  // U+1F3B6

// D_EMOJI_MUSIC_MUSICAL_SCORE
//   constant: U+1F3BC, musical score, in UTF-8.
#define D_EMOJI_MUSIC_MUSICAL_SCORE              "\xF0\x9F\x8E\xBC"  // U+1F3BC
// entertainment

// D_EMOJI_MUSIC_CLAPPER_BOARD
//   constant: U+1F3AC, clapper board, in UTF-8.
#define D_EMOJI_MUSIC_CLAPPER_BOARD              "\xF0\x9F\x8E\xAC"  // U+1F3AC

// D_EMOJI_MUSIC_PERFORMING_ARTS
//   constant: U+1F3AD, performing arts, in UTF-8.
#define D_EMOJI_MUSIC_PERFORMING_ARTS            "\xF0\x9F\x8E\xAD"  // U+1F3AD


//==============================================================================
// 9.  TRANSPORT
//==============================================================================

// cars/road vehicles

// D_EMOJI_TRANSPORT_AUTOMOBILE
//   constant: U+1F697, automobile, in UTF-8.
#define D_EMOJI_TRANSPORT_AUTOMOBILE             "\xF0\x9F\x9A\x97"  // U+1F697

// D_EMOJI_TRANSPORT_TAXI
//   constant: U+1F695, taxi, in UTF-8.
#define D_EMOJI_TRANSPORT_TAXI                   "\xF0\x9F\x9A\x95"  // U+1F695

// D_EMOJI_TRANSPORT_BUS
//   constant: U+1F68C, bus, in UTF-8.
#define D_EMOJI_TRANSPORT_BUS                    "\xF0\x9F\x9A\x8C"  // U+1F68C

// D_EMOJI_TRANSPORT_TROLLEYBUS
//   constant: U+1F68E, trolleybus, in UTF-8.
#define D_EMOJI_TRANSPORT_TROLLEYBUS             "\xF0\x9F\x9A\x8E"  // U+1F68E

// D_EMOJI_TRANSPORT_MINIBUS
//   constant: U+1F690, minibus, in UTF-8.
#define D_EMOJI_TRANSPORT_MINIBUS                "\xF0\x9F\x9A\x90"  // U+1F690

// D_EMOJI_TRANSPORT_DELIVERY_TRUCK
//   constant: U+1F69A, delivery truck, in UTF-8.
#define D_EMOJI_TRANSPORT_DELIVERY_TRUCK         "\xF0\x9F\x9A\x9A"  // U+1F69A

// D_EMOJI_TRANSPORT_ARTICULATED_LORRY
//   constant: U+1F69B, articulated lorry, in UTF-8.
#define D_EMOJI_TRANSPORT_ARTICULATED_LORRY      "\xF0\x9F\x9A\x9B"  // U+1F69B

// D_EMOJI_TRANSPORT_PICKUP_TRUCK
//   constant: U+1F6FB, pickup truck, in UTF-8.
#define D_EMOJI_TRANSPORT_PICKUP_TRUCK           "\xF0\x9F\x9B\xBB"  // U+1F6FB

// D_EMOJI_TRANSPORT_SPORT_UTILITY_VEHICLE
//   constant: U+1F699, recreational vehicle, in UTF-8.
#define D_EMOJI_TRANSPORT_SPORT_UTILITY_VEHICLE  "\xF0\x9F\x9A\x99"  // U+1F699
// emergency vehicles

// D_EMOJI_TRANSPORT_FIRE_ENGINE
//   constant: U+1F692, fire engine, in UTF-8.
#define D_EMOJI_TRANSPORT_FIRE_ENGINE            "\xF0\x9F\x9A\x92"  // U+1F692

// D_EMOJI_TRANSPORT_POLICE_CAR
//   constant: U+1F693, police car, in UTF-8.
#define D_EMOJI_TRANSPORT_POLICE_CAR             "\xF0\x9F\x9A\x93"  // U+1F693

// D_EMOJI_TRANSPORT_AMBULANCE
//   constant: U+1F691, ambulance, in UTF-8.
#define D_EMOJI_TRANSPORT_AMBULANCE              "\xF0\x9F\x9A\x91"  // U+1F691
// construction vehicles

// D_EMOJI_TRANSPORT_TRACTOR
//   constant: U+1F69C, tractor, in UTF-8.
#define D_EMOJI_TRANSPORT_TRACTOR                "\xF0\x9F\x9A\x9C"  // U+1F69C

// D_EMOJI_TRANSPORT_EXCAVATOR
//   constant: U+1F69C, tractor, in UTF-8.
#define D_EMOJI_TRANSPORT_EXCAVATOR              "\xF0\x9F\x9A\x9C"  // U+1F69C
// two-wheeled vehicles

// D_EMOJI_TRANSPORT_MOTOR_SCOOTER
//   constant: U+1F6F5, motor scooter, in UTF-8.
#define D_EMOJI_TRANSPORT_MOTOR_SCOOTER          "\xF0\x9F\x9B\xB5"  // U+1F6F5

// D_EMOJI_TRANSPORT_MANUAL_WHEELCHAIR
//   constant: U+1F9BD, manual wheelchair, in UTF-8.
#define D_EMOJI_TRANSPORT_MANUAL_WHEELCHAIR      "\xF0\x9F\xA6\xBD"  // U+1F9BD

// D_EMOJI_TRANSPORT_MOTORIZED_WHEELCHAIR
//   constant: U+1F9BC, motorized wheelchair, in UTF-8.
#define D_EMOJI_TRANSPORT_MOTORIZED_WHEELCHAIR   "\xF0\x9F\xA6\xBC"  // U+1F9BC
// rail transport

// D_EMOJI_TRANSPORT_TRAIN
//   constant: U+1F68B, tram car, in UTF-8.
#define D_EMOJI_TRANSPORT_TRAIN                  "\xF0\x9F\x9A\x8B"  // U+1F68B

// D_EMOJI_TRANSPORT_METRO
//   constant: U+1F687, metro, in UTF-8.
#define D_EMOJI_TRANSPORT_METRO                  "\xF0\x9F\x9A\x87"  // U+1F687

// D_EMOJI_TRANSPORT_LIGHT_RAIL
//   constant: U+1F688, light rail, in UTF-8.
#define D_EMOJI_TRANSPORT_LIGHT_RAIL             "\xF0\x9F\x9A\x88"  // U+1F688

// D_EMOJI_TRANSPORT_STATION
//   constant: U+1F689, station, in UTF-8.
#define D_EMOJI_TRANSPORT_STATION                "\xF0\x9F\x9A\x89"  // U+1F689

// D_EMOJI_TRANSPORT_TRAM
//   constant: U+1F68A, tram, in UTF-8.
#define D_EMOJI_TRANSPORT_TRAM                   "\xF0\x9F\x9A\x8A"  // U+1F68A

// D_EMOJI_TRANSPORT_MONORAIL
//   constant: U+1F69D, monorail, in UTF-8.
#define D_EMOJI_TRANSPORT_MONORAIL               "\xF0\x9F\x9A\x9D"  // U+1F69D

// D_EMOJI_TRANSPORT_MOUNTAIN_RAILWAY
//   constant: U+1F69E, mountain railway, in UTF-8.
#define D_EMOJI_TRANSPORT_MOUNTAIN_RAILWAY       "\xF0\x9F\x9A\x9E"  // U+1F69E

// D_EMOJI_TRANSPORT_LOCOMOTIVE
//   constant: U+1F682, steam locomotive, in UTF-8.
#define D_EMOJI_TRANSPORT_LOCOMOTIVE             "\xF0\x9F\x9A\x82"  // U+1F682

// D_EMOJI_TRANSPORT_RAILWAY_CAR
//   constant: U+1F683, railway car, in UTF-8.
#define D_EMOJI_TRANSPORT_RAILWAY_CAR            "\xF0\x9F\x9A\x83"  // U+1F683

// D_EMOJI_TRANSPORT_HIGH_SPEED_TRAIN
//   constant: U+1F684, high-speed train, in UTF-8.
#define D_EMOJI_TRANSPORT_HIGH_SPEED_TRAIN       "\xF0\x9F\x9A\x84"  // U+1F684

// D_EMOJI_TRANSPORT_BULLET_TRAIN
//   constant: U+1F685, high-speed train with bullet nose, in UTF-8.
#define D_EMOJI_TRANSPORT_BULLET_TRAIN           "\xF0\x9F\x9A\x85"  // U+1F685
// air transport

// D_EMOJI_TRANSPORT_AIRPLANE
//   constant: U+2708, airplane, in UTF-8.
#define D_EMOJI_TRANSPORT_AIRPLANE               "\xE2\x9C\x88"      // U+2708

// D_EMOJI_TRANSPORT_SMALL_AIRPLANE
//   constant: U+1F6E9, small airplane, in UTF-8.
#define D_EMOJI_TRANSPORT_SMALL_AIRPLANE         "\xF0\x9F\x9B\xA9"  // U+1F6E9

// D_EMOJI_TRANSPORT_AIRPLANE_DEPARTURE
//   constant: U+1F6EB, airplane departure, in UTF-8.
#define D_EMOJI_TRANSPORT_AIRPLANE_DEPARTURE     "\xF0\x9F\x9B\xAB"  // U+1F6EB

// D_EMOJI_TRANSPORT_AIRPLANE_ARRIVAL
//   constant: U+1F6EC, airplane arriving, in UTF-8.
#define D_EMOJI_TRANSPORT_AIRPLANE_ARRIVAL       "\xF0\x9F\x9B\xAC"  // U+1F6EC

// D_EMOJI_TRANSPORT_HELICOPTER
//   constant: U+1F681, helicopter, in UTF-8.
#define D_EMOJI_TRANSPORT_HELICOPTER             "\xF0\x9F\x9A\x81"  // U+1F681

// D_EMOJI_TRANSPORT_SEAT
//   constant: U+1F4BA, seat, in UTF-8.
#define D_EMOJI_TRANSPORT_SEAT                   "\xF0\x9F\x92\xBA"  // U+1F4BA
// water transport

// D_EMOJI_TRANSPORT_SHIP
//   constant: U+1F6A2, ship, in UTF-8.
#define D_EMOJI_TRANSPORT_SHIP                   "\xF0\x9F\x9A\xA2"  // U+1F6A2

// D_EMOJI_TRANSPORT_SPEEDBOAT
//   constant: U+1F6A4, speedboat, in UTF-8.
#define D_EMOJI_TRANSPORT_SPEEDBOAT              "\xF0\x9F\x9A\xA4"  // U+1F6A4

// D_EMOJI_TRANSPORT_PASSENGER_SHIP
//   constant: U+1F6F3, passenger ship, in UTF-8.
#define D_EMOJI_TRANSPORT_PASSENGER_SHIP         "\xF0\x9F\x9B\xB3"  // U+1F6F3

// D_EMOJI_TRANSPORT_FERRY
//   constant: U+26F4, ferry, in UTF-8.
#define D_EMOJI_TRANSPORT_FERRY                  "\xE2\x9B\xB4"      // U+26F4

// D_EMOJI_TRANSPORT_MOTOR_BOAT
//   constant: U+1F6E5, motor boat, in UTF-8.
#define D_EMOJI_TRANSPORT_MOTOR_BOAT             "\xF0\x9F\x9B\xA5"  // U+1F6E5

// D_EMOJI_TRANSPORT_SAILBOAT
//   constant: U+26F5, sailboat, in UTF-8.
#define D_EMOJI_TRANSPORT_SAILBOAT               "\xE2\x9B\xB5"      // U+26F5

// D_EMOJI_TRANSPORT_CANOE
//   constant: U+1F6F6, canoe, in UTF-8.
#define D_EMOJI_TRANSPORT_CANOE                  "\xF0\x9F\x9B\xB6"  // U+1F6F6
// infrastructure

// D_EMOJI_TRANSPORT_FUEL_PUMP
//   constant: U+26FD, fuel pump, in UTF-8.
#define D_EMOJI_TRANSPORT_FUEL_PUMP              "\xE2\x9B\xBD"      // U+26FD

// D_EMOJI_TRANSPORT_BUS_STOP
//   constant: U+1F68F, bus stop, in UTF-8.
#define D_EMOJI_TRANSPORT_BUS_STOP               "\xF0\x9F\x9A\x8F"  // U+1F68F

// D_EMOJI_TRANSPORT_TRAFFIC_LIGHT_VERT
//   constant: U+1F6A6, vertical traffic light, in UTF-8.
#define D_EMOJI_TRANSPORT_TRAFFIC_LIGHT_VERT     "\xF0\x9F\x9A\xA6"  // U+1F6A6

// D_EMOJI_TRANSPORT_TRAFFIC_LIGHT_HORIZ
//   constant: U+1F6A5, horizontal traffic light, in UTF-8.
#define D_EMOJI_TRANSPORT_TRAFFIC_LIGHT_HORIZ    "\xF0\x9F\x9A\xA5"  // U+1F6A5

// D_EMOJI_TRANSPORT_CONSTRUCTION
//   constant: U+1F6A7, construction sign, in UTF-8.
#define D_EMOJI_TRANSPORT_CONSTRUCTION           "\xF0\x9F\x9A\xA7"  // U+1F6A7

// D_EMOJI_TRANSPORT_ANCHOR
//   constant: U+2693, anchor, in UTF-8.
#define D_EMOJI_TRANSPORT_ANCHOR                 "\xE2\x9A\x93"      // U+2693

// D_EMOJI_TRANSPORT_BRIDGE_AT_NIGHT
//   constant: U+1F309, bridge at night, in UTF-8.
#define D_EMOJI_TRANSPORT_BRIDGE_AT_NIGHT        "\xF0\x9F\x8C\x89"  // U+1F309
// space transportation

// D_EMOJI_TRANSPORT_ROCKET
//   constant: U+1F680, rocket, in UTF-8.
#define D_EMOJI_TRANSPORT_ROCKET                 "\xF0\x9F\x9A\x80"  // U+1F680

// D_EMOJI_TRANSPORT_FLYING_SAUCER
//   constant: U+1F6F8, flying saucer, in UTF-8.
#define D_EMOJI_TRANSPORT_FLYING_SAUCER          "\xF0\x9F\x9B\xB8"  // U+1F6F8

// D_EMOJI_TRANSPORT_SATELLITE
//   constant: U+1F6F0, satellite, in UTF-8.
#define D_EMOJI_TRANSPORT_SATELLITE              "\xF0\x9F\x9B\xB0"  // U+1F6F0
// other transportation

// D_EMOJI_TRANSPORT_AUTO_RICKSHAW
//   constant: U+1F6FA, auto rickshaw, in UTF-8.
#define D_EMOJI_TRANSPORT_AUTO_RICKSHAW          "\xF0\x9F\x9B\xBA"  // U+1F6FA

// D_EMOJI_TRANSPORT_KICK_SCOOTER
//   constant: U+1F6F4, scooter, in UTF-8.
#define D_EMOJI_TRANSPORT_KICK_SCOOTER           "\xF0\x9F\x9B\xB4"  // U+1F6F4


//==============================================================================
// 10. TRAVEL AND PLACES
//==============================================================================

// buildings and homes

// D_EMOJI_PLACE_HOUSE
//   constant: U+1F3E0, house building, in UTF-8.
#define D_EMOJI_PLACE_HOUSE                      "\xF0\x9F\x8F\xA0"  // U+1F3E0

// D_EMOJI_PLACE_HOUSE_WITH_GARDEN
//   constant: U+1F3E1, house with garden, in UTF-8.
#define D_EMOJI_PLACE_HOUSE_WITH_GARDEN          "\xF0\x9F\x8F\xA1"  // U+1F3E1

// D_EMOJI_PLACE_OFFICE_BUILDING
//   constant: U+1F3E2, office building, in UTF-8.
#define D_EMOJI_PLACE_OFFICE_BUILDING            "\xF0\x9F\x8F\xA2"  // U+1F3E2

// D_EMOJI_PLACE_JAPANESE_POST_OFFICE
//   constant: U+1F3E3, japanese post office, in UTF-8.
#define D_EMOJI_PLACE_JAPANESE_POST_OFFICE       "\xF0\x9F\x8F\xA3"  // U+1F3E3

// D_EMOJI_PLACE_POST_OFFICE
//   constant: U+1F3E4, european post office, in UTF-8.
#define D_EMOJI_PLACE_POST_OFFICE                "\xF0\x9F\x8F\xA4"  // U+1F3E4

// D_EMOJI_PLACE_HOSPITAL
//   constant: U+1F3E5, hospital, in UTF-8.
#define D_EMOJI_PLACE_HOSPITAL                   "\xF0\x9F\x8F\xA5"  // U+1F3E5

// D_EMOJI_PLACE_BANK
//   constant: U+1F3E6, bank, in UTF-8.
#define D_EMOJI_PLACE_BANK                       "\xF0\x9F\x8F\xA6"  // U+1F3E6

// D_EMOJI_PLACE_ATM
//   constant: U+1F3E7, automated teller machine, in UTF-8.
#define D_EMOJI_PLACE_ATM                        "\xF0\x9F\x8F\xA7"  // U+1F3E7

// D_EMOJI_PLACE_HOTEL
//   constant: U+1F3E8, hotel, in UTF-8.
#define D_EMOJI_PLACE_HOTEL                      "\xF0\x9F\x8F\xA8"  // U+1F3E8

// D_EMOJI_PLACE_LOVE_HOTEL
//   constant: U+1F3E9, love hotel, in UTF-8.
#define D_EMOJI_PLACE_LOVE_HOTEL                 "\xF0\x9F\x8F\xA9"  // U+1F3E9

// D_EMOJI_PLACE_CONVENIENCE_STORE
//   constant: U+1F3EA, convenience store, in UTF-8.
#define D_EMOJI_PLACE_CONVENIENCE_STORE          "\xF0\x9F\x8F\xAA"  // U+1F3EA

// D_EMOJI_PLACE_SCHOOL
//   constant: U+1F3EB, school, in UTF-8.
#define D_EMOJI_PLACE_SCHOOL                     "\xF0\x9F\x8F\xAB"  // U+1F3EB

// D_EMOJI_PLACE_DEPARTMENT_STORE
//   constant: U+1F3EC, department store, in UTF-8.
#define D_EMOJI_PLACE_DEPARTMENT_STORE           "\xF0\x9F\x8F\xAC"  // U+1F3EC

// D_EMOJI_PLACE_FACTORY
//   constant: U+1F3ED, factory, in UTF-8.
#define D_EMOJI_PLACE_FACTORY                    "\xF0\x9F\x8F\xAD"  // U+1F3ED

// D_EMOJI_PLACE_JAPANESE_CASTLE
//   constant: U+1F3EF, japanese castle, in UTF-8.
#define D_EMOJI_PLACE_JAPANESE_CASTLE            "\xF0\x9F\x8F\xAF"  // U+1F3EF

// D_EMOJI_PLACE_EUROPEAN_CASTLE
//   constant: U+1F3F0, european castle, in UTF-8.
#define D_EMOJI_PLACE_EUROPEAN_CASTLE            "\xF0\x9F\x8F\xB0"  // U+1F3F0

// D_EMOJI_PLACE_WEDDING
//   constant: U+1F492, wedding, in UTF-8.
#define D_EMOJI_PLACE_WEDDING                    "\xF0\x9F\x92\x92"  // U+1F492

// D_EMOJI_PLACE_TOKYO_TOWER
//   constant: U+1F5FC, tokyo tower, in UTF-8.
#define D_EMOJI_PLACE_TOKYO_TOWER                "\xF0\x9F\x97\xBC"  // U+1F5FC

// D_EMOJI_PLACE_STATUE_OF_LIBERTY
//   constant: U+1F5FD, statue of liberty, in UTF-8.
#define D_EMOJI_PLACE_STATUE_OF_LIBERTY          "\xF0\x9F\x97\xBD"  // U+1F5FD
// religious buildings

// D_EMOJI_CHURCH
//   constant: U+26EA, church, in UTF-8.
#define D_EMOJI_CHURCH                           "\xE2\x9B\xAA"      // U+26EA

// D_EMOJI_MOSQUE
//   constant: U+1F54C, mosque, in UTF-8.
#define D_EMOJI_MOSQUE                           "\xF0\x9F\x95\x8C"  // U+1F54C

// D_EMOJI_HINDU_TEMPLE
//   constant: U+1F6D5, hindu temple, in UTF-8.
#define D_EMOJI_HINDU_TEMPLE                     "\xF0\x9F\x9B\x95"  // U+1F6D5

// D_EMOJI_SYNAGOGUE
//   constant: U+1F54D, synagogue, in UTF-8.
#define D_EMOJI_SYNAGOGUE                        "\xF0\x9F\x95\x8D"  // U+1F54D
// geographic features

// D_EMOJI_CITYSCAPE
//   constant: U+1F3D9, cityscape, in UTF-8.
#define D_EMOJI_CITYSCAPE                        "\xF0\x9F\x8F\x99"  // U+1F3D9

// D_EMOJI_CITYSCAPE_AT_DUSK
//   constant: U+1F306, cityscape at dusk, in UTF-8.
#define D_EMOJI_CITYSCAPE_AT_DUSK                "\xF0\x9F\x8C\x86"  // U+1F306

// D_EMOJI_SUNRISE_OVER_MOUNTAINS
//   constant: U+1F304, sunrise over mountains, in UTF-8.
#define D_EMOJI_SUNRISE_OVER_MOUNTAINS           "\xF0\x9F\x8C\x84"  // U+1F304

// D_EMOJI_SUNRISE
//   constant: U+1F305, sunrise, in UTF-8.
#define D_EMOJI_SUNRISE                          "\xF0\x9F\x8C\x85"  // U+1F305

// D_EMOJI_NIGHT_WITH_STARS
//   constant: U+1F303, night with stars, in UTF-8.
#define D_EMOJI_NIGHT_WITH_STARS                 "\xF0\x9F\x8C\x83"  // U+1F303

// D_EMOJI_SUNSET
//   constant: U+1F307, sunset over buildings, in UTF-8.
#define D_EMOJI_SUNSET                           "\xF0\x9F\x8C\x87"  // U+1F307
// entertainment venues

// D_EMOJI_CIRCUS_TENT
//   constant: U+1F3AA, circus tent, in UTF-8.
#define D_EMOJI_CIRCUS_TENT                      "\xF0\x9F\x8E\xAA"  // U+1F3AA

// D_EMOJI_FERRIS_WHEEL
//   constant: U+1F3A1, ferris wheel, in UTF-8.
#define D_EMOJI_FERRIS_WHEEL                     "\xF0\x9F\x8E\xA1"  // U+1F3A1

// D_EMOJI_ROLLER_COASTER
//   constant: U+1F3A2, roller coaster, in UTF-8.
#define D_EMOJI_ROLLER_COASTER                   "\xF0\x9F\x8E\xA2"  // U+1F3A2

// D_EMOJI_CAROUSEL_HORSE
//   constant: U+1F3A0, carousel horse, in UTF-8.
#define D_EMOJI_CAROUSEL_HORSE                   "\xF0\x9F\x8E\xA0"  // U+1F3A0
// transportation hubs

// D_EMOJI_RAILWAY_TRACK
//   constant: U+1F6E4, railway track, in UTF-8.
#define D_EMOJI_RAILWAY_TRACK                    "\xF0\x9F\x9B\xA4"  // U+1F6E4

// D_EMOJI_MOTORWAY
//   constant: U+1F6E3, motorway, in UTF-8.
#define D_EMOJI_MOTORWAY                         "\xF0\x9F\x9B\xA3"  // U+1F6E3

// D_EMOJI_AIRPORT
//   constant: U+1F6EC, airplane arriving, in UTF-8.
#define D_EMOJI_AIRPORT                          "\xF0\x9F\x9B\xAC"  // U+1F6EC
// outdoor/camping

// D_EMOJI_TENT
//   constant: U+26FA, tent, in UTF-8.
#define D_EMOJI_TENT                             "\xE2\x9B\xBA"      // U+26FA

// D_EMOJI_HUT
//   constant: U+1F6D6, hut, in UTF-8.
#define D_EMOJI_HUT                              "\xF0\x9F\x9B\x96"  // U+1F6D6
// maps/navigation

// D_EMOJI_WORLD_MAP
//   constant: U+1F5FA, world map, in UTF-8.
#define D_EMOJI_WORLD_MAP                        "\xF0\x9F\x97\xBA"  // U+1F5FA

// D_EMOJI_JAPAN_MAP
//   constant: U+1F5FE, silhouette of japan, in UTF-8.
#define D_EMOJI_JAPAN_MAP                        "\xF0\x9F\x97\xBE"  // U+1F5FE

// D_EMOJI_COMPASS
//   constant: U+1F9ED, compass, in UTF-8.
#define D_EMOJI_COMPASS                          "\xF0\x9F\xA7\xAD"  // U+1F9ED
// signage/markers

// D_EMOJI_ROUND_PUSHPIN
//   constant: U+1F4CD, round pushpin, in UTF-8.
#define D_EMOJI_ROUND_PUSHPIN                    "\xF0\x9F\x93\x8D"  // U+1F4CD

// D_EMOJI_PUSHPIN
//   constant: U+1F4CC, pushpin, in UTF-8.
#define D_EMOJI_PUSHPIN                          "\xF0\x9F\x93\x8C"  // U+1F4CC

// D_EMOJI_TRIANGULAR_FLAG
//   constant: U+1F6A9, triangular flag on post, in UTF-8.
#define D_EMOJI_TRIANGULAR_FLAG                  "\xF0\x9F\x9A\xA9"  // U+1F6A9

// D_EMOJI_CROSSED_FLAGS
//   constant: U+1F38C, crossed flags, in UTF-8.
#define D_EMOJI_CROSSED_FLAGS                    "\xF0\x9F\x8E\x8C"  // U+1F38C

// D_EMOJI_BLACK_FLAG
//   constant: U+1F3F4, waving black flag, in UTF-8.
#define D_EMOJI_BLACK_FLAG                       "\xF0\x9F\x8F\xB4"  // U+1F3F4

// D_EMOJI_WHITE_FLAG
//   constant: U+1F3F3, waving white flag, in UTF-8.
#define D_EMOJI_WHITE_FLAG                       "\xF0\x9F\x8F\xB3"  // U+1F3F3
// time/schedules

// D_EMOJI_CLOCK_TWELVE
//   constant: U+1F55B, clock face twelve oclock, in UTF-8.
#define D_EMOJI_CLOCK_TWELVE                     "\xF0\x9F\x95\x9B"  // U+1F55B

// D_EMOJI_CLOCK_ONE
//   constant: U+1F550, clock face one oclock, in UTF-8.
#define D_EMOJI_CLOCK_ONE                        "\xF0\x9F\x95\x90"  // U+1F550

// D_EMOJI_CLOCK_TWO
//   constant: U+1F551, clock face two oclock, in UTF-8.
#define D_EMOJI_CLOCK_TWO                        "\xF0\x9F\x95\x91"  // U+1F551

// D_EMOJI_CLOCK_THREE
//   constant: U+1F552, clock face three oclock, in UTF-8.
#define D_EMOJI_CLOCK_THREE                      "\xF0\x9F\x95\x92"  // U+1F552

// D_EMOJI_CLOCK_FOUR
//   constant: U+1F553, clock face four oclock, in UTF-8.
#define D_EMOJI_CLOCK_FOUR                       "\xF0\x9F\x95\x93"  // U+1F553

// D_EMOJI_CLOCK_FIVE
//   constant: U+1F554, clock face five oclock, in UTF-8.
#define D_EMOJI_CLOCK_FIVE                       "\xF0\x9F\x95\x94"  // U+1F554

// D_EMOJI_CLOCK_SIX
//   constant: U+1F555, clock face six oclock, in UTF-8.
#define D_EMOJI_CLOCK_SIX                        "\xF0\x9F\x95\x95"  // U+1F555

// D_EMOJI_CLOCK_SEVEN
//   constant: U+1F556, clock face seven oclock, in UTF-8.
#define D_EMOJI_CLOCK_SEVEN                      "\xF0\x9F\x95\x96"  // U+1F556

// D_EMOJI_CLOCK_EIGHT
//   constant: U+1F557, clock face eight oclock, in UTF-8.
#define D_EMOJI_CLOCK_EIGHT                      "\xF0\x9F\x95\x97"  // U+1F557

// D_EMOJI_CLOCK_NINE
//   constant: U+1F558, clock face nine oclock, in UTF-8.
#define D_EMOJI_CLOCK_NINE                       "\xF0\x9F\x95\x98"  // U+1F558

// D_EMOJI_CLOCK_TEN
//   constant: U+1F559, clock face ten oclock, in UTF-8.
#define D_EMOJI_CLOCK_TEN                        "\xF0\x9F\x95\x99"  // U+1F559

// D_EMOJI_CLOCK_ELEVEN
//   constant: U+1F55A, clock face eleven oclock, in UTF-8.
#define D_EMOJI_CLOCK_ELEVEN                     "\xF0\x9F\x95\x9A"  // U+1F55A

// D_EMOJI_CLOCK_TWELVE_THIRTY
//   constant: U+1F567, clock face twelve-thirty, in UTF-8.
#define D_EMOJI_CLOCK_TWELVE_THIRTY              "\xF0\x9F\x95\xA7"  // U+1F567

// D_EMOJI_CLOCK_ONE_THIRTY
//   constant: U+1F55C, clock face one-thirty, in UTF-8.
#define D_EMOJI_CLOCK_ONE_THIRTY                 "\xF0\x9F\x95\x9C"  // U+1F55C

// D_EMOJI_CLOCK_TWO_THIRTY
//   constant: U+1F55D, clock face two-thirty, in UTF-8.
#define D_EMOJI_CLOCK_TWO_THIRTY                 "\xF0\x9F\x95\x9D"  // U+1F55D

// D_EMOJI_CLOCK_THREE_THIRTY
//   constant: U+1F55E, clock face three-thirty, in UTF-8.
#define D_EMOJI_CLOCK_THREE_THIRTY               "\xF0\x9F\x95\x9E"  // U+1F55E

// D_EMOJI_CLOCK_FOUR_THIRTY
//   constant: U+1F55F, clock face four-thirty, in UTF-8.
#define D_EMOJI_CLOCK_FOUR_THIRTY                "\xF0\x9F\x95\x9F"  // U+1F55F

// D_EMOJI_CLOCK_FIVE_THIRTY
//   constant: U+1F560, clock face five-thirty, in UTF-8.
#define D_EMOJI_CLOCK_FIVE_THIRTY                "\xF0\x9F\x95\xA0"  // U+1F560

// D_EMOJI_CLOCK_SIX_THIRTY
//   constant: U+1F561, clock face six-thirty, in UTF-8.
#define D_EMOJI_CLOCK_SIX_THIRTY                 "\xF0\x9F\x95\xA1"  // U+1F561

// D_EMOJI_CLOCK_SEVEN_THIRTY
//   constant: U+1F562, clock face seven-thirty, in UTF-8.
#define D_EMOJI_CLOCK_SEVEN_THIRTY               "\xF0\x9F\x95\xA2"  // U+1F562

// D_EMOJI_CLOCK_EIGHT_THIRTY
//   constant: U+1F563, clock face eight-thirty, in UTF-8.
#define D_EMOJI_CLOCK_EIGHT_THIRTY               "\xF0\x9F\x95\xA3"  // U+1F563

// D_EMOJI_CLOCK_NINE_THIRTY
//   constant: U+1F564, clock face nine-thirty, in UTF-8.
#define D_EMOJI_CLOCK_NINE_THIRTY                "\xF0\x9F\x95\xA4"  // U+1F564

// D_EMOJI_CLOCK_TEN_THIRTY
//   constant: U+1F565, clock face ten-thirty, in UTF-8.
#define D_EMOJI_CLOCK_TEN_THIRTY                 "\xF0\x9F\x95\xA5"  // U+1F565

// D_EMOJI_CLOCK_ELEVEN_THIRTY
//   constant: U+1F566, clock face eleven-thirty, in UTF-8.
#define D_EMOJI_CLOCK_ELEVEN_THIRTY              "\xF0\x9F\x95\xA6"  // U+1F566
// weather symbols

// D_EMOJI_THERMOMETER
//   constant: U+1F321, thermometer, in UTF-8.
#define D_EMOJI_THERMOMETER                      "\xF0\x9F\x8C\xA1"  // U+1F321

// D_EMOJI_BEACH_WITH_UMBRELLA
//   constant: U+1F3D6, beach with umbrella, in UTF-8.
#define D_EMOJI_BEACH_WITH_UMBRELLA              "\xF0\x9F\x8F\x96"  // U+1F3D6
// international/cultural

// D_EMOJI_KAABA
//   constant: U+1F54B, kaaba, in UTF-8.
#define D_EMOJI_KAABA                            "\xF0\x9F\x95\x8B"  // U+1F54B

// D_EMOJI_FOUNTAIN
//   constant: U+26F2, fountain, in UTF-8.
#define D_EMOJI_FOUNTAIN                         "\xE2\x9B\xB2"      // U+26F2

// D_EMOJI_SHINTO_SHRINE
//   constant: U+26E9, shinto shrine, in UTF-8.
#define D_EMOJI_SHINTO_SHRINE                    "\xE2\x9B\xA9"      // U+26E9
// travel documents/currency

// D_EMOJI_PASSPORT_CONTROL
//   constant: U+1F6C2, passport control, in UTF-8.
#define D_EMOJI_PASSPORT_CONTROL                 "\xF0\x9F\x9B\x82"  // U+1F6C2

// D_EMOJI_CUSTOMS
//   constant: U+1F6C3, customs, in UTF-8.
#define D_EMOJI_CUSTOMS                          "\xF0\x9F\x9B\x83"  // U+1F6C3

// D_EMOJI_BAGGAGE_CLAIM
//   constant: U+1F6C4, baggage claim, in UTF-8.
#define D_EMOJI_BAGGAGE_CLAIM                    "\xF0\x9F\x9B\x84"  // U+1F6C4

// D_EMOJI_LEFT_LUGGAGE
//   constant: U+1F6C5, left luggage, in UTF-8.
#define D_EMOJI_LEFT_LUGGAGE                     "\xF0\x9F\x9B\x85"  // U+1F6C5
// accommodation

// D_EMOJI_CLASSICAL_BUILDING
//   constant: U+1F3DB, classical building, in UTF-8.
#define D_EMOJI_CLASSICAL_BUILDING               "\xF0\x9F\x8F\x9B"  // U+1F3DB

// D_EMOJI_DERELICT_HOUSE
//   constant: U+1F3DA, derelict house building, in UTF-8.
#define D_EMOJI_DERELICT_HOUSE                   "\xF0\x9F\x8F\x9A"  // U+1F3DA
// modern buildings

// D_EMOJI_BUILDING_CONSTRUCTION
//   constant: U+1F3D7, building construction, in UTF-8.
#define D_EMOJI_BUILDING_CONSTRUCTION            "\xF0\x9F\x8F\x97"  // U+1F3D7

// D_EMOJI_HOUSES
//   constant: U+1F3D8, house buildings, in UTF-8.
#define D_EMOJI_HOUSES                           "\xF0\x9F\x8F\x98"  // U+1F3D8


//==============================================================================
// 11. OBJECTS
//==============================================================================

// household items

// D_EMOJI_OBJECT_BATHTUB
//   constant: U+1F6C1, bathtub, in UTF-8.
#define D_EMOJI_OBJECT_BATHTUB                   "\xF0\x9F\x9B\x81"  // U+1F6C1

// D_EMOJI_OBJECT_BED
//   constant: U+1F6CF, bed, in UTF-8.
#define D_EMOJI_OBJECT_BED                       "\xF0\x9F\x9B\x8F"  // U+1F6CF

// D_EMOJI_OBJECT_COUCH_AND_LAMP
//   constant: U+1F6CB, couch and lamp, in UTF-8.
#define D_EMOJI_OBJECT_COUCH_AND_LAMP            "\xF0\x9F\x9B\x8B"  // U+1F6CB

// D_EMOJI_OBJECT_CHAIR
//   constant: U+1FA91, chair, in UTF-8.
#define D_EMOJI_OBJECT_CHAIR                     "\xF0\x9F\xAA\x91"  // U+1FA91

// D_EMOJI_OBJECT_TOILET
//   constant: U+1F6BD, toilet, in UTF-8.
#define D_EMOJI_OBJECT_TOILET                    "\xF0\x9F\x9A\xBD"  // U+1F6BD

// D_EMOJI_OBJECT_SHOWER
//   constant: U+1F6BF, shower, in UTF-8.
#define D_EMOJI_OBJECT_SHOWER                    "\xF0\x9F\x9A\xBF"  // U+1F6BF

// D_EMOJI_OBJECT_DOOR
//   constant: U+1F6AA, door, in UTF-8.
#define D_EMOJI_OBJECT_DOOR                      "\xF0\x9F\x9A\xAA"  // U+1F6AA

// D_EMOJI_OBJECT_WINDOW
//   constant: U+1FA9F, window, in UTF-8.
#define D_EMOJI_OBJECT_WINDOW                    "\xF0\x9F\xAA\x9F"  // U+1FA9F

// D_EMOJI_OBJECT_MIRROR
//   constant: U+1FA9E, mirror, in UTF-8.
#define D_EMOJI_OBJECT_MIRROR                    "\xF0\x9F\xAA\x9E"  // U+1FA9E

// D_EMOJI_OBJECT_BASKET
//   constant: U+1F9FA, basket, in UTF-8.
#define D_EMOJI_OBJECT_BASKET                    "\xF0\x9F\xA7\xBA"  // U+1F9FA

// D_EMOJI_OBJECT_BROOM
//   constant: U+1F9F9, broom, in UTF-8.
#define D_EMOJI_OBJECT_BROOM                     "\xF0\x9F\xA7\xB9"  // U+1F9F9

// D_EMOJI_OBJECT_SOAP
//   constant: U+1F9FC, bar of soap, in UTF-8.
#define D_EMOJI_OBJECT_SOAP                      "\xF0\x9F\xA7\xBC"  // U+1F9FC

// D_EMOJI_OBJECT_SPONGE
//   constant: U+1F9FD, sponge, in UTF-8.
#define D_EMOJI_OBJECT_SPONGE                    "\xF0\x9F\xA7\xBD"  // U+1F9FD
// tools/hardware

// D_EMOJI_OBJECT_HAMMER
//   constant: U+1F528, hammer, in UTF-8.
#define D_EMOJI_OBJECT_HAMMER                    "\xF0\x9F\x94\xA8"  // U+1F528

// D_EMOJI_OBJECT_PICK
//   constant: U+26CF, pick, in UTF-8.
#define D_EMOJI_OBJECT_PICK                      "\xE2\x9B\x8F"      // U+26CF

// D_EMOJI_OBJECT_HAMMER_AND_PICK
//   constant: U+2692, hammer and pick, in UTF-8.
#define D_EMOJI_OBJECT_HAMMER_AND_PICK           "\xE2\x9A\x92"      // U+2692

// D_EMOJI_OBJECT_HAMMER_AND_WRENCH
//   constant: U+1F6E0, hammer and wrench, in UTF-8.
#define D_EMOJI_OBJECT_HAMMER_AND_WRENCH         "\xF0\x9F\x9B\xA0"  // U+1F6E0

// D_EMOJI_OBJECT_DAGGER
//   constant: U+1F5E1, dagger knife, in UTF-8.
#define D_EMOJI_OBJECT_DAGGER                    "\xF0\x9F\x97\xA1"  // U+1F5E1

// D_EMOJI_OBJECT_CROSSED_SWORDS
//   constant: U+2694, crossed swords, in UTF-8.
#define D_EMOJI_OBJECT_CROSSED_SWORDS            "\xE2\x9A\x94"      // U+2694

// D_EMOJI_OBJECT_PISTOL
//   constant: U+1F52B, pistol, in UTF-8.
#define D_EMOJI_OBJECT_PISTOL                    "\xF0\x9F\x94\xAB"  // U+1F52B

// D_EMOJI_OBJECT_BOW_AND_ARROW_TOOL
//   constant: U+1F3F9, bow and arrow, in UTF-8.
#define D_EMOJI_OBJECT_BOW_AND_ARROW_TOOL        "\xF0\x9F\x8F\xB9"  // U+1F3F9

// D_EMOJI_OBJECT_SHIELD
//   constant: U+1F6E1, shield, in UTF-8.
#define D_EMOJI_OBJECT_SHIELD                    "\xF0\x9F\x9B\xA1"  // U+1F6E1

// D_EMOJI_OBJECT_WRENCH
//   constant: U+1F527, wrench, in UTF-8.
#define D_EMOJI_OBJECT_WRENCH                    "\xF0\x9F\x94\xA7"  // U+1F527

// D_EMOJI_OBJECT_NUT_AND_BOLT
//   constant: U+1F529, nut and bolt, in UTF-8.
#define D_EMOJI_OBJECT_NUT_AND_BOLT              "\xF0\x9F\x94\xA9"  // U+1F529

// D_EMOJI_OBJECT_GEAR
//   constant: U+2699, gear, in UTF-8.
#define D_EMOJI_OBJECT_GEAR                      "\xE2\x9A\x99"      // U+2699

// D_EMOJI_OBJECT_CLAMP
//   constant: U+1F5DC, compression, in UTF-8.
#define D_EMOJI_OBJECT_CLAMP                     "\xF0\x9F\x97\x9C"  // U+1F5DC

// D_EMOJI_OBJECT_BALANCE_SCALE
//   constant: U+2696, scales, in UTF-8.
#define D_EMOJI_OBJECT_BALANCE_SCALE             "\xE2\x9A\x96"      // U+2696

// D_EMOJI_OBJECT_TREASURE_CHEST
//   constant: U+1FA8E, treasure chest, in UTF-8 (Unicode 17.0).
#define D_EMOJI_OBJECT_TREASURE_CHEST            "\xF0\x9F\xAA\x8E"  // U+1FA8E
// technology/electronics

// D_EMOJI_OBJECT_MOBILE_PHONE
//   constant: U+1F4F1, mobile phone, in UTF-8.
#define D_EMOJI_OBJECT_MOBILE_PHONE              "\xF0\x9F\x93\xB1"  // U+1F4F1

// D_EMOJI_OBJECT_TELEPHONE
//   constant: U+260E, black telephone, in UTF-8.
#define D_EMOJI_OBJECT_TELEPHONE                 "\xE2\x98\x8E"      // U+260E

// D_EMOJI_OBJECT_TELEPHONE_RECEIVER
//   constant: U+1F4DE, telephone receiver, in UTF-8.
#define D_EMOJI_OBJECT_TELEPHONE_RECEIVER        "\xF0\x9F\x93\x9E"  // U+1F4DE

// D_EMOJI_OBJECT_PAGER
//   constant: U+1F4DF, pager, in UTF-8.
#define D_EMOJI_OBJECT_PAGER                     "\xF0\x9F\x93\x9F"  // U+1F4DF

// D_EMOJI_OBJECT_FAX_MACHINE
//   constant: U+1F4E0, fax machine, in UTF-8.
#define D_EMOJI_OBJECT_FAX_MACHINE               "\xF0\x9F\x93\xA0"  // U+1F4E0

// D_EMOJI_OBJECT_BATTERY
//   constant: U+1F50B, battery, in UTF-8.
#define D_EMOJI_OBJECT_BATTERY                   "\xF0\x9F\x94\x8B"  // U+1F50B

// D_EMOJI_OBJECT_ELECTRIC_PLUG
//   constant: U+1F50C, electric plug, in UTF-8.
#define D_EMOJI_OBJECT_ELECTRIC_PLUG             "\xF0\x9F\x94\x8C"  // U+1F50C

// D_EMOJI_OBJECT_LAPTOP_COMPUTER
//   constant: U+1F4BB, personal computer, in UTF-8.
#define D_EMOJI_OBJECT_LAPTOP_COMPUTER           "\xF0\x9F\x92\xBB"  // U+1F4BB

// D_EMOJI_OBJECT_DESKTOP_COMPUTER
//   constant: U+1F5A5, desktop computer, in UTF-8.
#define D_EMOJI_OBJECT_DESKTOP_COMPUTER          "\xF0\x9F\x96\xA5"  // U+1F5A5

// D_EMOJI_OBJECT_PRINTER
//   constant: U+1F5A8, printer, in UTF-8.
#define D_EMOJI_OBJECT_PRINTER                   "\xF0\x9F\x96\xA8"  // U+1F5A8

// D_EMOJI_OBJECT_KEYBOARD
//   constant: U+2328, keyboard, in UTF-8.
#define D_EMOJI_OBJECT_KEYBOARD                  "\xE2\x8C\xA8"      // U+2328

// D_EMOJI_OBJECT_COMPUTER_MOUSE
//   constant: U+1F5B1, three button mouse, in UTF-8.
#define D_EMOJI_OBJECT_COMPUTER_MOUSE            "\xF0\x9F\x96\xB1"  // U+1F5B1

// D_EMOJI_OBJECT_TRACKBALL
//   constant: U+1F5B2, trackball, in UTF-8.
#define D_EMOJI_OBJECT_TRACKBALL                 "\xF0\x9F\x96\xB2"  // U+1F5B2

// D_EMOJI_OBJECT_JOYSTICK
//   constant: U+1F579, joystick, in UTF-8.
#define D_EMOJI_OBJECT_JOYSTICK                  "\xF0\x9F\x95\xB9"  // U+1F579

// D_EMOJI_OBJECT_COMPUTER_DISK
//   constant: U+1F4BD, minidisc, in UTF-8.
#define D_EMOJI_OBJECT_COMPUTER_DISK             "\xF0\x9F\x92\xBD"  // U+1F4BD

// D_EMOJI_OBJECT_FLOPPY_DISK
//   constant: U+1F4BE, floppy disk, in UTF-8.
#define D_EMOJI_OBJECT_FLOPPY_DISK               "\xF0\x9F\x92\xBE"  // U+1F4BE

// D_EMOJI_OBJECT_OPTICAL_DISK
//   constant: U+1F4BF, optical disc, in UTF-8.
#define D_EMOJI_OBJECT_OPTICAL_DISK              "\xF0\x9F\x92\xBF"  // U+1F4BF

// D_EMOJI_OBJECT_DVD
//   constant: U+1F4C0, dvd, in UTF-8.
#define D_EMOJI_OBJECT_DVD                       "\xF0\x9F\x93\x80"  // U+1F4C0

// D_EMOJI_OBJECT_CAMERA
//   constant: U+1F4F7, camera, in UTF-8.
#define D_EMOJI_OBJECT_CAMERA                    "\xF0\x9F\x93\xB7"  // U+1F4F7

// D_EMOJI_OBJECT_CAMERA_WITH_FLASH
//   constant: U+1F4F8, camera with flash, in UTF-8.
#define D_EMOJI_OBJECT_CAMERA_WITH_FLASH         "\xF0\x9F\x93\xB8"  // U+1F4F8

// D_EMOJI_OBJECT_VIDEO_CAMERA
//   constant: U+1F4F9, video camera, in UTF-8.
#define D_EMOJI_OBJECT_VIDEO_CAMERA              "\xF0\x9F\x93\xB9"  // U+1F4F9

// D_EMOJI_OBJECT_MOVIE_CAMERA
//   constant: U+1F3A5, movie camera, in UTF-8.
#define D_EMOJI_OBJECT_MOVIE_CAMERA              "\xF0\x9F\x8E\xA5"  // U+1F3A5

// D_EMOJI_OBJECT_FILM_PROJECTOR
//   constant: U+1F4FD, film projector, in UTF-8.
#define D_EMOJI_OBJECT_FILM_PROJECTOR            "\xF0\x9F\x93\xBD"  // U+1F4FD

// D_EMOJI_OBJECT_TELEVISION
//   constant: U+1F4FA, television, in UTF-8.
#define D_EMOJI_OBJECT_TELEVISION                "\xF0\x9F\x93\xBA"  // U+1F4FA
// office supplies

// D_EMOJI_OBJECT_MEMO
//   constant: U+1F4DD, memo, in UTF-8.
#define D_EMOJI_OBJECT_MEMO                      "\xF0\x9F\x93\x9D"  // U+1F4DD

// D_EMOJI_OBJECT_PENCIL
//   constant: U+270F, pencil, in UTF-8.
#define D_EMOJI_OBJECT_PENCIL                    "\xE2\x9C\x8F"      // U+270F

// D_EMOJI_OBJECT_BLACK_NIB
//   constant: U+2712, black nib, in UTF-8.
#define D_EMOJI_OBJECT_BLACK_NIB                 "\xE2\x9C\x92"      // U+2712

// D_EMOJI_OBJECT_FOUNTAIN_PEN
//   constant: U+1F58B, lower left fountain pen, in UTF-8.
#define D_EMOJI_OBJECT_FOUNTAIN_PEN              "\xF0\x9F\x96\x8B"  // U+1F58B

// D_EMOJI_OBJECT_PEN
//   constant: U+1F58A, lower left ballpoint pen, in UTF-8.
#define D_EMOJI_OBJECT_PEN                       "\xF0\x9F\x96\x8A"  // U+1F58A

// D_EMOJI_OBJECT_PAINTBRUSH
//   constant: U+1F58C, lower left paintbrush, in UTF-8.
#define D_EMOJI_OBJECT_PAINTBRUSH                "\xF0\x9F\x96\x8C"  // U+1F58C

// D_EMOJI_OBJECT_CRAYON
//   constant: U+1F58D, lower left crayon, in UTF-8.
#define D_EMOJI_OBJECT_CRAYON                    "\xF0\x9F\x96\x8D"  // U+1F58D

// D_EMOJI_OBJECT_BRIEFCASE
//   constant: U+1F4BC, briefcase, in UTF-8.
#define D_EMOJI_OBJECT_BRIEFCASE                 "\xF0\x9F\x92\xBC"  // U+1F4BC

// D_EMOJI_OBJECT_FILE_CABINET
//   constant: U+1F5C4, file cabinet, in UTF-8.
#define D_EMOJI_OBJECT_FILE_CABINET              "\xF0\x9F\x97\x84"  // U+1F5C4

// D_EMOJI_OBJECT_WASTEBASKET
//   constant: U+1F5D1, wastebasket, in UTF-8.
#define D_EMOJI_OBJECT_WASTEBASKET               "\xF0\x9F\x97\x91"  // U+1F5D1

// D_EMOJI_OBJECT_LOCKED
//   constant: U+1F512, lock, in UTF-8.
#define D_EMOJI_OBJECT_LOCKED                    "\xF0\x9F\x94\x92"  // U+1F512

// D_EMOJI_OBJECT_UNLOCKED
//   constant: U+1F513, open lock, in UTF-8.
#define D_EMOJI_OBJECT_UNLOCKED                  "\xF0\x9F\x94\x93"  // U+1F513

// D_EMOJI_OBJECT_LOCKED_WITH_PEN
//   constant: U+1F50F, lock with ink pen, in UTF-8.
#define D_EMOJI_OBJECT_LOCKED_WITH_PEN           "\xF0\x9F\x94\x8F"  // U+1F50F

// D_EMOJI_OBJECT_LOCKED_WITH_KEY
//   constant: U+1F510, closed lock with key, in UTF-8.
#define D_EMOJI_OBJECT_LOCKED_WITH_KEY           "\xF0\x9F\x94\x90"  // U+1F510

// D_EMOJI_OBJECT_KEY
//   constant: U+1F511, key, in UTF-8.
#define D_EMOJI_OBJECT_KEY                       "\xF0\x9F\x94\x91"  // U+1F511

// D_EMOJI_OBJECT_OLD_KEY
//   constant: U+1F5DD, old key, in UTF-8.
#define D_EMOJI_OBJECT_OLD_KEY                   "\xF0\x9F\x97\x9D"  // U+1F5DD
// personal items/accessories

// D_EMOJI_OBJECT_EYEGLASSES
//   constant: U+1F453, eyeglasses, in UTF-8.
#define D_EMOJI_OBJECT_EYEGLASSES                "\xF0\x9F\x91\x93"  // U+1F453

// D_EMOJI_OBJECT_DARK_SUNGLASSES
//   constant: U+1F576, dark sunglasses, in UTF-8.
#define D_EMOJI_OBJECT_DARK_SUNGLASSES           "\xF0\x9F\x95\xB6"  // U+1F576

// D_EMOJI_OBJECT_NECKTIE
//   constant: U+1F454, necktie, in UTF-8.
#define D_EMOJI_OBJECT_NECKTIE                   "\xF0\x9F\x91\x94"  // U+1F454

// D_EMOJI_OBJECT_T_SHIRT
//   constant: U+1F455, t-shirt, in UTF-8.
#define D_EMOJI_OBJECT_T_SHIRT                   "\xF0\x9F\x91\x95"  // U+1F455

// D_EMOJI_OBJECT_JEANS
//   constant: U+1F456, jeans, in UTF-8.
#define D_EMOJI_OBJECT_JEANS                     "\xF0\x9F\x91\x96"  // U+1F456

// D_EMOJI_OBJECT_DRESS
//   constant: U+1F457, dress, in UTF-8.
#define D_EMOJI_OBJECT_DRESS                     "\xF0\x9F\x91\x97"  // U+1F457

// D_EMOJI_OBJECT_KIMONO
//   constant: U+1F458, kimono, in UTF-8.
#define D_EMOJI_OBJECT_KIMONO                    "\xF0\x9F\x91\x98"  // U+1F458

// D_EMOJI_OBJECT_BIKINI
//   constant: U+1F459, bikini, in UTF-8.
#define D_EMOJI_OBJECT_BIKINI                    "\xF0\x9F\x91\x99"  // U+1F459

// D_EMOJI_OBJECT_WOMANS_CLOTHES
//   constant: U+1F45A, womans clothes, in UTF-8.
#define D_EMOJI_OBJECT_WOMANS_CLOTHES            "\xF0\x9F\x91\x9A"  // U+1F45A

// D_EMOJI_OBJECT_PURSE
//   constant: U+1F45B, purse, in UTF-8.
#define D_EMOJI_OBJECT_PURSE                     "\xF0\x9F\x91\x9B"  // U+1F45B

// D_EMOJI_OBJECT_HANDBAG
//   constant: U+1F45C, handbag, in UTF-8.
#define D_EMOJI_OBJECT_HANDBAG                   "\xF0\x9F\x91\x9C"  // U+1F45C

// D_EMOJI_OBJECT_POUCH
//   constant: U+1F45D, pouch, in UTF-8.
#define D_EMOJI_OBJECT_POUCH                     "\xF0\x9F\x91\x9D"  // U+1F45D

// D_EMOJI_OBJECT_SHOPPING_BAGS
//   constant: U+1F6CD, shopping bags, in UTF-8.
#define D_EMOJI_OBJECT_SHOPPING_BAGS             "\xF0\x9F\x9B\x8D"  // U+1F6CD

// D_EMOJI_OBJECT_SCHOOL_BACKPACK
//   constant: U+1F392, school satchel, in UTF-8.
#define D_EMOJI_OBJECT_SCHOOL_BACKPACK           "\xF0\x9F\x8E\x92"  // U+1F392

// D_EMOJI_OBJECT_MANS_SHOE
//   constant: U+1F45E, mans shoe, in UTF-8.
#define D_EMOJI_OBJECT_MANS_SHOE                 "\xF0\x9F\x91\x9E"  // U+1F45E

// D_EMOJI_OBJECT_ATHLETIC_SHOE
//   constant: U+1F45F, athletic shoe, in UTF-8.
#define D_EMOJI_OBJECT_ATHLETIC_SHOE             "\xF0\x9F\x91\x9F"  // U+1F45F

// D_EMOJI_OBJECT_HIGH_HEELED_SHOE
//   constant: U+1F460, high-heeled shoe, in UTF-8.
#define D_EMOJI_OBJECT_HIGH_HEELED_SHOE          "\xF0\x9F\x91\xA0"  // U+1F460

// D_EMOJI_OBJECT_WOMANS_SANDAL
//   constant: U+1F461, womans sandal, in UTF-8.
#define D_EMOJI_OBJECT_WOMANS_SANDAL             "\xF0\x9F\x91\xA1"  // U+1F461

// D_EMOJI_OBJECT_WOMANS_BOOT
//   constant: U+1F462, womans boots, in UTF-8.
#define D_EMOJI_OBJECT_WOMANS_BOOT               "\xF0\x9F\x91\xA2"  // U+1F462

// D_EMOJI_OBJECT_CROWN
//   constant: U+1F451, crown, in UTF-8.
#define D_EMOJI_OBJECT_CROWN                     "\xF0\x9F\x91\x91"  // U+1F451

// D_EMOJI_OBJECT_WOMANS_HAT
//   constant: U+1F452, womans hat, in UTF-8.
#define D_EMOJI_OBJECT_WOMANS_HAT                "\xF0\x9F\x91\x92"  // U+1F452

// D_EMOJI_OBJECT_TOP_HAT
//   constant: U+1F3A9, top hat, in UTF-8.
#define D_EMOJI_OBJECT_TOP_HAT                   "\xF0\x9F\x8E\xA9"  // U+1F3A9

// D_EMOJI_OBJECT_GRADUATION_CAP
//   constant: U+1F393, graduation cap, in UTF-8.
#define D_EMOJI_OBJECT_GRADUATION_CAP            "\xF0\x9F\x8E\x93"  // U+1F393
//    (needed for ballet dancer sequence)

// D_EMOJI_OBJECT_BALLET_SHOES
//   constant: U+1FA70, ballet shoes, in UTF-8.
#define D_EMOJI_OBJECT_BALLET_SHOES              "\xF0\x9F\xA9\xB0"  // U+1FA70
// medical/healthcare

// D_EMOJI_OBJECT_PILL
//   constant: U+1F48A, pill, in UTF-8.
#define D_EMOJI_OBJECT_PILL                      "\xF0\x9F\x92\x8A"  // U+1F48A

// D_EMOJI_OBJECT_SYRINGE
//   constant: U+1F489, syringe, in UTF-8.
#define D_EMOJI_OBJECT_SYRINGE                   "\xF0\x9F\x92\x89"  // U+1F489

// D_EMOJI_OBJECT_THERMOMETER_MEDICAL
//   constant: U+1F321, thermometer, in UTF-8.
#define D_EMOJI_OBJECT_THERMOMETER_MEDICAL       "\xF0\x9F\x8C\xA1"  // U+1F321

// D_EMOJI_OBJECT_ADHESIVE_BANDAGE
//   constant: U+1FA79, adhesive bandage, in UTF-8.
#define D_EMOJI_OBJECT_ADHESIVE_BANDAGE          "\xF0\x9F\xA9\xB9"  // U+1FA79

// D_EMOJI_OBJECT_STETHOSCOPE
//   constant: U+1FA7A, stethoscope, in UTF-8.
#define D_EMOJI_OBJECT_STETHOSCOPE               "\xF0\x9F\xA9\xBA"  // U+1FA7A
// lighting

// D_EMOJI_OBJECT_ELECTRIC_LIGHT_BULB
//   constant: U+1F4A1, electric light bulb, in UTF-8.
#define D_EMOJI_OBJECT_ELECTRIC_LIGHT_BULB       "\xF0\x9F\x92\xA1"  // U+1F4A1

// D_EMOJI_OBJECT_FLASHLIGHT
//   constant: U+1F526, electric torch, in UTF-8.
#define D_EMOJI_OBJECT_FLASHLIGHT                "\xF0\x9F\x94\xA6"  // U+1F526

// D_EMOJI_OBJECT_CANDLE
//   constant: U+1F56F, candle, in UTF-8.
#define D_EMOJI_OBJECT_CANDLE                    "\xF0\x9F\x95\xAF"  // U+1F56F

// D_EMOJI_OBJECT_FIRE_EXTINGUISHER
//   constant: U+1F9EF, fire extinguisher, in UTF-8.
#define D_EMOJI_OBJECT_FIRE_EXTINGUISHER         "\xF0\x9F\xA7\xAF"  // U+1F9EF
// books/media

// D_EMOJI_OBJECT_BOOKMARK_TABS
//   constant: U+1F4D1, bookmark tabs, in UTF-8.
#define D_EMOJI_OBJECT_BOOKMARK_TABS             "\xF0\x9F\x93\x91"  // U+1F4D1

// D_EMOJI_OBJECT_BOOK_LEDGER
//   constant: U+1F4D2, ledger, in UTF-8.
#define D_EMOJI_OBJECT_BOOK_LEDGER               "\xF0\x9F\x93\x92"  // U+1F4D2

// D_EMOJI_OBJECT_NOTEBOOK
//   constant: U+1F4D3, notebook, in UTF-8.
#define D_EMOJI_OBJECT_NOTEBOOK                  "\xF0\x9F\x93\x93"  // U+1F4D3

// D_EMOJI_OBJECT_NOTEBOOK_DECORATIVE_COVER
//   constant: U+1F4D4, notebook with decorative cover, in UTF-8.
#define D_EMOJI_OBJECT_NOTEBOOK_DECORATIVE_COVER "\xF0\x9F\x93\x94"  // U+1F4D4

// D_EMOJI_OBJECT_BOOK_CLOSED
//   constant: U+1F4D5, closed book, in UTF-8.
#define D_EMOJI_OBJECT_BOOK_CLOSED               "\xF0\x9F\x93\x95"  // U+1F4D5

// D_EMOJI_OBJECT_BOOK
//   constant: U+1F4D6, open book, in UTF-8.
#define D_EMOJI_OBJECT_BOOK                      "\xF0\x9F\x93\x96"  // U+1F4D6

// D_EMOJI_OBJECT_BOOK_GREEN
//   constant: U+1F4D7, green book, in UTF-8.
#define D_EMOJI_OBJECT_BOOK_GREEN                "\xF0\x9F\x93\x97"  // U+1F4D7

// D_EMOJI_OBJECT_BOOK_BLUE
//   constant: U+1F4D8, blue book, in UTF-8.
#define D_EMOJI_OBJECT_BOOK_BLUE                 "\xF0\x9F\x93\x98"  // U+1F4D8

// D_EMOJI_OBJECT_BOOK_ORANGE
//   constant: U+1F4D9, orange book, in UTF-8.
#define D_EMOJI_OBJECT_BOOK_ORANGE               "\xF0\x9F\x93\x99"  // U+1F4D9

// D_EMOJI_OBJECT_BOOKS
//   constant: U+1F4DA, books, in UTF-8.
#define D_EMOJI_OBJECT_BOOKS                     "\xF0\x9F\x93\x9A"  // U+1F4DA

// D_EMOJI_OBJECT_NAME_BADGE
//   constant: U+1F4DB, name badge, in UTF-8.
#define D_EMOJI_OBJECT_NAME_BADGE                "\xF0\x9F\x93\x9B"  // U+1F4DB

// D_EMOJI_OBJECT_NEWSPAPER
//   constant: U+1F4F0, newspaper, in UTF-8.
#define D_EMOJI_OBJECT_NEWSPAPER                 "\xF0\x9F\x93\xB0"  // U+1F4F0

// D_EMOJI_OBJECT_ROLLED_UP_NEWSPAPER
//   constant: U+1F5DE, rolled-up newspaper, in UTF-8.
#define D_EMOJI_OBJECT_ROLLED_UP_NEWSPAPER       "\xF0\x9F\x97\x9E"  // U+1F5DE

// D_EMOJI_OBJECT_BOOKMARK
//   constant: U+1F516, bookmark, in UTF-8.
#define D_EMOJI_OBJECT_BOOKMARK                  "\xF0\x9F\x94\x96"  // U+1F516

// D_EMOJI_OBJECT_SCROLL
//   constant: U+1F4DC, scroll, in UTF-8.
#define D_EMOJI_OBJECT_SCROLL                    "\xF0\x9F\x93\x9C"  // U+1F4DC
// games/toys

// D_EMOJI_OBJECT_GAME_DIE
//   constant: U+1F3B2, game die, in UTF-8.
#define D_EMOJI_OBJECT_GAME_DIE                  "\xF0\x9F\x8E\xB2"  // U+1F3B2

// D_EMOJI_OBJECT_JIGSAW
//   constant: U+1F9E9, jigsaw puzzle piece, in UTF-8.
#define D_EMOJI_OBJECT_JIGSAW                    "\xF0\x9F\xA7\xA9"  // U+1F9E9

// D_EMOJI_OBJECT_TEDDY_BEAR
//   constant: U+1F9F8, teddy bear, in UTF-8.
#define D_EMOJI_OBJECT_TEDDY_BEAR                "\xF0\x9F\xA7\xB8"  // U+1F9F8

// D_EMOJI_OBJECT_PLAYING_CARD_BLACK_JOKER
//   constant: U+1F0CF, playing card black joker, in UTF-8.
#define D_EMOJI_OBJECT_PLAYING_CARD_BLACK_JOKER  "\xF0\x9F\x83\x8F"  // U+1F0CF

// D_EMOJI_OBJECT_MAHJONG_TILE_RED_DRAGON
//   constant: U+1F004, mahjong tile red dragon, in UTF-8.
#define D_EMOJI_OBJECT_MAHJONG_TILE_RED_DRAGON   "\xF0\x9F\x80\x84"  // U+1F004

// D_EMOJI_OBJECT_CHESS_PAWN
//   constant: U+265F, black chess pawn, in UTF-8.
#define D_EMOJI_OBJECT_CHESS_PAWN                "\xE2\x99\x9F"      // U+265F
// money/finance

// D_EMOJI_OBJECT_MONEY_BAG
//   constant: U+1F4B0, money bag, in UTF-8.
#define D_EMOJI_OBJECT_MONEY_BAG                 "\xF0\x9F\x92\xB0"  // U+1F4B0

// D_EMOJI_OBJECT_COIN
//   constant: U+1FA99, coin, in UTF-8.
#define D_EMOJI_OBJECT_COIN                      "\xF0\x9F\xAA\x99"  // U+1FA99

// D_EMOJI_OBJECT_BANKNOTE_DOLLAR_SIGN
//   constant: U+1F4B5, banknote with dollar sign, in UTF-8.
#define D_EMOJI_OBJECT_BANKNOTE_DOLLAR_SIGN      "\xF0\x9F\x92\xB5"  // U+1F4B5

// D_EMOJI_OBJECT_BANKNOTE_YEN_SIGN
//   constant: U+1F4B4, banknote with yen sign, in UTF-8.
#define D_EMOJI_OBJECT_BANKNOTE_YEN_SIGN         "\xF0\x9F\x92\xB4"  // U+1F4B4

// D_EMOJI_OBJECT_BANKNOTE_EURO_SIGN
//   constant: U+1F4B6, banknote with euro sign, in UTF-8.
#define D_EMOJI_OBJECT_BANKNOTE_EURO_SIGN        "\xF0\x9F\x92\xB6"  // U+1F4B6

// D_EMOJI_OBJECT_BANKNOTE_POUND_SIGN
//   constant: U+1F4B7, banknote with pound sign, in UTF-8.
#define D_EMOJI_OBJECT_BANKNOTE_POUND_SIGN       "\xF0\x9F\x92\xB7"  // U+1F4B7

// D_EMOJI_OBJECT_CREDIT_CARD
//   constant: U+1F4B3, credit card, in UTF-8.
#define D_EMOJI_OBJECT_CREDIT_CARD               "\xF0\x9F\x92\xB3"  // U+1F4B3

// D_EMOJI_OBJECT_CHART_UPWARDS_TREND
//   constant: U+1F4C8, chart with upwards trend, in UTF-8.
#define D_EMOJI_OBJECT_CHART_UPWARDS_TREND       "\xF0\x9F\x93\x88"  // U+1F4C8

// D_EMOJI_OBJECT_CHART_DOWNWARDS_TREND
//   constant: U+1F4C9, chart with downwards trend, in UTF-8.
#define D_EMOJI_OBJECT_CHART_DOWNWARDS_TREND     "\xF0\x9F\x93\x89" // U+1F4C9
// containers/storage

// D_EMOJI_OBJECT_TOOLBOX
//   constant: U+1F9F0, toolbox, in UTF-8.
#define D_EMOJI_OBJECT_TOOLBOX                   "\xF0\x9F\xA7\xB0"  // U+1F9F0

// D_EMOJI_OBJECT_CARDBOARD_BOX
//   constant: U+1F4E6, package, in UTF-8.
#define D_EMOJI_OBJECT_CARDBOARD_BOX             "\xF0\x9F\x93\xA6"  // U+1F4E6
// arts/crafts

// D_EMOJI_OBJECT_ARTIST_PALETTE
//   constant: U+1F3A8, artist palette, in UTF-8.
#define D_EMOJI_OBJECT_ARTIST_PALETTE            "\xF0\x9F\x8E\xA8"  // U+1F3A8

// D_EMOJI_OBJECT_THREAD
//   constant: U+1F9F5, spool of thread, in UTF-8.
#define D_EMOJI_OBJECT_THREAD                    "\xF0\x9F\xA7\xB5"  // U+1F9F5

// D_EMOJI_OBJECT_YARN
//   constant: U+1F9F6, ball of yarn, in UTF-8.
#define D_EMOJI_OBJECT_YARN                      "\xF0\x9F\xA7\xB6"  // U+1F9F6
//

// D_EMOJI_PAGE_FACING_UP
//   constant: U+1F4C4, page facing up, in UTF-8.
#define D_EMOJI_PAGE_FACING_UP                   "\xF0\x9F\x93\x84"  // U+1F4C4

// D_EMOJI_FILE_FOLDER
//   constant: U+1F4C1, file folder, in UTF-8.
#define D_EMOJI_FILE_FOLDER                      "\xF0\x9F\x93\x81"  // U+1F4C1

// D_EMOJI_PARTY_POPPER
//   constant: U+1F389, party popper, in UTF-8.
#define D_EMOJI_PARTY_POPPER                     "\xF0\x9F\x8E\x89"  // U+1F389

// D_EMOJI_CLIPBOARD
//   constant: U+1F4CB, clipboard, in UTF-8.
#define D_EMOJI_CLIPBOARD                        "\xF0\x9F\x93\x8B"


//==============================================================================
// 12. SYMBOLS
//==============================================================================

// hearts/love

// D_EMOJI_SYMBOL_HEART_RED
//   constant: U+2764, heavy black heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_RED                 "\xE2\x9D\xA4"      // U+2764

// D_EMOJI_SYMBOL_HEART_ORANGE
//   constant: U+1F9E1, orange heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_ORANGE              "\xF0\x9F\xA7\xA1"  // U+1F9E1

// D_EMOJI_SYMBOL_HEART_YELLOW
//   constant: U+1F49B, yellow heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_YELLOW              "\xF0\x9F\x92\x9B"  // U+1F49B

// D_EMOJI_SYMBOL_HEART_GREEN
//   constant: U+1F49A, green heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_GREEN               "\xF0\x9F\x92\x9A"  // U+1F49A

// D_EMOJI_SYMBOL_HEART_BLUE
//   constant: U+1F499, blue heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_BLUE                "\xF0\x9F\x92\x99"  // U+1F499

// D_EMOJI_SYMBOL_HEART_PURPLE
//   constant: U+1F49C, purple heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_PURPLE              "\xF0\x9F\x92\x9C"  // U+1F49C

// D_EMOJI_SYMBOL_HEART_BLACK
//   constant: U+1F5A4, black heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_BLACK               "\xF0\x9F\x96\xA4"  // U+1F5A4

// D_EMOJI_SYMBOL_HEART_WHITE
//   constant: U+1F90D, white heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_WHITE               "\xF0\x9F\xA4\x8D"  // U+1F90D

// D_EMOJI_SYMBOL_HEART_BROWN
//   constant: U+1F90E, brown heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_BROWN               "\xF0\x9F\xA4\x8E"  // U+1F90E

// D_EMOJI_SYMBOL_HEART_BROKEN
//   constant: U+1F494, broken heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_BROKEN              "\xF0\x9F\x92\x94"  // U+1F494

// D_EMOJI_SYMBOL_HEART_EXCLAMATION
//   constant: U+2763, heavy heart exclamation mark ornament, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_EXCLAMATION         "\xE2\x9D\xA3"      // U+2763

// D_EMOJI_SYMBOL_HEARTS_DOUBLE
//   constant: U+1F495, two hearts, in UTF-8.
#define D_EMOJI_SYMBOL_HEARTS_DOUBLE             "\xF0\x9F\x92\x95"  // U+1F495

// D_EMOJI_SYMBOL_HEART_REVOLVING
//   constant: U+1F49E, revolving hearts, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_REVOLVING           "\xF0\x9F\x92\x9E"  // U+1F49E

// D_EMOJI_SYMBOL_HEART_BEATING
//   constant: U+1F493, beating heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_BEATING             "\xF0\x9F\x92\x93"  // U+1F493

// D_EMOJI_SYMBOL_HEART_GROWING
//   constant: U+1F497, growing heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_GROWING             "\xF0\x9F\x92\x97"  // U+1F497

// D_EMOJI_SYMBOL_HEART_SPARKLING
//   constant: U+1F496, sparkling heart, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_SPARKLING           "\xF0\x9F\x92\x96"  // U+1F496

// D_EMOJI_SYMBOL_HEART_WITH_ARROW
//   constant: U+1F498, heart with arrow, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_WITH_ARROW          "\xF0\x9F\x92\x98"  // U+1F498

// D_EMOJI_SYMBOL_HEART_WITH_RIBBON
//   constant: U+1F49D, heart with ribbon, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_WITH_RIBBON         "\xF0\x9F\x92\x9D"  // U+1F49D

// D_EMOJI_SYMBOL_HEART_DECORATION
//   constant: U+1F49F, heart decoration, in UTF-8.
#define D_EMOJI_SYMBOL_HEART_DECORATION          "\xF0\x9F\x92\x9F"  // U+1F49F
// arrows

// D_EMOJI_SYMBOL_ARROW_LEFT
//   constant: U+2B05, leftwards black arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_LEFT                "\xE2\xAC\x85"      // U+2B05

// D_EMOJI_SYMBOL_ARROW_UP
//   constant: U+2B06, upwards black arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_UP                  "\xE2\xAC\x86"      // U+2B06

// D_EMOJI_SYMBOL_ARROW_RIGHT
//   constant: U+27A1, black rightwards arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_RIGHT               "\xE2\x9E\xA1"      // U+27A1

// D_EMOJI_SYMBOL_ARROW_DOWN
//   constant: U+2B07, downwards black arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_DOWN                "\xE2\xAC\x87"      // U+2B07

// D_EMOJI_SYMBOL_ARROW_UP_LEFT
//   constant: U+2196, north west arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_UP_LEFT             "\xE2\x86\x96"      // U+2196

// D_EMOJI_SYMBOL_ARROW_UP_RIGHT
//   constant: U+2197, north east arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_UP_RIGHT            "\xE2\x86\x97"      // U+2197

// D_EMOJI_SYMBOL_ARROW_DOWN_RIGHT
//   constant: U+2198, south east arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_DOWN_RIGHT          "\xE2\x86\x98"      // U+2198

// D_EMOJI_SYMBOL_ARROW_DOWN_LEFT
//   constant: U+2199, south west arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_DOWN_LEFT           "\xE2\x86\x99"      // U+2199

// D_EMOJI_SYMBOL_ARROW_UP_DOWN
//   constant: U+2195, up down arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_UP_DOWN             "\xE2\x86\x95"      // U+2195

// D_EMOJI_SYMBOL_ARROW_LEFT_RIGHT
//   constant: U+2194, left right arrow, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_LEFT_RIGHT          "\xE2\x86\x94"      // U+2194

// D_EMOJI_SYMBOL_ARROW_CLOCKWISE
//   constant: U+1F503, clockwise downwards and upwards open circle arrows, in
// UTF-8.
#define D_EMOJI_SYMBOL_ARROW_CLOCKWISE           "\xF0\x9F\x94\x83"  // U+1F503

// D_EMOJI_SYMBOL_ARROW_COUNTERCLOCKWISE
//   constant: U+1F504, anticlockwise downwards and upwards open circle arrows,
// in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_COUNTERCLOCKWISE    "\xF0\x9F\x94\x84"  // U+1F504

// D_EMOJI_SYMBOL_ARROW_BACK
//   constant: U+1F519, back with leftwards arrow above, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_BACK                "\xF0\x9F\x94\x99"  // U+1F519

// D_EMOJI_SYMBOL_ARROW_END
//   constant: U+1F51A, end with leftwards arrow above, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_END                 "\xF0\x9F\x94\x9A"  // U+1F51A

// D_EMOJI_SYMBOL_ARROW_ON
//   constant: U+1F51B, on with exclamation mark with left right arrow above, in
// UTF-8.
#define D_EMOJI_SYMBOL_ARROW_ON                  "\xF0\x9F\x94\x9B"  // U+1F51B

// D_EMOJI_SYMBOL_ARROW_SOON
//   constant: U+1F51C, soon with rightwards arrow above, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_SOON                "\xF0\x9F\x94\x9C"  // U+1F51C

// D_EMOJI_SYMBOL_ARROW_TOP
//   constant: U+1F51D, top with upwards arrow above, in UTF-8.
#define D_EMOJI_SYMBOL_ARROW_TOP                 "\xF0\x9F\x94\x9D"  // U+1F51D
// shapes

// D_EMOJI_SHAPE_CIRCLE_RED
//   constant: U+1F534, large red circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_RED                 "\xF0\x9F\x94\xB4"  // U+1F534

// D_EMOJI_SHAPE_CIRCLE_ORANGE
//   constant: U+1F7E0, large orange circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_ORANGE              "\xF0\x9F\x9F\xA0"  // U+1F7E0

// D_EMOJI_SHAPE_CIRCLE_YELLOW
//   constant: U+1F7E1, large yellow circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_YELLOW              "\xF0\x9F\x9F\xA1"  // U+1F7E1

// D_EMOJI_SHAPE_CIRCLE_GREEN
//   constant: U+1F7E2, large green circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_GREEN               "\xF0\x9F\x9F\xA2"  // U+1F7E2

// D_EMOJI_SHAPE_CIRCLE_BLUE
//   constant: U+1F535, large blue circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_BLUE                "\xF0\x9F\x94\xB5"  // U+1F535

// D_EMOJI_SHAPE_CIRCLE_PURPLE
//   constant: U+1F7E3, large purple circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_PURPLE              "\xF0\x9F\x9F\xA3"  // U+1F7E3

// D_EMOJI_SHAPE_CIRCLE_BROWN
//   constant: U+1F7E4, large brown circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_BROWN               "\xF0\x9F\x9F\xA4"  // U+1F7E4

// D_EMOJI_SHAPE_CIRCLE_BLACK
//   constant: U+26AB, medium black circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_BLACK               "\xE2\x9A\xAB"      // U+26AB

// D_EMOJI_SHAPE_CIRCLE_WHITE
//   constant: U+26AA, medium white circle, in UTF-8.
#define D_EMOJI_SHAPE_CIRCLE_WHITE               "\xE2\x9A\xAA"      // U+26AA

// D_EMOJI_SHAPE_SQUARE_RED
//   constant: U+1F7E5, large red square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_RED                 "\xF0\x9F\x9F\xA5"  // U+1F7E5

// D_EMOJI_SHAPE_SQUARE_ORANGE
//   constant: U+1F7E7, large orange square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_ORANGE              "\xF0\x9F\x9F\xA7"  // U+1F7E7

// D_EMOJI_SHAPE_SQUARE_YELLOW
//   constant: U+1F7E8, large yellow square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_YELLOW              "\xF0\x9F\x9F\xA8"  // U+1F7E8

// D_EMOJI_SHAPE_SQUARE_GREEN
//   constant: U+1F7E9, large green square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_GREEN               "\xF0\x9F\x9F\xA9"  // U+1F7E9

// D_EMOJI_SHAPE_SQUARE_BLUE
//   constant: U+1F7E6, large blue square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_BLUE                "\xF0\x9F\x9F\xA6"  // U+1F7E6

// D_EMOJI_SHAPE_SQUARE_PURPLE
//   constant: U+1F7EA, large purple square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_PURPLE              "\xF0\x9F\x9F\xAA"  // U+1F7EA

// D_EMOJI_SHAPE_SQUARE_BROWN
//   constant: U+1F7EB, large brown square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_BROWN               "\xF0\x9F\x9F\xAB"  // U+1F7EB

// D_EMOJI_SHAPE_SQUARE_BLACK_LARGE
//   constant: U+2B1B, black large square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_BLACK_LARGE         "\xE2\xAC\x9B"      // U+2B1B

// D_EMOJI_SHAPE_SQUARE_WHITE_LARGE
//   constant: U+2B1C, white large square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_WHITE_LARGE         "\xE2\xAC\x9C"      // U+2B1C

// D_EMOJI_SHAPE_SQUARE_BLACK_MEDIUM
//   constant: U+25FC, black medium square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_BLACK_MEDIUM        "\xE2\x97\xBC"      // U+25FC

// D_EMOJI_SHAPE_SQUARE_WHITE_MEDIUM
//   constant: U+25FB, white medium square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_WHITE_MEDIUM        "\xE2\x97\xBB"      // U+25FB

// D_EMOJI_SHAPE_SQUARE_BLACK_SMALL
//   constant: U+25AA, black small square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_BLACK_SMALL         "\xE2\x96\xAA"      // U+25AA

// D_EMOJI_SHAPE_SQUARE_WHITE_SMALL
//   constant: U+25AB, white small square, in UTF-8.
#define D_EMOJI_SHAPE_SQUARE_WHITE_SMALL         "\xE2\x96\xAB"      // U+25AB

// D_EMOJI_SHAPE_DIAMOND_WITH_A_DOT
//   constant: U+1F4A0, diamond shape with a dot inside, in UTF-8.
#define D_EMOJI_SHAPE_DIAMOND_WITH_A_DOT         "\xF0\x9F\x92\xA0"  // U+1F4A0

// D_EMOJI_SHAPE_BUTTON_RADIO
//   constant: U+1F518, radio button, in UTF-8.
#define D_EMOJI_SHAPE_BUTTON_RADIO               "\xF0\x9F\x94\x98"  // U+1F518

// D_EMOJI_SHAPE_BUTTON_WHITE_SQUARE
//   constant: U+1F533, white square button, in UTF-8.
#define D_EMOJI_SHAPE_BUTTON_WHITE_SQUARE        "\xF0\x9F\x94\xB3"  // U+1F533

// D_EMOJI_SHAPE_BUTTON_BLACK_SQUARE
//   constant: U+1F532, black square button, in UTF-8.
#define D_EMOJI_SHAPE_BUTTON_BLACK_SQUARE        "\xF0\x9F\x94\xB2"  // U+1F532
// mathematical

// D_EMOJI_MATH_HEAVY_PLUS_SIGN
//   constant: U+2795, heavy plus sign, in UTF-8.
#define D_EMOJI_MATH_HEAVY_PLUS_SIGN             "\xE2\x9E\x95"      // U+2795

// D_EMOJI_MATH_HEAVY_MINUS_SIGN
//   constant: U+2796, heavy minus sign, in UTF-8.
#define D_EMOJI_MATH_HEAVY_MINUS_SIGN            "\xE2\x9E\x96"      // U+2796

// D_EMOJI_MATH_HEAVY_MULTIPLICATION_X
//   constant: U+2716, heavy multiplication x, in UTF-8.
#define D_EMOJI_MATH_HEAVY_MULTIPLICATION_X      "\xE2\x9C\x96"      // U+2716

// D_EMOJI_MATH_HEAVY_DIVISION_SIGN
//   constant: U+2797, heavy division sign, in UTF-8.
#define D_EMOJI_MATH_HEAVY_DIVISION_SIGN         "\xE2\x9E\x97"      // U+2797

// D_EMOJI_MATH_INFINITY
//   constant: U+267E, permanent paper sign, in UTF-8.
#define D_EMOJI_MATH_INFINITY                    "\xE2\x99\xBE"      // U+267E
// punctuation/symbols

// D_EMOJI_PUNCTUATION_BANGBANG
//   constant: U+203C, double exclamation mark, in UTF-8.
#define D_EMOJI_PUNCTUATION_BANGBANG             "\xE2\x80\xBC"      // U+203C

// D_EMOJI_PUNCTUATION_INTERROBANG
//   constant: U+2049, exclamation question mark, in UTF-8.
#define D_EMOJI_PUNCTUATION_INTERROBANG          "\xE2\x81\x89"      // U+2049

// D_EMOJI_PUNCTUATION_QUESTION
//   constant: U+2753, black question mark ornament, in UTF-8.
#define D_EMOJI_PUNCTUATION_QUESTION             "\xE2\x9D\x93"      // U+2753

// D_EMOJI_PUNCTUATION_GREY_QUESTION
//   constant: U+2754, white question mark ornament, in UTF-8.
#define D_EMOJI_PUNCTUATION_GREY_QUESTION        "\xE2\x9D\x94"      // U+2754

// D_EMOJI_PUNCTUATION_GREY_EXCLAMATION
//   constant: U+2755, white exclamation mark ornament, in UTF-8.
#define D_EMOJI_PUNCTUATION_GREY_EXCLAMATION     "\xE2\x9D\x95"      // U+2755

// D_EMOJI_PUNCTUATION_EXCLAMATION
//   constant: U+2757, heavy exclamation mark symbol, in UTF-8.
#define D_EMOJI_PUNCTUATION_EXCLAMATION          "\xE2\x9D\x97"      // U+2757

// D_EMOJI_PUNCTUATION_WAVY_DASH
//   constant: U+3030, wavy dash, in UTF-8.
#define D_EMOJI_PUNCTUATION_WAVY_DASH            "\xE3\x80\xB0"      // U+3030

// D_EMOJI_PUNCTUATION_CURLY_LOOP
//   constant: U+27B0, curly loop, in UTF-8.
#define D_EMOJI_PUNCTUATION_CURLY_LOOP           "\xE2\x9E\xB0"      // U+27B0

// D_EMOJI_PUNCTUATION_LOOP
//   constant: U+27BF, double curly loop, in UTF-8.
#define D_EMOJI_PUNCTUATION_LOOP                 "\xE2\x9E\xBF"      // U+27BF
// currency

// D_EMOJI_DOLLAR_SIGN
//   constant: U+1F4B2, heavy dollar sign, in UTF-8.
#define D_EMOJI_DOLLAR_SIGN                      "\xF0\x9F\x92\xB2"  // U+1F4B2

// D_EMOJI_CURRENCY_EXCHANGE
//   constant: U+1F4B1, currency exchange, in UTF-8.
#define D_EMOJI_CURRENCY_EXCHANGE                "\xF0\x9F\x92\xB1"  // U+1F4B1
// zodiac Signs

// D_EMOJI_ZODIAC_ARIES
//   constant: U+2648, aries, in UTF-8.
#define D_EMOJI_ZODIAC_ARIES                     "\xE2\x99\x88"      // U+2648

// D_EMOJI_ZODIAC_TAURUS
//   constant: U+2649, taurus, in UTF-8.
#define D_EMOJI_ZODIAC_TAURUS                    "\xE2\x99\x89"      // U+2649

// D_EMOJI_ZODIAC_GEMINI
//   constant: U+264A, gemini, in UTF-8.
#define D_EMOJI_ZODIAC_GEMINI                    "\xE2\x99\x8A"      // U+264A

// D_EMOJI_ZODIAC_CANCER
//   constant: U+264B, cancer, in UTF-8.
#define D_EMOJI_ZODIAC_CANCER                    "\xE2\x99\x8B"      // U+264B

// D_EMOJI_ZODIAC_LEO
//   constant: U+264C, leo, in UTF-8.
#define D_EMOJI_ZODIAC_LEO                       "\xE2\x99\x8C"      // U+264C

// D_EMOJI_ZODIAC_VIRGO
//   constant: U+264D, virgo, in UTF-8.
#define D_EMOJI_ZODIAC_VIRGO                     "\xE2\x99\x8D"      // U+264D

// D_EMOJI_ZODIAC_LIBRA
//   constant: U+264E, libra, in UTF-8.
#define D_EMOJI_ZODIAC_LIBRA                     "\xE2\x99\x8E"      // U+264E

// D_EMOJI_ZODIAC_SCORPIUS
//   constant: U+264F, scorpius, in UTF-8.
#define D_EMOJI_ZODIAC_SCORPIUS                  "\xE2\x99\x8F"      // U+264F

// D_EMOJI_ZODIAC_SAGITTARIUS
//   constant: U+2650, sagittarius, in UTF-8.
#define D_EMOJI_ZODIAC_SAGITTARIUS               "\xE2\x99\x90"      // U+2650

// D_EMOJI_ZODIAC_CAPRICORN
//   constant: U+2651, capricorn, in UTF-8.
#define D_EMOJI_ZODIAC_CAPRICORN                 "\xE2\x99\x91"      // U+2651

// D_EMOJI_ZODIAC_AQUARIUS
//   constant: U+2652, aquarius, in UTF-8.
#define D_EMOJI_ZODIAC_AQUARIUS                  "\xE2\x99\x92"      // U+2652

// D_EMOJI_ZODIAC_PISCES
//   constant: U+2653, pisces, in UTF-8.
#define D_EMOJI_ZODIAC_PISCES                    "\xE2\x99\x93"      // U+2653

// D_EMOJI_ZODIAC_OPHIUCHUS
//   constant: U+26CE, ophiuchus, in UTF-8.
#define D_EMOJI_ZODIAC_OPHIUCHUS                 "\xE2\x9B\x8E"      // U+26CE
// religious/spiritual

// D_EMOJI_RELIGION_LATIN_CROSS
//   constant: U+271D, latin cross, in UTF-8.
#define D_EMOJI_RELIGION_LATIN_CROSS             "\xE2\x9C\x9D"      // U+271D

// D_EMOJI_RELIGION_ORTHODOX_CROSS
//   constant: U+2626, orthodox cross, in UTF-8.
#define D_EMOJI_RELIGION_ORTHODOX_CROSS          "\xE2\x98\xA6"      // U+2626

// D_EMOJI_RELIGION_STAR_OF_DAVID
//   constant: U+2721, star of david, in UTF-8.
#define D_EMOJI_RELIGION_STAR_OF_DAVID           "\xE2\x9C\xA1"      // U+2721

// D_EMOJI_RELIGION_WHEEL_OF_DHARMA
//   constant: U+2638, wheel of dharma, in UTF-8.
#define D_EMOJI_RELIGION_WHEEL_OF_DHARMA         "\xE2\x98\xB8"      // U+2638

// D_EMOJI_RELIGION_YIN_YANG
//   constant: U+262F, yin yang, in UTF-8.
#define D_EMOJI_RELIGION_YIN_YANG                "\xE2\x98\xAF"      // U+262F

// D_EMOJI_RELIGION_PEACE_SYMBOL
//   constant: U+262E, peace symbol, in UTF-8.
#define D_EMOJI_RELIGION_PEACE_SYMBOL            "\xE2\x98\xAE"      // U+262E

// D_EMOJI_RELIGION_MENORAH
//   constant: U+1F54E, menorah with nine branches, in UTF-8.
#define D_EMOJI_RELIGION_MENORAH                 "\xF0\x9F\x95\x8E"  // U+1F54E

// D_EMOJI_RELIGION_DOTTED_SIX_POINTED_STAR
//   constant: U+1F52F, six pointed star with middle dot, in UTF-8.
#define D_EMOJI_RELIGION_DOTTED_SIX_POINTED_STAR "\xF0\x9F\x94\xAF"  // U+1F52F
// gender/sexuality

// D_EMOJI_GENDER_FEMALE_SIGN
//   constant: U+2640, female sign, in UTF-8.
#define D_EMOJI_GENDER_FEMALE_SIGN               "\xE2\x99\x80"      // U+2640

// D_EMOJI_GENDER_MALE_SIGN
//   constant: U+2642, male sign, in UTF-8.
#define D_EMOJI_GENDER_MALE_SIGN                 "\xE2\x99\x82"      // U+2642

// D_EMOJI_GENDER_TRANSGENDER_SYMBOL
//   constant: U+26A7, male with stroke and male and female sign, in UTF-8.
#define D_EMOJI_GENDER_TRANSGENDER_SYMBOL        "\xE2\x9A\xA7"      // U+26A7
// warning/hazard

// D_EMOJI_SIGN_WARNING_SIGN
//   constant: U+26A0, warning sign, in UTF-8.
#define D_EMOJI_SIGN_WARNING_SIGN                "\xE2\x9A\xA0"      // U+26A0

// D_EMOJI_SIGN_CHILDREN_CROSSING
//   constant: U+1F6B8, children crossing, in UTF-8.
#define D_EMOJI_SIGN_CHILDREN_CROSSING           "\xF0\x9F\x9A\xB8"  // U+1F6B8

// D_EMOJI_SIGN_NO_ENTRY
//   constant: U+26D4, no entry, in UTF-8.
#define D_EMOJI_SIGN_NO_ENTRY                    "\xE2\x9B\x94"      // U+26D4

// D_EMOJI_SIGN_NO_ENTRY_SIGN
//   constant: U+1F6AB, no entry sign, in UTF-8.
#define D_EMOJI_SIGN_NO_ENTRY_SIGN               "\xF0\x9F\x9A\xAB"  // U+1F6AB

// D_EMOJI_SIGN_NAME_BADGE
//   constant: U+1F4DB, name badge, in UTF-8.
#define D_EMOJI_SIGN_NAME_BADGE                  "\xF0\x9F\x93\x9B"  // U+1F4DB

// D_EMOJI_SIGN_NO_BICYCLES
//   constant: U+1F6B3, no bicycles, in UTF-8.
#define D_EMOJI_SIGN_NO_BICYCLES                 "\xF0\x9F\x9A\xB3"  // U+1F6B3

// D_EMOJI_SIGN_NO_SMOKING
//   constant: U+1F6AD, no smoking symbol, in UTF-8.
#define D_EMOJI_SIGN_NO_SMOKING                  "\xF0\x9F\x9A\xAD"  // U+1F6AD

// D_EMOJI_SIGN_NO_LITTERING
//   constant: U+1F6AF, do not litter symbol, in UTF-8.
#define D_EMOJI_SIGN_NO_LITTERING                "\xF0\x9F\x9A\xAF"  // U+1F6AF

// D_EMOJI_SIGN_NON_POTABLE_WATER
//   constant: U+1F6B1, non-potable water symbol, in UTF-8.
#define D_EMOJI_SIGN_NON_POTABLE_WATER           "\xF0\x9F\x9A\xB1"  // U+1F6B1

// D_EMOJI_SIGN_NO_PEDESTRIANS
//   constant: U+1F6B7, no pedestrians, in UTF-8.
#define D_EMOJI_SIGN_NO_PEDESTRIANS              "\xF0\x9F\x9A\xB7"  // U+1F6B7

// D_EMOJI_SIGN_NO_MOBILE_PHONES
//   constant: U+1F4F5, no mobile phones, in UTF-8.
#define D_EMOJI_SIGN_NO_MOBILE_PHONES            "\xF0\x9F\x93\xB5"  // U+1F4F5

// D_EMOJI_SIGN_NO_ONE_UNDER_EIGHTEEN
//   constant: U+1F51E, no one under eighteen symbol, in UTF-8.
#define D_EMOJI_SIGN_NO_ONE_UNDER_EIGHTEEN       "\xF0\x9F\x94\x9E"  // U+1F51E

// D_EMOJI_SIGN_RADIOACTIVE
//   constant: U+2622, radioactive sign, in UTF-8.
#define D_EMOJI_SIGN_RADIOACTIVE                 "\xE2\x98\xA2"      // U+2622

// D_EMOJI_SIGN_BIOHAZARD
//   constant: U+2623, biohazard sign, in UTF-8.
#define D_EMOJI_SIGN_BIOHAZARD                   "\xE2\x98\xA3"      // U+2623
// recycling/environmental

// D_EMOJI_SYMBOL_RECYCLING_SYMBOL
//   constant: U+267B, black universal recycling symbol, in UTF-8.
#define D_EMOJI_SYMBOL_RECYCLING_SYMBOL          "\xE2\x99\xBB"      // U+267B

// D_EMOJI_SYMBOL_TRIDENT_EMBLEM
//   constant: U+1F531, trident emblem, in UTF-8.
#define D_EMOJI_SYMBOL_TRIDENT_EMBLEM            "\xF0\x9F\x94\xB1"  // U+1F531
// music controls

// D_EMOJI_CONTROL_BUTTON_PLAY
//   constant: U+25B6, black right-pointing triangle, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_PLAY              "\xE2\x96\xB6"      // U+25B6

// D_EMOJI_CONTROL_BUTTON_PAUSE
//   constant: U+23F8, double vertical bar, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_PAUSE             "\xE2\x8F\xB8"      // U+23F8

// D_EMOJI_CONTROL_BUTTON_STOP
//   constant: U+23F9, black square for stop, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_STOP              "\xE2\x8F\xB9"      // U+23F9

// D_EMOJI_CONTROL_BUTTON_RECORD
//   constant: U+23FA, black circle for record, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_RECORD            "\xE2\x8F\xBA"      // U+23FA

// D_EMOJI_CONTROL_BUTTON_NEXT_TRACK
//   constant: U+23ED, black right-pointing double triangle with vertical bar,
// in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_NEXT_TRACK        "\xE2\x8F\xAD"      // U+23ED

// D_EMOJI_CONTROL_BUTTON_PREVIOUS_TRACK
//   constant: U+23EE, black left-pointing double triangle with vertical bar, in
// UTF-8.
#define D_EMOJI_CONTROL_BUTTON_PREVIOUS_TRACK    "\xE2\x8F\xAE"      // U+23EE

// D_EMOJI_CONTROL_BUTTON_FAST_FORWARD
//   constant: U+23E9, black right-pointing double triangle, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_FAST_FORWARD      "\xE2\x8F\xA9"      // U+23E9

// D_EMOJI_CONTROL_BUTTON_FAST_REVERSE
//   constant: U+23EA, black left-pointing double triangle, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_FAST_REVERSE      "\xE2\x8F\xAA"      // U+23EA

// D_EMOJI_CONTROL_BUTTON_FAST_UP
//   constant: U+23EB, black up-pointing double triangle, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_FAST_UP           "\xE2\x8F\xAB"      // U+23EB

// D_EMOJI_CONTROL_BUTTON_FAST_DOWN
//   constant: U+23EC, black down-pointing double triangle, in UTF-8.
#define D_EMOJI_CONTROL_BUTTON_FAST_DOWN         "\xE2\x8F\xAC"      // U+23EC
// checkmarks/crosses

// D_EMOJI_SYMBOL_CHECK_MARK_BUTTON
//   constant: U+2705, white heavy check mark, in UTF-8.
#define D_EMOJI_SYMBOL_CHECK_MARK_BUTTON         "\xE2\x9C\x85"      // U+2705

// D_EMOJI_SYMBOL_HEAVY_CHECK_MARK
//   constant: U+2714, heavy check mark, in UTF-8.
#define D_EMOJI_SYMBOL_HEAVY_CHECK_MARK          "\xE2\x9C\x94"      // U+2714

// D_EMOJI_SYMBOL_X
//   constant: U+274C, cross mark, in UTF-8.
#define D_EMOJI_SYMBOL_X                         "\xE2\x9D\x8C"      // U+274C

// D_EMOJI_SYMBOL_CROSS_MARK_HEAVY
//   constant: U+274E, negative squared cross mark, in UTF-8.
#define D_EMOJI_SYMBOL_CROSS_MARK_HEAVY          "\xE2\x9D\x8E"      // U+274E

// D_EMOJI_INFORMATION_SOURCE
//   constant: U+2139 U+FE0F, information source, VS16, in UTF-8.
#define D_EMOJI_INFORMATION_SOURCE               "\xE2\x84\xB9\xEF\xB8\x8F"  // U+2139 + FE0F
// other symbols

// D_EMOJI_SYMBOL_ATOM_SYMBOL
//   constant: U+269B, atom symbol, in UTF-8.
#define D_EMOJI_SYMBOL_ATOM_SYMBOL               "\xE2\x9A\x9B"      // U+269B

// D_EMOJI_SYMBOL_FLEUR_DE_LIS
//   constant: U+269C, fleur-de-lis, in UTF-8.
#define D_EMOJI_SYMBOL_FLEUR_DE_LIS              "\xE2\x9A\x9C"      // U+269C

// D_EMOJI_SYMBOL_PART_ALTERNATION_MARK
//   constant: U+303D, part alternation mark, in UTF-8.
#define D_EMOJI_SYMBOL_PART_ALTERNATION_MARK     "\xE3\x80\xBD"      // U+303D

// D_EMOJI_SYMBOL_EIGHT_SPOKED_ASTERISK
//   constant: U+2733, eight spoked asterisk, in UTF-8.
#define D_EMOJI_SYMBOL_EIGHT_SPOKED_ASTERISK     "\xE2\x9C\xB3"      // U+2733

// D_EMOJI_SYMBOL_EIGHT_POINTED_STAR
//   constant: U+2734, eight pointed black star, in UTF-8.
#define D_EMOJI_SYMBOL_EIGHT_POINTED_STAR        "\xE2\x9C\xB4"      // U+2734

// D_EMOJI_SYMBOL_SPARKLE
//   constant: U+2747, sparkle, in UTF-8.
#define D_EMOJI_SYMBOL_SPARKLE                   "\xE2\x9D\x87"      // U+2747

// D_EMOJI_SYMBOL_DOUBLE_EXCLAMATION_MARK
//   constant: U+203C, double exclamation mark, in UTF-8.
#define D_EMOJI_SYMBOL_DOUBLE_EXCLAMATION_MARK   "\xE2\x80\xBC"      // U+203C

// D_EMOJI_SYMBOL_FIGHT_CLOUD
//   constant: U+1FAEF, fight cloud, in UTF-8 (Unicode 17.0).
#define D_EMOJI_SYMBOL_FIGHT_CLOUD               "\xF0\x9F\xAB\xAF"  // U+1FAEF


//==============================================================================
// 13. KEYCAPS AND SQUARED LETTERS
//==============================================================================

// keycap pieces + semantic builder

// D_EMOJI_VS16
//   constant: another name for D_UNICODE_VS16.
#define D_EMOJI_VS16            D_UNICODE_VS16                       // U+FE0F

// D_EMOJI_KEYCAP_SUFFIX
//   constant: another name for D_UNICODE_KEYCAP_SUFFIX.
#define D_EMOJI_KEYCAP_SUFFIX   D_UNICODE_KEYCAP_SUFFIX              // U+20E3

// D_EMOJI_ZWJ
//   constant: another name for D_UNICODE_ZWJ.
#define D_EMOJI_ZWJ             D_UNICODE_ZWJ                        // U+200D

// keycap base codepoints (ASCII digits, #, *)

// D_U0023
//   constant: U+0023, number sign.
#define D_U0023                  "\x23"

// D_U002A
//   constant: U+002A, asterisk.
#define D_U002A                  "\x2A"

// D_U0030
//   constant: U+0030, digit zero.
#define D_U0030                  "\x30"

// D_U0031
//   constant: U+0031, digit one.
#define D_U0031                  "\x31"

// D_U0032
//   constant: U+0032, digit two.
#define D_U0032                  "\x32"

// D_U0033
//   constant: U+0033, digit three.
#define D_U0033                  "\x33"

// D_U0034
//   constant: U+0034, digit four.
#define D_U0034                  "\x34"

// D_U0035
//   constant: U+0035, digit five.
#define D_U0035                  "\x35"

// D_U0036
//   constant: U+0036, digit six.
#define D_U0036                  "\x36"

// D_U0037
//   constant: U+0037, digit seven.
#define D_U0037                  "\x37"

// D_U0038
//   constant: U+0038, digit eight.
#define D_U0038                  "\x38"

// D_U0039
//   constant: U+0039, digit nine.
#define D_U0039                  "\x39"

// D_EMOJI_KEYCAP
//   macro: the keycap of a base, one of D_U0023 to D_U0039: the base, then
// VS16 and the combining enclosing keycap, three literals side by side.
#define D_EMOJI_KEYCAP(base)                    \
    base D_EMOJI_VS16 D_EMOJI_KEYCAP_SUFFIX

// keycap emojis (semantic use of builder)

// D_EMOJI_KEYCAP_HASH
//   constant: the keycap of U+0023, number sign: U+0023 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_HASH         \
    D_EMOJI_KEYCAP(D_U0023)

// D_EMOJI_KEYCAP_STAR
//   constant: the keycap of U+002A, asterisk: U+002A U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_STAR         \
    D_EMOJI_KEYCAP(D_U002A)

// D_EMOJI_KEYCAP_0
//   constant: the keycap of U+0030, digit zero: U+0030 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_0            \
    D_EMOJI_KEYCAP(D_U0030)

// D_EMOJI_KEYCAP_1
//   constant: the keycap of U+0031, digit one: U+0031 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_1            \
    D_EMOJI_KEYCAP(D_U0031)

// D_EMOJI_KEYCAP_2
//   constant: the keycap of U+0032, digit two: U+0032 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_2            \
    D_EMOJI_KEYCAP(D_U0032)

// D_EMOJI_KEYCAP_3
//   constant: the keycap of U+0033, digit three: U+0033 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_3            \
    D_EMOJI_KEYCAP(D_U0033)

// D_EMOJI_KEYCAP_4
//   constant: the keycap of U+0034, digit four: U+0034 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_4            \
    D_EMOJI_KEYCAP(D_U0034)

// D_EMOJI_KEYCAP_5
//   constant: the keycap of U+0035, digit five: U+0035 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_5            \
    D_EMOJI_KEYCAP(D_U0035)

// D_EMOJI_KEYCAP_6
//   constant: the keycap of U+0036, digit six: U+0036 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_6            \
    D_EMOJI_KEYCAP(D_U0036)

// D_EMOJI_KEYCAP_7
//   constant: the keycap of U+0037, digit seven: U+0037 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_7            \
    D_EMOJI_KEYCAP(D_U0037)

// D_EMOJI_KEYCAP_8
//   constant: the keycap of U+0038, digit eight: U+0038 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_8            \
    D_EMOJI_KEYCAP(D_U0038)

// D_EMOJI_KEYCAP_9
//   constant: the keycap of U+0039, digit nine: U+0039 U+FE0F U+20E3,
// in UTF-8.
#define D_EMOJI_KEYCAP_9            \
    D_EMOJI_KEYCAP(D_U0039)

// single codepoint symbols

// D_EMOJI_COPYRIGHT
//   constant: U+00A9, copyright sign, in UTF-8.
#define D_EMOJI_COPYRIGHT          "\xC2\xA9"            // U+00A9

// D_EMOJI_REGISTERED
//   constant: U+00AE, registered sign, in UTF-8.
#define D_EMOJI_REGISTERED         "\xC2\xAE"            // U+00AE

// D_EMOJI_MAHJONG_RED_DRAGON
//   constant: U+1F004, mahjong tile red dragon, in UTF-8.
#define D_EMOJI_MAHJONG_RED_DRAGON "\xF0\x9F\x80\x84"    // U+1F004

// D_EMOJI_BLACK_JOKER
//   constant: U+1F0CF, playing card black joker, in UTF-8.
#define D_EMOJI_BLACK_JOKER        "\xF0\x9F\x83\x8F"    // U+1F0CF

// negative squared letters/word buttons

// D_EMOJI_NEG_SQUARED_A
//   constant: U+1F170, negative squared latin capital letter a, in UTF-8.
#define D_EMOJI_NEG_SQUARED_A      "\xF0\x9F\x85\xB0"    // U+1F170

// D_EMOJI_NEG_SQUARED_B
//   constant: U+1F171, negative squared latin capital letter b, in UTF-8.
#define D_EMOJI_NEG_SQUARED_B      "\xF0\x9F\x85\xB1"    // U+1F171

// D_EMOJI_NEG_SQUARED_O
//   constant: U+1F17E, negative squared latin capital letter o, in UTF-8.
#define D_EMOJI_NEG_SQUARED_O      "\xF0\x9F\x85\xBE"    // U+1F17E

// D_EMOJI_NEG_SQUARED_P
//   constant: U+1F17F, negative squared latin capital letter p, in UTF-8.
#define D_EMOJI_NEG_SQUARED_P      "\xF0\x9F\x85\xBF"    // U+1F17F

// D_EMOJI_NEG_SQUARED_AB
//   constant: U+1F18E, negative squared ab, in UTF-8.
#define D_EMOJI_NEG_SQUARED_AB     "\xF0\x9F\x86\x8E"    // U+1F18E

// D_EMOJI_SQUARED_CL
//   constant: U+1F191, squared cl, in UTF-8.
#define D_EMOJI_SQUARED_CL         "\xF0\x9F\x86\x91"    // U+1F191

// D_EMOJI_SQUARED_COOL
//   constant: U+1F192, squared cool, in UTF-8.
#define D_EMOJI_SQUARED_COOL       "\xF0\x9F\x86\x92"    // U+1F192

// D_EMOJI_SQUARED_FREE
//   constant: U+1F193, squared free, in UTF-8.
#define D_EMOJI_SQUARED_FREE       "\xF0\x9F\x86\x93"    // U+1F193

// D_EMOJI_SQUARED_ID
//   constant: U+1F194, squared id, in UTF-8.
#define D_EMOJI_SQUARED_ID         "\xF0\x9F\x86\x94"    // U+1F194

// D_EMOJI_SQUARED_NEW
//   constant: U+1F195, squared new, in UTF-8.
#define D_EMOJI_SQUARED_NEW        "\xF0\x9F\x86\x95"    // U+1F195

// D_EMOJI_SQUARED_NG
//   constant: U+1F196, squared ng, in UTF-8.
#define D_EMOJI_SQUARED_NG         "\xF0\x9F\x86\x96"    // U+1F196

// D_EMOJI_SQUARED_OK
//   constant: U+1F197, squared ok, in UTF-8.
#define D_EMOJI_SQUARED_OK         "\xF0\x9F\x86\x97"    // U+1F197

// D_EMOJI_SQUARED_SOS
//   constant: U+1F198, squared sos, in UTF-8.
#define D_EMOJI_SQUARED_SOS        "\xF0\x9F\x86\x98"    // U+1F198

// D_EMOJI_SQUARED_UP_EXCL
//   constant: U+1F199, squared up with exclamation mark, in UTF-8.
#define D_EMOJI_SQUARED_UP_EXCL    "\xF0\x9F\x86\x99"    // U+1F199

// D_EMOJI_SQUARED_VS
//   constant: U+1F19A, squared vs, in UTF-8.
#define D_EMOJI_SQUARED_VS         "\xF0\x9F\x86\x9A"    // U+1F19A


//==============================================================================
// 14. FLAGS
//==============================================================================

// in emoji_flags.h, which this header includes


//==============================================================================
// 15. UTF-8 ENCODING
//==============================================================================

//   Encoders for a code point that has no D_EMOJI_* literal, or that a program
// computes. d_text_emoji_utf8_encode writes into the caller's buffer and is
// always available. d_text_emoji_utf8 and d_text_emoji_utf8_seq, and the
// D_EMOJI_UTF8 and D_EMOJI_SEQ macros over them, return a string in a buffer
// that belongs to the calling thread, so they exist only where the compiler
// offers thread-local storage (D_THREAD_LOCAL_AVAILABLE): without it, every
// thread would share one buffer.

//   C linkage for the functions below, so a C++ translation unit can consume
// this header and link against the C archive.
D_EXTERN_C_BEGIN

/**
 * @brief Encodes one Unicode code point as UTF-8.
 *
 * @param[in]  _cp   the code point: a Unicode scalar value, U+0000 to U+10FFFF
 *                   less the surrogates U+D800 to U+DFFF.
 * @param[out] _out  receives the encoding, 1 to 4 bytes with no terminator;
 *                   needs room for 4.
 * @return the number of bytes written, 1 to 4, or 0, with nothing written,
 *         when `_cp` is not a scalar value or `_out` is `NULL`.
 */
size_t
d_text_emoji_utf8_encode(
    uint32_t _cp,
    char*    _out
);

#if D_THREAD_LOCAL_AVAILABLE

// D_EMOJI_SEQ_CAPACITY
//   constant: the size, in bytes, of the buffer d_text_emoji_utf8_seq returns,
// terminator included: room for the longest RGI emoji sequence, 35 bytes,
// several times over.
#define D_EMOJI_SEQ_CAPACITY 128

/**
 * @brief Returns the UTF-8 encoding of one code point as a string.
 *
 * @param[in] _cp  the code point: a Unicode scalar value, as for
 *                 d_text_emoji_utf8_encode().
 * @return the NUL-terminated encoding, in a buffer that belongs to the calling
 *         thread, or `NULL` when `_cp` is not a scalar value. U+0000 gives "".
 * @post The string stays valid until this thread's next call to
 *       d_text_emoji_utf8(); a call that returns `NULL` leaves it as it was.
 */
const char*
d_text_emoji_utf8(
    uint32_t _cp
);

/**
 * @brief Returns the UTF-8 encoding of a sequence of code points, such as a
 *        ZWJ sequence or a base and its variation selector, as one string.
 *
 * @param[in] _cps     the code points, each a Unicode scalar value; may be
 *                     `NULL` when `_length` is 0.
 * @param[in] _length  the number of code points in `_cps`.
 * @return the NUL-terminated encoding, in a buffer that belongs to the calling
 *         thread, or `NULL` when a code point is not a scalar value, `_cps` is
 *         `NULL` and `_length` is not 0, or the encoding and its terminator
 *         would not fit D_EMOJI_SEQ_CAPACITY. An empty sequence gives "", and
 *         a U+0000 ends the string where it falls.
 * @post The string stays valid until this thread's next call to
 *       d_text_emoji_utf8_seq(); a call that returns `NULL` leaves it as it
 *       was.
 */
const char*
d_text_emoji_utf8_seq(
    const uint32_t* _cps,
    size_t          _length
);

#endif  // D_THREAD_LOCAL_AVAILABLE

D_EXTERN_C_END

#if D_THREAD_LOCAL_AVAILABLE

// D_EMOJI_UTF8
//   macro: the string d_text_emoji_utf8 returns for a code point of any
// integer type.
#define D_EMOJI_UTF8(cp_)  \
    (d_text_emoji_utf8((uint32_t)(cp_)))

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_EMOJI_SEQ
//   macro: a list of code points as one string, through
// d_text_emoji_utf8_seq(); the list becomes a C99 compound literal.
#define D_EMOJI_SEQ(...)                                        \
    ( d_text_emoji_utf8_seq(                                    \
          (const uint32_t[]){ __VA_ARGS__ },                    \
          ( sizeof((const uint32_t[]){ __VA_ARGS__ }) / sizeof(uint32_t) )) )

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

#endif  // D_THREAD_LOCAL_AVAILABLE


#endif  // DJINTERP_C_TEXT_SYMBOL_EMOJI_H
