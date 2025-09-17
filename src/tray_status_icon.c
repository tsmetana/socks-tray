#ifdef HAVE_CONFIG_H
#include "../config.h"
#endif

#include <gtk/gtk.h>
#include <sys/wait.h>
#include <libnotify/notify.h>
#include "tray_status_icon.h"

#define ARGLEN_MAX 64

struct _tray_status_icon_config_s {
	ssh_tunnel_config_t *config;
	GtkStatusIcon *icon;
	gboolean is_running;
	gboolean exit_request;
	GPid pid;
};

typedef struct _tray_status_icon_config_s tray_status_icon_config_t;

/* Gets called when the ssh client exits. */
static void on_child_exit(GPid pid, gint status, gpointer user_data)
{
	tray_status_icon_config_t *tray_config = (tray_status_icon_config_t *)user_data;
	NotifyNotification *notification;

	g_debug("Watched process %d exited", pid);
	tray_config->is_running = FALSE;
	gtk_status_icon_set_from_stock(tray_config->icon, GTK_STOCK_DISCONNECT);
	g_spawn_close_pid(pid);
	if (tray_config->exit_request) {
		tray_config->exit_request = FALSE;
	} else {
		notification = notify_notification_new("SOCKS Proxy", "SOCKS Proxy has exited unexpectedly", NULL);
		notify_notification_show(notification, NULL);
		g_clear_object(&notification);
	}
}

static void kill_ssh_tunnel(tray_status_icon_config_t *tray_config)
{
	tray_config->exit_request = TRUE;
	kill(tray_config->pid, SIGTERM);
}

static GPid spawn_ssh_tunnel(tray_status_icon_config_t *tray_config)
{
	GPid ret = 0;

    char *argv[] = {
        "/usr/bin/ssh",
        "-o",
        "ServerAliveInterval=15",
	    "-N",
        tray_config->config->user && strnlen(tray_config->config->user, ARGLEN_MAX) > 0 ? "-l" : "",
        tray_config->config->user && strnlen(tray_config->config->user, ARGLEN_MAX) > 0 ? tray_config->config->user : "",
        "-D",
        tray_config->config->local_port && strnlen(tray_config->config->local_port, ARGLEN_MAX) > 0 ? tray_config->config->local_port : "",
        tray_config->config->port && strnlen(tray_config->config->port, ARGLEN_MAX) > 0 ? "-p" : "",
        tray_config->config->port && strnlen(tray_config->config->port, ARGLEN_MAX) > 0 ? tray_config->config->port : "",
        tray_config->config->host && strnlen(tray_config->config->host, ARGLEN_MAX) > 0 ? tray_config->config->host : "",
		NULL
    };
	/* FIXME: Some env variables cause ssh-askpass not to show the dialogue, this is a *very* poor workaround */
	char *envp[] = {
		"SSH_ASKPASS=/usr/libexec/openssh/ssh-askpass",
		"SSH_ASKPASS_REQUIRE=force",
		"DISPLAY=:0",
		NULL
	};

    GError *err = NULL;
	g_debug("Spawning ssh client: %s", g_strjoinv(" ", argv));
    ret = g_spawn_async_with_fds(
		NULL, /* working directory */
		argv, /* argv */
		envp, /* envp */
		G_SPAWN_DO_NOT_REAP_CHILD | G_SPAWN_STDERR_TO_DEV_NULL | G_SPAWN_STDOUT_TO_DEV_NULL, /* flags */
		NULL, /* child_setup */
		tray_config, /* user_data */
		&tray_config->pid, /* child pid */
		-1, /* stdin */
		-1, /* stdout */
		-1, /* stderr */
		&err); /* error */
	if (!ret) {
		g_critical("Error spawning ssh client: %s", err->message);
		g_error_free(err);
	} else {
		g_child_watch_add(tray_config->pid, on_child_exit, tray_config);
	}
	
	return ret;
}

void on_quit_activate(GtkWidget *menuitem, gpointer user_data)
{
	tray_status_icon_config_t *tray_config = (tray_status_icon_config_t *)user_data;
	
	tray_config->exit_request = TRUE;
	kill_ssh_tunnel(tray_config);
	gtk_main_quit();
}


/* Right click callback: show popup menu. */
static void on_popup(GtkStatusIcon *icon, guint button,
		guint activate_time, gpointer user_data)
{
	GtkWidget *popup_menu = GTK_WIDGET(user_data);

	gtk_widget_show_all(popup_menu);
	gtk_menu_popup(GTK_MENU(popup_menu), NULL, NULL, NULL, NULL,
		button, activate_time);
}


/* Left click callback: toggle the SOCKS proxy. */
static void on_activate(GtkStatusIcon *icon, gpointer user_data)
{
	tray_status_icon_config_t *tray_config = (tray_status_icon_config_t *)user_data;

	if (tray_config->is_running) {
		g_debug("disconnect");
		kill_ssh_tunnel(tray_config);
		/* The icon change is handled by the child exit callback */
	} else {
		g_debug("connect");
		if (spawn_ssh_tunnel(tray_config)) {
			tray_config->is_running = TRUE;
			gtk_status_icon_set_from_stock(tray_config->icon, GTK_STOCK_CONNECT);
		}
	}
}


/* Tooltip callback. */
static gboolean on_tooltip_query(GtkStatusIcon *status_icon, gint x, gint y,
		gboolean keyboard_mode, GtkTooltip *tooltip, gpointer user_data)
{
	tray_status_icon_config_t *tray_config = (tray_status_icon_config_t *)user_data;
	gchar *tooltip_text;
	tooltip_text = g_strdup_printf("<b>SOCKS Proxy is %s</b>",
		tray_config->is_running ? "connected" : "disconnected");
	gtk_tooltip_set_markup(tooltip, tooltip_text);
	g_free(tooltip_text);

	return TRUE;
}


/* Connect menu item callback. */
static void on_connect_activate(GtkWidget *menuitem, gpointer user_data)
{
	tray_status_icon_config_t *tray_config = (tray_status_icon_config_t *) user_data;
	
	spawn_ssh_tunnel(tray_config);
}


/* Disconnect menu item callback. */
static void on_disconnect_activate(GtkWidget *menuitem, gpointer user_data)
{
	tray_status_icon_config_t *tray_config = (tray_status_icon_config_t *) user_data;
	
	kill_ssh_tunnel(tray_config);
}


/* Set up the right-click popup menu. */
static GtkMenu *new_popup_menu(tray_status_icon_config_t *tray_config)
{
	GtkWidget *popup_menu = gtk_menu_new();
	GtkWidget *connect_menu_item =
		gtk_image_menu_item_new_from_stock(GTK_STOCK_CONNECT, NULL);
	GtkWidget *disconnect_menu_item =
		gtk_image_menu_item_new_from_stock(GTK_STOCK_DISCONNECT, NULL);
	GtkWidget *separator =
		gtk_separator_menu_item_new();
	GtkWidget *quit_menu_item =
		gtk_image_menu_item_new_from_stock(GTK_STOCK_QUIT, NULL);
	
	gtk_menu_shell_append(GTK_MENU_SHELL(popup_menu), connect_menu_item);
	gtk_menu_shell_append(GTK_MENU_SHELL(popup_menu), disconnect_menu_item);
	gtk_menu_shell_append(GTK_MENU_SHELL(popup_menu), separator);
	gtk_menu_shell_append(GTK_MENU_SHELL(popup_menu), quit_menu_item);
	
	g_signal_connect((gpointer) connect_menu_item, "activate",
			G_CALLBACK(on_connect_activate), tray_config);
	g_signal_connect((gpointer) disconnect_menu_item, "activate",
			G_CALLBACK(on_disconnect_activate), tray_config);
	g_signal_connect((gpointer) quit_menu_item, "activate",
			G_CALLBACK(on_quit_activate), tray_config);

	gtk_widget_show_all(GTK_WIDGET(popup_menu));

	return GTK_MENU(popup_menu);
}


void new_tray_icon(ssh_tunnel_config_t *config)
{
	tray_status_icon_config_t *tray_config = g_new0(tray_status_icon_config_t, 1);

	tray_config->config = config;
	tray_config->icon = gtk_status_icon_new();
	g_debug("Tray icon options: host: %s, port: %s, user: %s, local_port: %s",
		config->host, config->port, config->user, config->local_port);
	gtk_status_icon_set_from_stock(tray_config->icon, GTK_STOCK_DISCONNECT);
	gtk_status_icon_set_has_tooltip(tray_config->icon, TRUE);
	gtk_status_icon_set_visible(tray_config->icon, TRUE);
	g_signal_connect((gpointer) tray_config->icon, "popup-menu",
		G_CALLBACK(on_popup), new_popup_menu(tray_config));
	g_signal_connect((gpointer) tray_config->icon, "activate",
		G_CALLBACK(on_activate), tray_config);
	g_signal_connect((gpointer) tray_config->icon, "query-tooltip",
		G_CALLBACK(on_tooltip_query), tray_config);
}
