#ifdef HAVE_CONFIG_H
#include "../config.h"
#endif

#include <gtk/gtk.h>
#include "subprocess.h"
#include "tray_status_icon.h"

static gboolean is_running = FALSE;


void on_quit_activate(GtkWidget *menuitem, gpointer user_data)
{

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
	ssh_tunnel_config_t *config = (ssh_tunnel_config_t *) user_data;

	if (is_running) {
		g_debug("disconnect");

		is_running = FALSE;
	} else {
		g_debug("connect");
		spawn_ssh_tunnel(config, on_child_exit);
		is_running = TRUE;
	}
}

static gboolean on_tooltip_query(GtkStatusIcon *status_icon, gint x, gint y,
		gboolean keyboard_mode, GtkTooltip *tooltip, gpointer user_data)
{
	gchar *tooltip_text;
	tooltip_text = g_strdup_printf("<b>SOCKS Proxy is </b>\n");
	gtk_tooltip_set_markup(tooltip, tooltip_text);
	g_free(tooltip_text);

	return TRUE;
}



/* Set up the right-click popup menu. */
static GtkMenu *new_popup_menu(ssh_tunnel_config_t *config)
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
			G_CALLBACK(on_connect_activate), config);
	g_signal_connect((gpointer) disconnect_menu_item, "activate",
			G_CALLBACK(on_disconnect_activate), config);
	g_signal_connect((gpointer) quit_menu_item, "activate",
			G_CALLBACK(on_quit_activate), NULL);

	gtk_widget_show_all(GTK_WIDGET(popup_menu));

	return GTK_MENU(popup_menu);
}


void new_tray_icon(ssh_tunnel_config_t *config)
{
	GtkStatusIcon *tray_icon = gtk_status_icon_new();

	gtk_status_icon_set_from_stock(tray_icon, GTK_STOCK_DISCONNECT);
	gtk_status_icon_set_has_tooltip(tray_icon, TRUE);
	gtk_status_icon_set_visible(tray_icon, TRUE);
	g_signal_connect((gpointer) tray_icon, "popup-menu",
		G_CALLBACK(on_popup), new_popup_menu(config));
	g_signal_connect((gpointer) tray_icon, "activate",
		G_CALLBACK(on_activate), config);
	g_signal_connect((gpointer) tray_icon, "query-tooltip",
		G_CALLBACK(on_tooltip_query), NULL);

}
