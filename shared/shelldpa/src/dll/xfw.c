#include <dlfcn.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <wintc/comgtk.h>

#include "../../public/api.h"
#include "xfw.h"

//
// STATIC DATA
//
static gboolean s_initialized = FALSE;

//
// RESOLVED FUNCS
//
WinTCWndMgmtWindow* (*p_xfw_screen_get_active_window) (
    WinTCWndMgmtScreen* screen
) = NULL;
WinTCWndMgmtScreen* (*p_xfw_screen_get_default) (void) = NULL;
GList* (*p_xfw_screen_get_windows_stacked) (
    WinTCWndMgmtScreen* screen
) = NULL;

gboolean (*p_xfw_window_activate) (
    WinTCWndMgmtWindow* window,
    void*               seat,
    guint64             event_timestamp,
    GError**            error
) = NULL;
GdkRectangle* (*p_xfw_window_get_geometry) (
    WinTCWndMgmtWindow* window
) = NULL;
GdkPixbuf* (*p_xfw_window_get_icon) (
    WinTCWndMgmtWindow* window,
    gint                size,
    gint                scale
) = NULL;
gchar* (*p_xfw_window_get_name) (
    WinTCWndMgmtWindow* window
) = NULL;
void* (*p_xfw_window_get_workspace) (
    WinTCWndMgmtWindow* window
) = NULL;
gboolean (*p_xfw_window_is_fullscreen) (
    WinTCWndMgmtWindow* window
) = NULL;
gboolean (*p_xfw_window_is_pinned) (
    WinTCWndMgmtWindow* window
) = NULL;
gboolean (*p_xfw_window_is_skip_tasklist) (
    WinTCWndMgmtWindow* window
) = NULL;
gboolean (*p_xfw_window_is_minimized) (
    WinTCWndMgmtWindow* window
) = NULL;
gboolean (*p_xfw_window_is_maximized) (
    WinTCWndMgmtWindow* window
) = NULL;
void (*p_xfw_window_set_minimized) (
    WinTCWndMgmtWindow* window,
    gboolean            is_minimized,
    GError**            error
) = NULL;
void (*p_xfw_window_set_maximized) (
    WinTCWndMgmtWindow* window,
    gboolean            is_maximized,
    GError**            error
) = NULL;
void (*p_xfw_window_close) (
    WinTCWndMgmtWindow* window,
    guint64             event_timestamp,
    GError**            error
) = NULL;
guint (*p_xfw_workspace_get_state) (
    void* workspace
) = NULL;

//
// PUBLIC FUNCTIONS
//
gboolean init_dll_xfw()
{
    void* dl_xfw = NULL;

    if (s_initialized)
    {
        return TRUE;
    }

    dl_xfw = dlopen("libxfce4windowing-0.so.0", RTLD_LAZY | RTLD_LOCAL);

    if (dl_xfw == NULL)
    {
        WINTC_LOG_USER_DEBUG(
            "libxfce4windowing not available: %s",
            dlerror()
        );

        return FALSE;
    }

    // Attempt to load the necessary functions
    //
    p_xfw_screen_get_active_window =
        dlsym(dl_xfw, "xfw_screen_get_active_window");

    p_xfw_screen_get_default =
        dlsym(dl_xfw, "xfw_screen_get_default");

    p_xfw_screen_get_windows_stacked =
        dlsym(dl_xfw, "xfw_screen_get_windows_stacked");

    p_xfw_window_activate =
        dlsym(dl_xfw, "xfw_window_activate");

    p_xfw_window_get_geometry =
        dlsym(dl_xfw, "xfw_window_get_geometry");

    p_xfw_window_get_icon =
        dlsym(dl_xfw, "xfw_window_get_icon");

    p_xfw_window_get_name =
        dlsym(dl_xfw, "xfw_window_get_name");

    p_xfw_window_get_workspace =
        dlsym(dl_xfw, "xfw_window_get_workspace");

    p_xfw_window_is_fullscreen =
        dlsym(dl_xfw, "xfw_window_is_fullscreen");

    p_xfw_window_is_pinned =
        dlsym(dl_xfw, "xfw_window_is_pinned");

    p_xfw_window_is_skip_tasklist =
        dlsym(dl_xfw, "xfw_window_is_skip_tasklist");

    p_xfw_window_is_minimized =
        dlsym(dl_xfw, "xfw_window_is_minimized");

    p_xfw_window_is_maximized =
        dlsym(dl_xfw, "xfw_window_is_maximized");

    p_xfw_window_set_minimized =
        dlsym(dl_xfw, "xfw_window_set_minimized");

    p_xfw_window_set_maximized =
        dlsym(dl_xfw, "xfw_window_set_maximized");

    p_xfw_window_close =
        dlsym(dl_xfw, "xfw_window_close");

    p_xfw_workspace_get_state =
        dlsym(dl_xfw, "xfw_workspace_get_state");

    // Check all symbols loaded
    //
    if (
        p_xfw_screen_get_active_window == NULL ||
        p_xfw_screen_get_default       == NULL ||
        p_xfw_screen_get_windows_stacked == NULL ||
        p_xfw_window_activate          == NULL ||
        p_xfw_window_get_geometry      == NULL ||
        p_xfw_window_get_icon          == NULL ||
        p_xfw_window_get_name          == NULL ||
        p_xfw_window_get_workspace     == NULL ||
        p_xfw_window_is_fullscreen     == NULL ||
        p_xfw_window_is_pinned         == NULL ||
        p_xfw_window_is_skip_tasklist  == NULL ||
        p_xfw_window_is_minimized      == NULL ||
        p_xfw_window_is_maximized      == NULL ||
        p_xfw_window_set_minimized     == NULL ||
        p_xfw_window_set_maximized     == NULL ||
        p_xfw_window_close             == NULL ||
        p_xfw_workspace_get_state      == NULL
    )
    {
        g_warning("%s", "libxfce4windowing loaded, but not all symbols");
        return FALSE;
    }

    s_initialized = TRUE;

    return TRUE;
}
