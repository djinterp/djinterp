/*******************************************************************************
* djinterp [event]                                               event_options.c
*
* Event's djin, "event", made from its table of settings, and its
* registration.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/event/event_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/c/event/event_options.h"  // corresponding header

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  SETTINGS
//==============================================================================

// 1.2    The djin
//------------------------------------------------------------------------------
D_OPTION_ENV_DJIN_DEFINE(event,
                         "event",
                         D_EVENT_SETTINGS,
                         D_EVENT_SETTINGS_SCOPES)

/*
d_event_register
  The djin goes in the registry given, or the program's.
*/
struct dj_option_result
d_event_register(
    struct dj_option_env_registry* _registry
)
{
    return d_option_env_registry_add((_registry != NULL)
                                         ? _registry
                                         : d_option_env_registry(),
                                     d_event_djin());
}


#endif  // RE_STD_HAS_INT64
