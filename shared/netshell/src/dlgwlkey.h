#ifndef __DLGWLKEY_H__
#define __DLGWLKEY_H__

#include <glib.h>
#include <gtk/gtk.h>

#include "../public/device.h"

//
// GTK OOP BOILERPLATE
//
#define WINTC_TYPE_NET_WLAN_KEY_DIALOG (wintc_net_wlan_key_dialog_get_type())

G_DECLARE_FINAL_TYPE(
    WinTCNetWlanKeyDialog,
    wintc_net_wlan_key_dialog,
    WINTC,
    NET_WLAN_KEY_DIALOG,
    GtkWindow
)

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_net_wlan_key_dialog_new(
    const gchar*      ssid,
    WinTCWlanSecurity security
);

const gchar* wintc_net_wlan_key_dialog_get_key(
    WinTCNetWlanKeyDialog* dlg
);

#endif
