#ifdef HAVE_CONFIG_H
#include "../config.h"
#endif

#include <gio/gio.h>
#include "tray_dbus.h"

#define TRAY_SERVICE_NAME "name.smetana.ProxyTray"
#define TRAY_OBJECT_PATH "/name/smetana/ProxyTray"
#define TRAY_INTERFACE "name.smetana.ProxyTray"

static GDBusNodeInfo *introspection_data = NULL;
static const gchar introspection_xml[] =
	"<node>"
	"  <interface name='" TRAY_INTERFACE "'>"
	"  </interface>"
	"</node>";

static void on_bus_acquired(GDBusConnection *connection,
		const gchar *name, gpointer user_data)
{
	guint registration_id;
	GError *err = NULL;

	registration_id = g_dbus_connection_register_object(connection,
			TRAY_OBJECT_PATH,
			introspection_data->interfaces[0],
			NULL, /* method_invocations */
			user_data,  /* user_data */
			NULL,  /* user_data free func */
			&err); /* GError** */
	if (registration_id <= 0) {
		g_critical("Error registering D-Bus interface: %s", err->message);
		g_error_free(err);
	}
}

static void on_name_lost(GDBusConnection *connection,
		const gchar *name, gpointer user_data)
{
	g_critical("Lost D-Bus bus ownership");
}

guint tray_dbus_server_new()
{
	guint owner_id;
	
	if (introspection_data == NULL) {
		introspection_data = g_dbus_node_info_new_for_xml(introspection_xml, NULL);
	}
	owner_id = g_bus_own_name(G_BUS_TYPE_SESSION,
			TRAY_SERVICE_NAME,
			G_BUS_NAME_OWNER_FLAGS_DO_NOT_QUEUE,
			on_bus_acquired,
			NULL, /* on_name_acquired */
			on_name_lost,
			NULL, /* user_data */
			NULL); /* user data free func */

	return owner_id;
}

void tray_dbus_server_destroy(guint owner_id)
{
	if (owner_id != 0)
		g_bus_unown_name(owner_id);
}

gboolean tray_dbus_server_check_running()
{
	GDBusProxy *proxy;
	GError *error = NULL;

	proxy = g_dbus_proxy_new_for_bus_sync(G_BUS_TYPE_SESSION,
			G_DBUS_PROXY_FLAGS_NONE,
			NULL, /* GDBusInterfaceInfo */
			TRAY_SERVICE_NAME,
			TRAY_OBJECT_PATH,
			NULL,
			NULL, /* GCancellable */
			&error);
	if (!proxy || error)
		return FALSE;
	g_object_unref(proxy);

	return TRUE;
}

