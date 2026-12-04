#include <glib.h>
#include <glib/gi18n.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>
#include <wintc/shlang.h>

#include "../public/device.h"
#include "dlgifrep.h"

//
// PRIVATE ENUMS
//
enum
{
    PROP_NULL,
    PROP_DEVICE,
    N_PROPERTIES
};

//
// FORWARD DECLARATIONS
//
static void wintc_net_repair_dialog_constructed(
    GObject* object
);
static void wintc_net_repair_dialog_dispose(
    GObject* object
);
static void wintc_net_repair_dialog_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
);

static void wintc_net_repair_dialog_update_step(
    WinTCNetRepairDialog* dlg
);

static void on_device_repair_finished(
    GObject*      source_object,
    GAsyncResult* res,
    gpointer      user_data
);
static void on_device_state_changed(
    WinTCNetDevice* device,
    gpointer        user_data
);
static void on_window_map_event(
    GtkWidget* self,
    GdkEvent*  event,
    gpointer   user_data
);

//
// STATIC DATA
//
static GParamSpec* wintc_net_repair_dialog_properties[N_PROPERTIES] = { 0 };

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
typedef struct _WinTCNetRepairDialog
{
    GtkWindow __parent__;

    // State
    //
    GCancellable*   cancellable;
    WinTCNetDevice* device;
    gulong          sigid_state_changed;

    const gchar* step;

    // UI
    //
    GtkWidget* button_cancel;
    GtkWidget* label_text;
} WinTCNetRepairDialog;

G_DEFINE_TYPE(
    WinTCNetRepairDialog,
    wintc_net_repair_dialog,
    GTK_TYPE_WINDOW
)

static void wintc_net_repair_dialog_class_init(
    WinTCNetRepairDialogClass* klass
)
{
    GObjectClass*   object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);

    object_class->constructed  = wintc_net_repair_dialog_constructed;
    object_class->dispose      = wintc_net_repair_dialog_dispose;
    object_class->set_property = wintc_net_repair_dialog_set_property;

    wintc_net_repair_dialog_properties[PROP_DEVICE] =
        g_param_spec_object(
            "device",
            "Device",
            "The device to repair the connection on.",
            WINTC_TYPE_NET_DEVICE,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );

    g_object_class_install_properties(
        object_class,
        N_PROPERTIES,
        wintc_net_repair_dialog_properties
    );

    gtk_widget_class_set_template_from_resource(
        widget_class,
        "/uk/oddmatics/wintc/netshell/dlgifrep.ui"
    );

    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetRepairDialog,
        button_cancel
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetRepairDialog,
        label_text
    );
}

static void wintc_net_repair_dialog_init(
    WinTCNetRepairDialog* self
)
{
    gtk_widget_init_template(GTK_WIDGET(self));

    self->cancellable = g_cancellable_new();

    // Connect signals
    //
    g_signal_connect(
        self->button_cancel,
        "clicked",
        G_CALLBACK(wintc_button_close_window_on_clicked),
        self
    );
    g_signal_connect(
        self,
        "map-event",
        G_CALLBACK(on_window_map_event),
        NULL
    );
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_net_repair_dialog_constructed(
    GObject* object
)
{
    (G_OBJECT_CLASS(wintc_net_repair_dialog_parent_class))
        ->constructed(object);

    WinTCNetRepairDialog* dlg = WINTC_NET_REPAIR_DIALOG(object);

    dlg->sigid_state_changed =
        g_signal_connect(
            dlg->device,
            "state-changed",
            G_CALLBACK(on_device_state_changed),
            dlg
        );
}

static void wintc_net_repair_dialog_dispose(
    GObject* object
)
{
    WinTCNetRepairDialog* dlg = WINTC_NET_REPAIR_DIALOG(object);

    g_clear_object(&(dlg->cancellable));
    g_clear_object(&(dlg->device));

    (G_OBJECT_CLASS(wintc_net_repair_dialog_parent_class))
        ->dispose(object);
}

static void wintc_net_repair_dialog_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
)
{
    WinTCNetRepairDialog* dlg = WINTC_NET_REPAIR_DIALOG(object);

    switch (prop_id)
    {
        case PROP_DEVICE:
            dlg->device = g_value_dup_object(value);
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_net_repair_dialog_new(
    WinTCNetDevice* device,
    const gchar*    connection_name
)
{
    gchar* title = g_strdup_printf(_("Repair %s"), connection_name);

    GtkWidget* ret =
        g_object_new(
            WINTC_TYPE_NET_REPAIR_DIALOG,
            "device", device,
            "title",  title,
            NULL
        );

    g_free(title);

    return ret;
}

//
// PRIVATE FUNCTIONS
//
static void wintc_net_repair_dialog_update_step(
    WinTCNetRepairDialog* dlg
)
{
    const gchar*  step  = _("Renewing your IP address");
    WinTCNetState state = wintc_net_device_get_state(dlg->device);

    // Until the wireless network is back there's no address to renew
    //
    if (
        wintc_net_device_get_kind(dlg->device) ==
            WINTC_NET_DEVICE_KIND_WIRELESS &&
        (
            state == WINTC_NET_STATE_UNAVAILABLE  ||
            state == WINTC_NET_STATE_DISABLED     ||
            state == WINTC_NET_STATE_DISCONNECTED ||
            state == WINTC_NET_STATE_CONNECTING
        )
    )
    {
        step = _("Connecting to the wireless network");
    }

    if (step == dlg->step || !gtk_widget_get_mapped(GTK_WIDGET(dlg)))
    {
        return;
    }

    dlg->step = step;

    gchar* text =
        g_strdup_printf(
            "%s\n\n%s",
            _("Windows is taking the following action:"),
            step
        );

    gtk_label_set_text(GTK_LABEL(dlg->label_text), text);

    g_free(text);
}

//
// CALLBACKS
//
static void on_device_repair_finished(
    GObject*      source_object,
    GAsyncResult* res,
    gpointer      user_data
)
{
    WinTCNetRepairDialog* dlg = WINTC_NET_REPAIR_DIALOG(user_data);

    GError* error  = NULL;
    gchar*  text;

    gboolean success =
        wintc_net_device_action_finish(
            WINTC_NET_DEVICE(source_object),
            res,
            &error
        );

    g_clear_signal_handler(&(dlg->sigid_state_changed), dlg->device);

    if (success)
    {
        text =
            g_strdup(
                _(
                    "Windows finished repairing your connection. You can try "
                    "connecting again.\n\n"
                    "If the problem persists, contact the person who manages "
                    "your network."
                )
            );
    }
    else if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    {
        text =
            g_strdup(
                _(
                    "Windows could not finish repairing the problem because "
                    "the process was canceled.\n\n"
                    "For assistance, contact the person who manages your "
                    "network."
                )
            );
    }
    else
    {
        text =
            g_strdup_printf(
                "%s\n%s\n\n%s",
                _(
                    "Windows could not finish repairing the problem because "
                    "the following action cannot be completed:"
                ),
                dlg->step ? dlg->step : _("Renewing your IP address"),
                _(
                    "For assistance, contact the person who manages your "
                    "network."
                )
            );
    }

    if (error)
    {
        WINTC_LOG_DEBUG("net: repair failed: %s", error->message);
        g_clear_error(&error);
    }

    // The dialog stays up with the result until the user closes it
    //
    if (gtk_widget_get_mapped(GTK_WIDGET(dlg)))
    {
        gtk_label_set_text(GTK_LABEL(dlg->label_text), text);
        gtk_button_set_label(
            GTK_BUTTON(dlg->button_cancel),
            wintc_lc_get_control_text(WINTC_CTLTXT_CLOSE, WINTC_PUNC_NONE)
        );
    }

    g_free(text);
}

static void on_device_state_changed(
    WINTC_UNUSED(WinTCNetDevice* device),
    gpointer user_data
)
{
    WinTCNetRepairDialog* dlg = WINTC_NET_REPAIR_DIALOG(user_data);

    wintc_net_repair_dialog_update_step(dlg);
}

static void on_window_map_event(
    GtkWidget* self,
    WINTC_UNUSED(GdkEvent* event),
    WINTC_UNUSED(gpointer user_data)
)
{
    WinTCNetRepairDialog* dlg = WINTC_NET_REPAIR_DIALOG(self);

    wintc_net_repair_dialog_update_step(dlg);

    wintc_net_device_repair_async(
        dlg->device,
        dlg->cancellable,
        (GAsyncReadyCallback) on_device_repair_finished,
        g_object_ref(dlg)
    );
}
