#ifdef HAVE_CONFIG_H
#include "../config.h"
#endif

#include <glib.h>
#include <gio/gio.h>
#include <signal.h>

#include "subprocess.h"

/* Gets called when the ssh client exits. */
static void on_child_exit(GPid pid, gint status, gpointer user_data)
{
	g_debug("Watched process %d exited", pid);
	waitpid((pid_t) pid, NULL, 0);
	g_spawn_close_pid(pid);

	(change_cb *)user_data(FALSE);
}

void kill_ssh_tunnel(GPid pid)
{
	kill(pid, SIGTERM);
}

GPid spawn_ssh_tunnel(ssh_tunnel_config_t *config,
		subprocess_change_cb change_cb)
{
	GPid pid;
    char *argv[] = {
        "ssh",
        "-o",
        "ServerAliveInterval=15",
        "-N",
        "-l",
        config->user,
        "-D",
        config->local_port,
        "-p",
        config->port,
        config->host,
        config->port,
    };
    GError *err = NULL;

    g_spawn_async(NULL, argv, NULL, G_SPAWN_DO_NOT_REAP_CHILD,
			NULL, NULL, &pid, NULL, NULL, &err);
	if (!err) {
		g_child_watch_add(pid, on_child_exit, change_cb);
        change_cb(TRUE);
	} else {
		g_critical("Error spawning ssh client: %s", err->message);
		g_error_free(err);
	}
    return pid;
}