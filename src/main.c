#ifdef HAVE_CONFIG_H
#include "../config.h"
#endif

#include <gtk/gtk.h>
#include <fcntl.h>
#include <glib/gstdio.h>
#include <glib-unix.h>
#include <libnotify/notify.h>

#include "tray_status_icon.h"

#define SSH_CLIENT_PATH "ssh"
#define SSH_LOCAL_PORT "9093"
#define SSH_REMOTE_HOST "localhost"
#define SSH_REMOTE_USER "proxy"
#define SSH_REMOTE_PORT "22"
#define CONFIG_FILENAME "socks-tray.conf"
#define LOCK_FILE_NAME "socks-tray.lock"

static gboolean quit_on_signal(gpointer user_data)
{
	gtk_main_quit();
	return FALSE;
}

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
	ssh_tunnel_config_t config;
	gchar *lock_file_path;
	gint lock_file_fd;

	/* Parse command line options */
	context = g_option_context_new("- system SOCKS proxy tray icon indicator");
	g_option_context_set_summary(context, "Anything after the \"--\" option "
			"would be passed to the called client application as arguments.");
	g_option_context_add_group(context, gtk_get_option_group(TRUE));
	g_option_context_add_main_entries(context, entries, NULL);
	g_option_context_parse(context, &argc, &argv, &err);
	g_option_context_free(context);

	lock_file_path = g_strdup_printf("%s/%s", g_get_user_runtime_dir(), LOCK_FILE_NAME);
	if ((lock_file_fd = g_open(lock_file_path, O_CREAT | O_EXCL | O_RDWR, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH)) <= 0) {
		gint retval = 0;

		if (errno == EEXIST) {
			g_warning("Lock file \"%s\" found: Another instance of socks-tray is already running",
				lock_file_path);
		} else {
			g_warning("Failed to create lockfile");
			retval = 2;
		}
		g_free(lock_file_path);

		return retval;
	}
	g_debug("Lock file: %s", lock_file_path);
	g_fsync(lock_file_fd);

	/* This ensures the lockfile gets removed when terminated by "non-violent" signals */
	g_unix_signal_add(SIGINT, quit_on_signal, NULL);
	g_unix_signal_add(SIGTERM, quit_on_signal, NULL);

	config.host = ssh_remote_host_opt ? g_strdup(ssh_remote_host_opt) : g_strdup(SSH_REMOTE_HOST);
	config.port = ssh_remote_port_opt ? g_strdup(ssh_remote_port_opt) : g_strdup(SSH_REMOTE_PORT);
	config.user = ssh_remote_user_opt ? g_strdup(ssh_remote_user_opt) : g_strdup(SSH_REMOTE_USER);
	config.local_port = ssh_local_port_opt ? g_strdup(ssh_local_port_opt) : g_strdup(SSH_LOCAL_PORT);

	g_debug("Tray icon options: host: %s, port: %s, user: %s, local_port: %s",
		config.host, config.port, config.user, config.local_port);
	notify_init("SOCKS Proxy");
	gtk_init(&argc, &argv);

	/* Set up the tray status icon */
	new_tray_icon(&config);
	/* Start the main loop */
	gtk_main();
	/* Cleanup */
	notify_uninit();
	g_unlink(lock_file_path);
	g_free(lock_file_path);
	g_close(lock_file_fd, NULL);

	return 0;
}

