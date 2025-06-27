#ifndef _DBUS_SERVER_H
#define _DBUS_SERVER_H

gboolean tray_dbus_server_check_running();
guint tray_dbus_server_new();
void tray_dbus_server_destroy(guint owner_id);

#endif
