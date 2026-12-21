/*******************************************************************************
* djinterp [parsegen]                                                  feature.c
*
*   Definitions for the non-inline declarations in feature.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/feature.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/feature.h"  // corresponding header
// std
#include <stdio.h>  // snprintf


/*
d_parsegen_feature_name
  A flat table of 64 names by bit position; the unnamed positions hold the empty
string, and the user range is USER+0 to USER+15.
*/
const char*
d_parsegen_feature_name(
    unsigned _bit
)
{
    if (_bit >= D_PARSEGEN_FEATURE_COUNT)
    {
        return "";
    }

    static const char* const names[D_PARSEGEN_FEATURE_COUNT] =
    {
        "ORDERED_CHOICE",     "UNORDERED_CHOICE",  "BOUNDED_REPEAT",
        "EMPTY_PRODUCTION",   "LEFT_RECURSION",    "SYNTACTIC_PREDICATE",
        "PRECEDENCE",         "RULE_PARAMETERS",   "CHARACTER_CLASS",
        "LITERAL_STRING",     "CASE_INSENSITIVE",  "UNICODE",
        "CAPTURE",            "HOST_ACTION",       "ERROR_RECOVERY",
        "",                   "TOKEN_STREAM",      "INDENTATION",
        "LOOKAHEAD_K",        "",                  "AMBIGUITY",
        "MEMOIZATION",        "INCREMENTAL",       "",
        "", "", "", "", "", "", "", "",
        "", "", "", "", "", "", "", "",
        "", "", "", "", "", "", "", "",
        "USER+0",  "USER+1",  "USER+2",  "USER+3",
        "USER+4",  "USER+5",  "USER+6",  "USER+7",
        "USER+8",  "USER+9",  "USER+10", "USER+11",
        "USER+12", "USER+13", "USER+14", "USER+15"
    };

    return names[_bit];
}

/*
d_parsegen_features_render
  This is what every capability diagnostic prints, which is why it lives beside
the bits rather than in whichever stage reported the problem. Each set bit is
written by name, or as `bitN` when its position is unnamed, joined by `|`; the
empty set writes `none`. The count goes on once the buffer is full.
*/
size_t
d_parsegen_features_render(
    dj_parsegen_features _set,
    char*                _out,
    size_t               _size
)
{
    // an empty set has a name of its own, so a diagnostic never prints nothing
    if (_set == D_PARSEGEN_FEATURE_NONE)
    {
        const int written = snprintf(_out,
                                     _size,
                                     "none");

        return (written < 0) ? 0u : (size_t)written;
    }

    size_t needed    = 0u;
    char*  cursor    = _out;
    size_t remaining = _size;
    int    first     = 1;

    // each bit the set holds, in bit order
    for (unsigned bit = 0u; bit < D_PARSEGEN_FEATURE_COUNT; bit++)
    {
        if ((_set & ((dj_parsegen_features)1 << bit)) == 0u)
        {
            continue;
        }

        const char* const name = d_parsegen_feature_name(bit);

        char piece[40] = {0};

        // an unnamed bit still prints, as its position, so a set is never
        // rendered as less than it is
        if (name[0] == '\0')
        {
            (void)snprintf(piece,
                           sizeof(piece),
                           "%sbit%u",
                           first ? "" : "|",
                           bit);
        }
        else
        {
            (void)snprintf(piece,
                           sizeof(piece),
                           "%s%s",
                           first ? "" : "|",
                           name);
        }

        first = 0;

        const int    written = snprintf(cursor,
                                        remaining,
                                        "%s",
                                        piece);
        const size_t grew    = (written < 0) ? 0u : (size_t)written;

        needed += grew;

        // keep counting after the buffer fills, so the return stays correct
        if (grew < remaining)
        {
            cursor    += grew;
            remaining -= grew;
        }
        else
        {
            cursor    = NULL;
            remaining = 0u;
        }
    }

    return needed;
}
