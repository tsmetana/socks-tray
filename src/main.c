#ifdef HAVE_CONFIG_H
#include "../config.h"
#endif

#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <libnotify/notify.h>

#include "tray_status_icon.h"
#include "tray_dbus.h"

#define SSH_CLIENT_PATH "ssh"
#define SSH_LOCAL_PORT "9093"
#define SSH_REMOTE_HOST "localhost"
#define SSH_REMOTE_USER "proxy"
#define SSH_REMOTE_PORT "22"
#define CONFIG_FILENAME "socks-tray.conf"


int main(int argc, char **argv)
{
	gchar *ssh_remote_host_opt = NULL;
	gchar *ssh_remote_user_opt = NULL;
	gchar *ssh_local_port_opt = NULL;
	gchar *ssh_remote_port_opt = NULL;
	gchar **ssh_args_opt = NULL;
	GOptionEntry entries[] = {
		{"ssh-local-port", 'l', 0, G_OPTION_ARG_STRING, &ssh_local_port_opt,
			"Local port to listen on for SOCKS proxy, default \""
				SSH_LOCAL_PORT "\"",
			"<port>"},
		{"ssh-remote-host", 'r', 0, G_OPTION_ARG_STRING, &ssh_remote_host_opt,
			"Remote host to forward to, default \""
				SSH_REMOTE_HOST "\"",
			"<host>"},
		{"ssh-remote-port", 'p', 0, G_OPTION_ARG_STRING, &ssh_remote_port_opt,
			"Remote port to forward to, default \""
				SSH_REMOTE_PORT "\"",
			"<port>"},
		{"ssh-remote-user", 'u', 0, G_OPTION_ARG_STRING, &ssh_remote_user_opt,
			"Remote user to forward to, default \""
				SSH_REMOTE_USER "\"",
			"<user>"},
		{G_OPTION_REMAINING, 0, 0, G_OPTION_ARG_STRING_ARRAY,
			&ssh_args_opt,
			"The rest of the command line will be passed "
				"to the ssh client as arguments",
			""},
		{NULL}
	};
	GError *err = NULL;
	GOptionContext *context;
	guint bus_id;
	ssh_tunnel_config_t config;

	/* Parse command line options */
	context = g_option_context_new("- system SOCKS proxy tray icon indicator");
	g_option_context_set_summary(context, "Anything after the \"--\" option "
			"would be passed to the called client application as arguments.");
	g_option_context_add_group(context, gtk_get_option_group(TRUE));
	g_option_context_add_main_entries(context, entries, NULL);
	g_option_context_parse(context, &argc, &argv, &err);
	g_option_context_free(context);

	config.host = ssh_remote_host_opt ? g_strdup(ssh_remote_host_opt) : g_strdup(SSH_REMOTE_HOST);
	config.port = ssh_remote_port_opt ? g_strdup(ssh_remote_port_opt) : g_strdup(SSH_REMOTE_PORT);
	config.user = ssh_remote_user_opt ? g_strdup(ssh_remote_user_opt) : g_strdup(SSH_REMOTE_USER);
	config.local_port = ssh_local_port_opt ? g_strdup(ssh_local_port_opt) : g_strdup(SSH_LOCAL_PORT);

	g_debug("Tray icon options: host: %s, port: %s, user: %s, local_port: %s",
		config.host, config.port, config.user, config.local_port);
	if (tray_dbus_server_check_running()) {
		g_debug("Another instance of the tray-icon is already running");
		return 0;
	}
	if ((bus_id = tray_dbus_server_new()) == 0) {
		g_critical("Error starting D-Bus server");
		return 1;
	}
	notify_init("SOCKS Proxy");
	gtk_init(&argc, &argv);

	/* Set up the tray status icon */
	new_tray_icon(&config);
	/* Start the main loop */
	gtk_main();
	tray_dbus_server_destroy(bus_id);
	notify_uninit();

	return 0;
}

