/* roman.h: Header Structure -- Roman numerals */

/*
TABLE OF CONTENTS
=================
I.   CREATION
II.  ACCESS
*/


// =============================================================================
// I.   CREATION
// =============================================================================

// i.    allocation
int
d_roman_new(void);

// II.   access
int
d_roman_get(
    int _index
);

// I. e. the first of them: prose, one space after its period, no marker.
int
d_roman_first(void);
