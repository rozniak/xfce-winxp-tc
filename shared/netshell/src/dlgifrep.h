#ifndef __DLGIFREP_H__
#define __DLGIFREP_H__

#include <glib.h>
#include <gtk/gtk.h>

#include "../public/device.h"

//
// GTK OOP BOILERPLATE
//
#define WINTC_TYPE_NET_REPAIR_DIALOG (wintc_net_repair_dialog_get_type())

G_DECLARE_FINAL_TYPE(
    WinTCNetRepairDialog,
    wintc_net_repair_dialog,
    WINTC,
    NET_REPAIR_DIALOG,
    GtkWindow
)

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_net_repair_dialog_new(
    WinTCNetDevice* device,
    const gchar*    connection_name
);

#endif
