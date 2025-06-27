#ifndef _SUBPROCESS_H
#define _SUBPROCESS_H

typedef void (*subprocess_change_cb)(gboolean running);

struct {
    gchar *host;
    gchar *port;
    gchar *user;
    gchar *local_port;
} ssh_tunnel_config_s;

typedef struct ssh_tunnel_config_s ssh_tunnel_config_t;

GPid spawn_ssh_tunnel(ssh_tunnel_config_t *config,
subprocess_change_cb change_cb);



#endif