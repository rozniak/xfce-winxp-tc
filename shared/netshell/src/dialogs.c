#include <glib.h>
#include <glib/gi18n.h>
#include <gtk/gtk.h>
#include <string.h>
#include <wintc/comctl.h>
#include <wintc/comgtk.h>
#include <wintc/shlang.h>

#include "../public/device.h"
#include "../public/dialogs.h"
#include "dialogs.h"
#include "dlgifrep.h"

//
// PRIVATE CONSTANTS
//
#define WLAN_PROGRESS_DATA_BAR   "wintc-wlan-progress-bar"
#define WLAN_PROGRESS_DATA_LABEL "wintc-wlan-progress-label"

#define WLAN_CONNECT_ANIM_FRAMES     16
#define WLAN_CONNECT_ANIM_FRAME_RATE 6

//
// FORWARD DECLARATIONS
//
static GtkWidget* net_dialog_new_from_resource(
    GtkWindow*   parent,
    const gchar* title,
    const gchar* resource_path,
    GtkBuilder** out_builder
);

static void on_button_cancel_clicked(
    GtkButton* self,
    gpointer   user_data
);
static void on_button_ok_clicked(
    GtkButton* self,
    gpointer   user_data
);

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_wlan_progress_dialog_new(
    GtkWindow*   parent,
    const gchar* title,
    const gchar* ssid
)
{
    GtkBuilder* builder;
    GtkWidget*  dialog;

    GtkWidget* anim_connect  = NULL;
    GtkWidget* box_anim      = NULL;
    GtkWidget* button_cancel = NULL;
    GtkWidget* label_status  = NULL;
    GtkWidget* label_text    = NULL;
    GtkWidget* progress_bar  = NULL;

    dialog =
        net_dialog_new_from_resource(
            parent,
            title,
            "/uk/oddmatics/wintc/netshell/wlan-progdlg.ui",
            &builder
        );

    wintc_builder_get_objects(
        builder,
        "box-anim",      &box_anim,
        "button-cancel", &button_cancel,
        "label-status",  &label_status,
        "label-text",    &label_text,
        "progress-bar",  &progress_bar,
        NULL
    );

    gchar* text =
        g_strdup_printf(
            _("Please wait while Windows connects to the '%s' network."),
            ssid
        );

    gtk_label_set_text(GTK_LABEL(label_text), text);

    g_free(text);

    // The computer and access point exchanging data, from XP's resources
    //
    GError*    error  = NULL;
    GdkPixbuf* pixbuf =
        gdk_pixbuf_new_from_resource(
            "/uk/oddmatics/wintc/netshell/wlan-connect.png",
            &error
        );

    if (pixbuf)
    {
        anim_connect = wintc_ctl_animation_new();

        guint anim_id =
            wintc_ctl_animation_add_framesheet(
                WINTC_CTL_ANIMATION(anim_connect),
                pixbuf,
                WLAN_CONNECT_ANIM_FRAMES
            );

        gtk_widget_set_size_request(
            anim_connect,
            gdk_pixbuf_get_width(pixbuf),
            gdk_pixbuf_get_height(pixbuf) / WLAN_CONNECT_ANIM_FRAMES
        );

        gtk_box_pack_start(
            GTK_BOX(box_anim),
            anim_connect,
            TRUE,
            FALSE,
            0
        );

        gtk_widget_show(anim_connect);

        wintc_ctl_animation_play(
            WINTC_CTL_ANIMATION(anim_connect),
            anim_id,
            WLAN_CONNECT_ANIM_FRAME_RATE,
            WINTC_CTL_ANIMATION_INFINITE
        );

        g_object_unref(pixbuf);
    }
    else
    {
        wintc_log_error_and_clear(&error);
    }

    g_object_set_data(G_OBJECT(dialog), WLAN_PROGRESS_DATA_BAR,   progress_bar);
    g_object_set_data(G_OBJECT(dialog), WLAN_PROGRESS_DATA_LABEL, label_status);

    g_signal_connect(
        button_cancel,
        "clicked",
        G_CALLBACK(on_button_cancel_clicked),
        dialog
    );

    gtk_window_set_default(GTK_WINDOW(dialog), button_cancel);

    g_object_unref(builder);

    return dialog;
}

void wintc_wlan_progress_dialog_update(
    GtkWidget*      dialog,
    WinTCNetDevice* device
)
{
    GtkWidget* label_status =
        g_object_get_data(G_OBJECT(dialog), WLAN_PROGRESS_DATA_LABEL);
    GtkWidget* progress_bar =
        g_object_get_data(G_OBJECT(dialog), WLAN_PROGRESS_DATA_BAR);

    const gchar* text     = _("Connecting...");
    gdouble      fraction = 0.1f;

    switch (wintc_net_device_get_state(device))
    {
        case WINTC_NET_STATE_CONNECTING:
            text     = _("Waiting for the network...");
            fraction = 0.4f;
            break;

        case WINTC_NET_STATE_ACQUIRING:
            text     = _("Waiting for network to be ready...");
            fraction = 0.7f;
            break;

        default:
            break;
    }

    gtk_label_set_text(GTK_LABEL(label_status), text);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress_bar), fraction);
}

void wintc_wlan_progress_dialog_set_connected(
    GtkWidget* dialog
)
{
    GtkWidget* label_status =
        g_object_get_data(G_OBJECT(dialog), WLAN_PROGRESS_DATA_LABEL);
    GtkWidget* progress_bar =
        g_object_get_data(G_OBJECT(dialog), WLAN_PROGRESS_DATA_BAR);

    gtk_label_set_text(GTK_LABEL(label_status), _("Connected!"));
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress_bar), 1.0f);
}

GtkWidget* wintc_wlan_unsecured_dialog_new(
    GtkWindow*   parent,
    const gchar* title,
    const gchar* ssid
)
{
    GtkBuilder* builder;
    GtkWidget*  dialog;

    GtkWidget* button_cancel  = NULL;
    GtkWidget* button_connect = NULL;
    GtkWidget* label_text     = NULL;

    dialog =
        net_dialog_new_from_resource(
            parent,
            title,
            "/uk/oddmatics/wintc/netshell/wlan-opendlg.ui",
            &builder
        );

    wintc_builder_get_objects(
        builder,
        "button-cancel",  &button_cancel,
        "button-connect", &button_connect,
        "label-text",     &label_text,
        NULL
    );

    gchar* text =
        g_strdup_printf(
            _("You are connecting to the unsecured network \"%s\". Information sent over this network is not encrypted and might be visible to other people."),
            ssid
        );

    gtk_label_set_text(GTK_LABEL(label_text), text);

    g_free(text);

    g_signal_connect(
        button_connect,
        "clicked",
        G_CALLBACK(on_button_ok_clicked),
        dialog
    );
    g_signal_connect(
        button_cancel,
        "clicked",
        G_CALLBACK(on_button_cancel_clicked),
        dialog
    );

    // XP defaults to Cancel here, the user has to deliberately opt in
    //
    gtk_window_set_default(GTK_WINDOW(dialog), button_cancel);
    gtk_widget_grab_focus(button_cancel);

    g_object_unref(builder);

    return dialog;
}

void wintc_net_repair_connection(
    WinTCNetDevice* device,
    const gchar*    connection_name,
    GtkWindow*      parent
)
{
    GtkWidget* dlg =
        wintc_net_repair_dialog_new(device, connection_name);

    if (parent)
    {
        gtk_window_set_transient_for(
            GTK_WINDOW(dlg),
            parent
        );
        gtk_window_set_modal(GTK_WINDOW(dlg), TRUE);
    }

    gtk_widget_show_all(dlg);
}

//
// PRIVATE FUNCTIONS
//
static GtkWidget* net_dialog_new_from_resource(
    GtkWindow*   parent,
    const gchar* title,
    const gchar* resource_path,
    GtkBuilder** out_builder
)
{
    GtkBuilder* builder;
    GtkWidget*  dialog;
    GtkWidget*  main_box = NULL;

    dialog =
        gtk_dialog_new_with_buttons(
            title,
            parent,
            GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
            NULL,
            NULL
        );

    // Owned dialogs don't get a taskbar button in XP
    //
    gtk_window_set_icon_name(GTK_WINDOW(dialog), "network-wireless");
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(dialog), parent != NULL);
    gtk_window_set_position(
        GTK_WINDOW(dialog),
        parent ? GTK_WIN_POS_CENTER_ON_PARENT : GTK_WIN_POS_CENTER
    );
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);

    wintc_widget_add_style_class(dialog, "wintc-net-dialog");

    builder = gtk_builder_new_from_resource(resource_path);

    wintc_lc_builder_preprocess_widget_text(builder);

    wintc_builder_get_objects(
        builder,
        "main-box", &main_box,
        NULL
    );

    gtk_container_add(
        GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))),
        main_box
    );

    *out_builder = builder;

    return dialog;
}

//
// CALLBACKS
//
static void on_button_cancel_clicked(
    WINTC_UNUSED(GtkButton* self),
    gpointer user_data
)
{
    gtk_dialog_response(GTK_DIALOG(user_data), GTK_RESPONSE_CANCEL);
}

static void on_button_ok_clicked(
    WINTC_UNUSED(GtkButton* self),
    gpointer user_data
)
{
    gtk_dialog_response(GTK_DIALOG(user_data), GTK_RESPONSE_OK);
}
