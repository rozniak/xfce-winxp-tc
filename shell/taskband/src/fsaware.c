#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>
#include <wintc/shelldpa.h>

#include "fsaware.h"

//
// PRIVATE ENUMS
//
typedef enum
{
    FSAWARE_REL_IGNORE,    // Ours, the desktop, hidden or another monitor
    FSAWARE_REL_ON_MONITOR,
    FSAWARE_REL_COVERS
} FsAwareRelation;

//
// PRIVATE STRUCTURES
//
typedef struct _FsAwareData
{
    GtkWindow*          window;

    WinTCWndMgmtScreen* screen;
    WinTCWndMgmtWindow* watched;    // Topmost window on our monitor (ref'd)
    guint               id_update;  // Pending idle update
    gint                keep_above; // -1 until first set
} FsAwareData;

//
// FORWARD DECLARATIONS
//
static void fsaware_setup(
    FsAwareData* data
);
static void fsaware_queue_update(
    FsAwareData* data
);
static gboolean fsaware_update(
    gpointer user_data
);

static FsAwareRelation window_relation(
    FsAwareData*        data,
    WinTCWndMgmtWindow* window
);
static void watch_window(
    FsAwareData*        data,
    WinTCWndMgmtWindow* window
);

static void on_window_realize(
    GtkWidget* widget,
    gpointer   user_data
);
static gboolean on_window_map_event(
    GtkWidget* widget,
    GdkEvent*  event,
    gpointer   user_data
);
static void on_window_destroy(
    GtkWidget* widget,
    gpointer   user_data
);

//
// PUBLIC FUNCTIONS
//
void wintc_taskband_fsaware_attach(
    GtkWindow* window
)
{
    // On Wayland the layer shell keeps us in place
    //
    if (wintc_get_display_protocol_in_use() != WINTC_DISPPROTO_X11)
    {
        return;
    }

    FsAwareData* data = g_new0(FsAwareData, 1);

    data->window     = window;
    data->keep_above = -1;

    g_signal_connect(
        window,
        "destroy",
        G_CALLBACK(on_window_destroy),
        data
    );

    // Keep above set before the window manager manages the window does not
    // stick, so apply it again once we're mapped
    //
    g_signal_connect(
        window,
        "map-event",
        G_CALLBACK(on_window_map_event),
        data
    );

    if (gtk_widget_get_realized(GTK_WIDGET(window)))
    {
        fsaware_setup(data);
    }
    else
    {
        g_signal_connect(
            window,
            "realize",
            G_CALLBACK(on_window_realize),
            data
        );
    }
}

//
// PRIVATE FUNCTIONS
//
static void fsaware_setup(
    FsAwareData* data
)
{
    if (data->screen)
    {
        return;
    }

    data->screen = wintc_wndmgmt_screen_get_default();

    // The signals take different arguments, but we only need our data
    //
    g_signal_connect_swapped(
        data->screen,
        "active-window-changed",
        G_CALLBACK(fsaware_queue_update),
        data
    );
    g_signal_connect_swapped(
        data->screen,
        "window-stacking-changed",
        G_CALLBACK(fsaware_queue_update),
        data
    );
    g_signal_connect_swapped(
        data->screen,
        "window-closed",
        G_CALLBACK(fsaware_queue_update),
        data
    );

    fsaware_queue_update(data);
}

static void fsaware_queue_update(
    FsAwareData* data
)
{
    if (data->id_update)
    {
        return;
    }

    data->id_update = g_idle_add(fsaware_update, data);
}

static gboolean fsaware_update(
    gpointer user_data
)
{
    FsAwareData* data = (FsAwareData*) user_data;

    data->id_update = 0;

    // Find the topmost window on our monitor, the stacking list is bottom to
    // top
    //
    // This rather than the active window, so that focusing a window on
    // another monitor doesn't bring us above a full screen window on ours
    // (#209), while Alt+Tab from a full screen game on our monitor still
    // does, as the window switched to is raised above the game
    //
    GList*              stacked  =
        wintc_wndmgmt_screen_get_windows_stacked(data->screen);
    WinTCWndMgmtWindow* topmost  = NULL;
    FsAwareRelation     relation = FSAWARE_REL_IGNORE;

    for (GList* iter = g_list_last(stacked); iter; iter = iter->prev)
    {
        relation = window_relation(data, iter->data);

        if (relation != FSAWARE_REL_IGNORE)
        {
            topmost = iter->data;
            break;
        }
    }

    watch_window(data, topmost);

    // If the active window doesn't get a task button, it's one of ours (eg.
    // the Start menu opened with the Windows key over a full screen game) or
    // the desktop/another panel - either way we need to be on top
    //
    WinTCWndMgmtWindow* active =
        wintc_wndmgmt_screen_get_active_window(data->screen);
    gboolean            shell_active =
        active && wintc_wndmgmt_window_is_skip_tasklist(active);

    // Stay on top unless that window should cover us
    //
    gint keep_above =
        relation == FSAWARE_REL_COVERS && !shell_active ? 0 : 1;

    if (keep_above != data->keep_above)
    {
        data->keep_above = keep_above;

        gtk_window_set_keep_above(data->window, keep_above);
    }

    return G_SOURCE_REMOVE;
}

static FsAwareRelation window_relation(
    FsAwareData*        data,
    WinTCWndMgmtWindow* window
)
{
    // Skip windows that aren't shown, and those that don't get a task button
    // - that's us (the taskband, Start menu, popups), the desktop and other
    // panels
    //
    if (
        wintc_wndmgmt_window_is_skip_tasklist(window) ||
        wintc_wndmgmt_window_is_minimized(window)     ||
        !wintc_wndmgmt_window_is_on_active_workspace(window)
    )
    {
        return FSAWARE_REL_IGNORE;
    }

    // Is it on our monitor?
    //
    GdkDisplay*  display = gtk_widget_get_display(GTK_WIDGET(data->window));
    GdkMonitor*  monitor =
        gdk_display_get_monitor_at_window(
            display,
            gtk_widget_get_window(GTK_WIDGET(data->window))
        );
    GdkRectangle mon_geo;
    GdkRectangle wnd_geo = { 0 };
    gint         scale;

    gdk_monitor_get_geometry(monitor, &mon_geo);
    scale = gdk_monitor_get_scale_factor(monitor);

    wintc_wndmgmt_window_get_geometry(window, &wnd_geo);

    // Window manager geometry is in device pixels
    //
    gint mon_x = mon_geo.x * scale;
    gint mon_y = mon_geo.y * scale;
    gint mon_r = (mon_geo.x + mon_geo.width)  * scale;
    gint mon_b = (mon_geo.y + mon_geo.height) * scale;
    gint wnd_r = wnd_geo.x + wnd_geo.width;
    gint wnd_b = wnd_geo.y + wnd_geo.height;

    if (
        !(
            wnd_geo.x < mon_r && wnd_r > mon_x &&
            wnd_geo.y < mon_b && wnd_b > mon_y
        )
    )
    {
        return FSAWARE_REL_IGNORE;
    }

    // Full screen, or covers the whole monitor (borderless windowed games)?
    //
    if (
        wintc_wndmgmt_window_is_fullscreen(window) ||
        (
            wnd_geo.x <= mon_x && wnd_geo.y <= mon_y &&
            wnd_r >= mon_r && wnd_b >= mon_b
        )
    )
    {
        return FSAWARE_REL_COVERS;
    }

    return FSAWARE_REL_ON_MONITOR;
}

static void watch_window(
    FsAwareData*        data,
    WinTCWndMgmtWindow* window
)
{
    if (window == data->watched)
    {
        return;
    }

    if (data->watched)
    {
        g_signal_handlers_disconnect_by_data(data->watched, data);
        g_clear_object(&(data->watched));
    }

    if (window)
    {
        data->watched = g_object_ref(window);

        // Going full screen, and moves/resizes
        //
        g_signal_connect_swapped(
            window,
            "state-changed",
            G_CALLBACK(fsaware_queue_update),
            data
        );
        g_signal_connect_swapped(
            window,
            "geometry-changed",
            G_CALLBACK(fsaware_queue_update),
            data
        );
    }
}

//
// CALLBACKS
//
static void on_window_realize(
    WINTC_UNUSED(GtkWidget* widget),
    gpointer user_data
)
{
    fsaware_setup((FsAwareData*) user_data);
}

static gboolean on_window_map_event(
    WINTC_UNUSED(GtkWidget* widget),
    WINTC_UNUSED(GdkEvent* event),
    gpointer user_data
)
{
    FsAwareData* data = (FsAwareData*) user_data;

    if (data->screen)
    {
        data->keep_above = -1;
        fsaware_queue_update(data);
    }

    return FALSE;
}

static void on_window_destroy(
    WINTC_UNUSED(GtkWidget* widget),
    gpointer user_data
)
{
    FsAwareData* data = (FsAwareData*) user_data;

    if (data->screen)
    {
        g_signal_handlers_disconnect_by_data(data->screen, data);
    }

    watch_window(data, NULL);

    if (data->id_update)
    {
        g_source_remove(data->id_update);
    }

    g_free(data);
}
