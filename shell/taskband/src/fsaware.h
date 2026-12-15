#ifndef __FSAWARE_H__
#define __FSAWARE_H__

#include <gtk/gtk.h>

//
// PUBLIC FUNCTIONS
//

/**
 * Keeps the taskband on top of other windows, like 'Keep the taskbar on top
 * of other windows' in XP, except while the topmost window on its monitor is
 * full screen or covers the whole monitor (full screen and borderless
 * windowed games). When another window is raised above it, eg. by Alt+Tab,
 * the taskband comes back on top. Windows on other monitors don't matter.
 *
 * Does nothing if the display is not X11.
 *
 * @param window The taskband window.
 */
void wintc_taskband_fsaware_attach(
    GtkWindow* window
);

#endif
