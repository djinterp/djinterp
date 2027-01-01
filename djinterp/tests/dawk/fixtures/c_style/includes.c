/* includes.c: the one include summary the guide fixes word for word */
// djinterp
#include "../djinterp.h"         // framework root
#include "../../c/djinterp.h"    // the root, differently worded
#include "djinterp.h"
#include "./not_djinterp.h"      // not the root, so free to word
int dj_includes_between;  // negative: an include still follows

#define D_INCLUDES_ROW(_name) _name,
#include "./rows.inc"  // negative: the macro above is set for the include


int dj_includes;
