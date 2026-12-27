/*******************************************************************************
* djinterp [chart]                                                 chart_fault.c
*
*   What kept a chart from being made (chart_fault.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_fault.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_fault.h"  // its header
// std
#include <stdarg.h>  // va_list
#include <stdio.h>   // vsnprintf


//==============================================================================
// 1.  FAULTS
//==============================================================================

/*
d_chart_fault_say
  What it says is cut to the room there is.
*/
bool
d_chart_fault_say(
    struct dj_chart_fault*   _fault,
    enum dj_chart_fault_code _code,
    const char*              _format,
    ...
)
{
    va_list given;

    if ( (_fault) &&
         (_fault->code == D_CHART_FAULT_NONE) )
    {
        _fault->code = _code;
        va_start(given,
                 _format);
        (void)vsnprintf(_fault->text,
                        sizeof(_fault->text),
                        _format,
                        given);
        va_end(given);
    }

    return false;
}

/*
d_chart_fault_memory
  One way of saying it.
*/
bool
d_chart_fault_memory(
    struct dj_chart_fault* _fault
)
{
    return d_chart_fault_say(_fault,
                             D_CHART_FAULT_MEMORY,
                             "there was no memory for it");
}
