#include <glib.h>
#include <glib/gi18n.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>
#include <wintc/shlang.h>

#include "../public/device.h"
#include "dlgwlkey.h"

//
// PRIVATE ENUMS
//
enum
{
    PROP_NULL,
    PROP_SSID,
    PROP_SECURITY,
    N_PROPERTIES
};

//
// FORWARD DECLARATIONS
//
static void wintc_net_wlan_key_dialog_constructed(
    GObject* object
);
static void wintc_net_wlan_key_dialog_finalize(
    GObject* object
);
static void wintc_net_wlan_key_dialog_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
);

static gboolean wlan_key_is_valid(
    const gchar*      key,
    WinTCWlanSecurity security
);

static void on_button_cancel_clicked(
    GtkButton* self,
    gpointer   user_data
);
static void on_button_connect_clicked(
    GtkButton* self,
    gpointer   user_data
);
static void on_entry_key_changed(
    GtkEditable* self,
    gpointer     user_data
);

//
// STATIC DATA
//
static GParamSpec* wintc_net_wlan_key_dialog_properties[N_PROPERTIES] = { 0 };

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
typedef struct _WinTCNetWlanKeyDialog
{
    GtkWindow __parent__;

    // State
    //
    gboolean          confirmed;
    WinTCWlanSecurity security;
    gchar*            ssid;

    // UI
    //
    GtkWidget* button_cancel;
    GtkWidget* button_connect;
    GtkWidget* entry_confirm;
    GtkWidget* entry_key;
    GtkWidget* label_confirm;
    GtkWidget* label_intro;
    GtkWidget* label_key;
} WinTCNetWlanKeyDialog;

G_DEFINE_TYPE(
    WinTCNetWlanKeyDialog,
    wintc_net_wlan_key_dialog,
    GTK_TYPE_WINDOW
)

static void wintc_net_wlan_key_dialog_class_init(
    WinTCNetWlanKeyDialogClass* klass
)
{
    GObjectClass*   object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);

    object_class->constructed  = wintc_net_wlan_key_dialog_constructed;
    object_class->finalize     = wintc_net_wlan_key_dialog_finalize;
    object_class->set_property = wintc_net_wlan_key_dialog_set_property;

    wintc_net_wlan_key_dialog_properties[PROP_SSID] =
        g_param_spec_string(
            "ssid",
            "Ssid",
            "The SSID of the WLAN to connect to.",
            NULL,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );
    wintc_net_wlan_key_dialog_properties[PROP_SECURITY] =
        g_param_spec_int(
            "security",
            "Security",
            "The security type for the WLAN.",
            WINTC_WLAN_SECURITY_NONE,
            WINTC_WLAN_SECURITY_ENTERPRISE,
            WINTC_WLAN_SECURITY_NONE,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );

    g_object_class_install_properties(
        object_class,
        N_PROPERTIES,
        wintc_net_wlan_key_dialog_properties
    );

    gtk_widget_class_set_template_from_resource(
        widget_class,
        "/uk/oddmatics/wintc/netshell/dlgwlkey.ui"
    );

    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetWlanKeyDialog,
        button_cancel
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetWlanKeyDialog,
        button_connect
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetWlanKeyDialog,
        entry_confirm
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetWlanKeyDialog,
        entry_key
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetWlanKeyDialog,
        label_confirm
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetWlanKeyDialog,
        label_intro
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCNetWlanKeyDialog,
        label_key
    );
}

static void wintc_net_wlan_key_dialog_init(
    WinTCNetWlanKeyDialog* self
)
{
    gtk_widget_init_template(GTK_WIDGET(self));
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_net_wlan_key_dialog_constructed(
    GObject* object
)
{
    G_OBJECT_CLASS(wintc_net_wlan_key_dialog_parent_class)
        ->constructed(object);

    WinTCNetWlanKeyDialog* dlg = WINTC_NET_WLAN_KEY_DIALOG(object);

    gtk_label_set_text_with_mnemonic(
        GTK_LABEL(dlg->label_key),
        _("Network _key:")
    );
    gtk_label_set_text_with_mnemonic(
        GTK_LABEL(dlg->label_confirm),
        _("C_onfirm network key:")
    );

    gtk_label_set_mnemonic_widget(
        GTK_LABEL(dlg->label_key),
        dlg->entry_key
    );
    gtk_label_set_mnemonic_widget(
        GTK_LABEL(dlg->label_confirm),
        dlg->entry_confirm
    );

    wintc_widget_printf(dlg->label_intro, dlg->ssid);

    g_signal_connect(
        dlg->button_cancel,
        "clicked",
        G_CALLBACK(on_button_cancel_clicked),
        dlg
    );
    g_signal_connect(
        dlg->button_connect,
        "clicked",
        G_CALLBACK(on_button_connect_clicked),
        dlg
    );
    g_signal_connect(
        dlg->entry_key,
        "changed",
        G_CALLBACK(on_entry_key_changed),
        dlg
    );

    gtk_window_set_default(GTK_WINDOW(dlg), dlg->button_connect);
    gtk_widget_grab_focus(dlg->entry_key);
}

static void wintc_net_wlan_key_dialog_finalize(
    GObject* object
)
{
    WinTCNetWlanKeyDialog* dlg = WINTC_NET_WLAN_KEY_DIALOG(object);

    g_clear_pointer(&(dlg->ssid), (GDestroyNotify) g_free);

    G_OBJECT_CLASS(wintc_net_wlan_key_dialog_parent_class)
        ->finalize(object);
}

static void wintc_net_wlan_key_dialog_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
)
{
    WinTCNetWlanKeyDialog* dlg = WINTC_NET_WLAN_KEY_DIALOG(object);

    switch (prop_id)
    {
        case PROP_SSID:
            dlg->ssid = g_value_dup_string(value);
            break;

        case PROP_SECURITY:
            dlg->security = g_value_get_int(value);
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_net_wlan_key_dialog_new(
    const gchar*      ssid,
    WinTCWlanSecurity security
)
{
    return GTK_WIDGET(
        g_object_new(
            WINTC_TYPE_NET_WLAN_KEY_DIALOG,
            "ssid",     ssid,
            "security", security,
            NULL
        )
    );
}

const gchar* wintc_net_wlan_key_dialog_get_key(
    WinTCNetWlanKeyDialog* dlg
)
{
    return dlg->confirmed ? 
        gtk_entry_get_text(GTK_ENTRY(dlg->entry_key)) : NULL;
}

//
// PRIVATE FUNCTIONS
//
static gboolean wlan_key_is_valid(
    const gchar*      key,
    WinTCWlanSecurity security
)
{
    gsize len = strlen(key);

    switch (security)
    {
        // WEP keys can also be passphrases, and SAE has no fixed length
        //
        case WINTC_WLAN_SECURITY_WEP:
        case WINTC_WLAN_SECURITY_WPA3:
            return len > 0;

        default:
            break;
    }

    // WPA(2)-PSK: 8-63 character passphrase, or 64 hex digits
    //
    if (len == 64)
    {
        for (gsize i = 0; i < len; i++)
        {
            if (!g_ascii_isxdigit(key[i]))
            {
                return FALSE;
            }
        }

        return TRUE;
    }

    return len >= 8 && len <= 63;
}

//
// CALLBACKS
//
static void on_button_cancel_clicked(
    WINTC_UNUSED(GtkButton* self),
    gpointer user_data
)
{
    WinTCNetWlanKeyDialog* dlg = WINTC_NET_WLAN_KEY_DIALOG(user_data);

    gtk_entry_set_text(GTK_ENTRY(dlg->entry_key), "");

    gtk_window_close(GTK_WINDOW(dlg));
}

static void on_button_connect_clicked(
    WINTC_UNUSED(GtkButton* self),
    gpointer user_data
)
{
    WinTCNetWlanKeyDialog* dlg = WINTC_NET_WLAN_KEY_DIALOG(user_data);

    const gchar* key     = gtk_entry_get_text(GTK_ENTRY(dlg->entry_key));
    const gchar* confirm = gtk_entry_get_text(GTK_ENTRY(dlg->entry_confirm));

    // Same checks as XP, with the same messages
    //
    if (g_strcmp0(key, confirm) != 0)
    {
        wintc_messagebox_show(
            GTK_WINDOW(dlg),
            _(
                "The network keys you typed do not match.\nPlease reenter "
                "the network key in the confirmation text box."
            ),
            gtk_window_get_title(GTK_WINDOW(dlg)),
            WINTC_BUTTONS_OK,
            WINTC_MESSAGE_ERROR
        );

        gtk_entry_set_text(GTK_ENTRY(dlg->entry_confirm), "");
        gtk_widget_grab_focus(dlg->entry_confirm);

        return;
    }

    if (!wlan_key_is_valid(key, dlg->security))
    {
        wintc_messagebox_show(
            GTK_WINDOW(dlg),
            _(
                "The WPA key can be one of the following lengths:\n\n"
                "- Between 8 and 63 characters long\n\n"
                "- Exactly 64 characters long if you only use the characters "
                "0-9 and A-F"
            ),
            gtk_window_get_title(GTK_WINDOW(dlg)),
            WINTC_BUTTONS_OK,
            WINTC_MESSAGE_ERROR
        );

        gtk_widget_grab_focus(dlg->entry_key);

        return;
    }

    dlg->confirmed = TRUE;
    gtk_window_close(GTK_WINDOW(dlg));
}

static void on_entry_key_changed(
    GtkEditable* self,
    gpointer     user_data
)
{
    WinTCNetWlanKeyDialog* dlg = WINTC_NET_WLAN_KEY_DIALOG(user_data);

    gboolean has_key = *(gtk_entry_get_text(GTK_ENTRY(self))) != '\0';

    gtk_widget_set_sensitive(dlg->button_connect, has_key);
    gtk_widget_set_sensitive(dlg->entry_confirm,  has_key);
    gtk_widget_set_sensitive(dlg->label_confirm,  has_key);
}
