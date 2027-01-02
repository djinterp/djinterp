#!/usr/bin/env python3
#*******************************************************************************
# bitwisedom [tools]                                             window_fonts.py
#
# Writes fonts.cpp, the two fonts that bitwisedom's window draws with: Inter
# for the interface, and Cousine for values and code.
#   Cousine goes in whole. Inter is cut to what the window can use:
#   - the characters of BLOCKS, below, that it has;
#   - no kerning, no features and no hints, since Dear ImGui reads none;
#   - its tabular figures in the place of its plain ones, so that digits are
#     all of one width, and a number doesn't move as it changes.
# Both are under the SIL Open Font License 1.1, and neither is changed
# otherwise. Inter reserves no name, so the cut one keeps its own.
#
#   usage:   python3 -I scripts/bitwisedom/window_fonts.py INTER COUSINE \
#                BINARY_TO_COMPRESSED_C DATE > \
#                src/ui/bitwisedom/fonts/fonts.cpp
#   INTER    Inter-Medium.ttf of Inter 4.1's release, in its extras/ttf:
#            https://github.com/rsms/inter/releases/tag/v4.1
#   COUSINE  Cousine-Regular.ttf of Dear ImGui's misc/fonts
#   BINARY_TO_COMPRESSED_C
#            the program built from the .cpp of that name, beside it there
#   DATE     the day for the banner's revised: line, as 2027.01.01
#   needs:   fontTools, from PyPI
#   exit:    0 written; 1 a file missing, or not the one named above
#
#
# path:      /scripts/bitwisedom/window_fonts.py
# link(s):   https://rsms.me/inter
# author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
#                                                            revised: 2027.01.01
#*******************************************************************************
import hashlib
import os
import subprocess
import sys
import tempfile

from fontTools import subset
from fontTools.ttLib import TTFont

# the two files, by their SHA-256
INTER = "97ad806f526e41546d46365bb3a393145f75b7b1568913db74549ad8b8dba872"
COUSINE = "0d5d5eeb6a342432bd63a3c0d16e8470160e019933ee5af3e159d06d665dacce"

# the blocks of Unicode that the interface's font keeps, each by its first
# and last character
BLOCKS = (
    (0x0020, 0x02AF),  # Latin: basic, 1, extended A and B; phonetic
    (0x02B0, 0x036F),  # modifier letters, and marks that combine
    (0x0370, 0x052F),  # Greek and Cyrillic
    (0x1E00, 0x1FFF),  # Latin extended, Greek extended
    (0x2000, 0x20CF),  # punctuation, superscripts and subscripts, currencies
    (0x2100, 0x23FF),  # letterlike, fractions, arrows, mathematics, technical
    (0x25A0, 0x27BF),  # shapes, symbols and dingbats
)

# the file, but for the data
TEXT = """\
/*******************************************************************************
* djinterp [tools]                                                     fonts.cpp
*
* The two fonts bitwisedom draws with, compressed into the program.
*   MACHINE-GENERATED, and so exempt from the style guide's formatting, by
* scripts/bitwisedom/window_fonts.py, which says from what: Inter Medium 4.1
* (the interface), cut to the characters it is drawn with, and Cousine Regular
* (values and code), whole. The data is as Dear ImGui's
* misc/fonts/binary_to_compressed_c writes it (-u8: byte arrays, which every
* compiler takes; base85 is one string literal past cl's 64 KB limit).
* Regenerate rather than edit.
*   Both are under the SIL Open Font License 1.1. Its text and the fonts'
* notices are in fonts_license.txt, in /docs/djinterp/tools/bitwisedom/, which
* has to go with this file and with a program built from it.
*
*
* requires:  C++98 <--> C++26
* path:      /src/ui/bitwisedom/fonts/fonts.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: %s
*******************************************************************************/
#include "./fonts.hpp"  // corresponding header


namespace bitwisedom
{
namespace fonts
{

%s
%s
const void* interface_data()
{
    return inter_medium_compressed_data;
}

int interface_size()
{
    return static_cast<int>(inter_medium_compressed_size);
}

const void* mono_data()
{
    return cousine_regular_compressed_data;
}

int mono_size()
{
    return static_cast<int>(cousine_regular_compressed_size);
}

}  // namespace fonts
}  // namespace bitwisedom
"""


def check(path, digest):
    with open(path, "rb") as file:
        if hashlib.sha256(file.read()).hexdigest() != digest:
            sys.exit("window_fonts.py: " + path + " is not the file expected")


def tabular(font):
    """Gives each digit's character the glyph of the font's tnum feature."""
    table = font["GSUB"].table
    lookups = set()

    for record in table.FeatureList.FeatureRecord:
        if record.FeatureTag == "tnum":
            lookups.update(record.Feature.LookupListIndex)

    glyphs = {}
    for index in sorted(lookups):
        for part in table.LookupList.Lookup[index].SubTable:
            glyphs.update(getattr(part, "ExtSubTable", part).mapping)

    # a font's tables of characters can be one and the same, so each is given
    # what the plain glyph gives, and never what it holds by now
    plain = font.getBestCmap()
    wide = {digit: glyphs[plain[digit]]
            for digit in range(ord("0"), ord("9") + 1)}

    for cmap in font["cmap"].tables:
        cmap.cmap.update(wide)


def cut(source, target):
    font = TTFont(source, recalcTimestamp=False)
    tabular(font)

    options = subset.Options()
    options.layout_features = []
    options.hinting = False
    options.name_IDs = ["*"]
    options.notdef_outline = True
    options.drop_tables += ["GSUB", "GPOS", "GDEF", "STAT"]

    cutter = subset.Subsetter(options)
    cutter.populate(unicodes=[character
                              for character in font.getBestCmap()
                              if any(first <= character <= last
                                     for first, last in BLOCKS)])
    cutter.subset(font)
    font.save(target)


def data(tool, path, name):
    """The tool's text for a font, without its comments and empty lines."""
    text = subprocess.run([tool, "-u8", path, name],
                          check=True, capture_output=True,
                          text=True).stdout
    return "".join(line
                   for line in text.splitlines(keepends=True)
                   if not line.startswith("//")).strip("\n") + "\n"


def main(inter, cousine, tool, date):
    check(inter, INTER)
    check(cousine, COUSINE)

    with tempfile.TemporaryDirectory() as folder:
        small = os.path.join(folder, "inter.ttf")
        cut(inter, small)
        sys.stdout.write(TEXT % (date,
                                 data(tool, small, "inter_medium"),
                                 data(tool, cousine, "cousine_regular")))


if __name__ == "__main__":
    if len(sys.argv) != 5:
        sys.exit("usage: window_fonts.py INTER COUSINE "
                 "BINARY_TO_COMPRESSED_C DATE")
    main(*sys.argv[1:])
