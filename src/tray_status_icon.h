#ifndef _TRAY_STATUS_ICON_H
#define _TRAY_STATUS_ICON_H

struct _ssh_tunnel_config_s {
    gchar *host;
    gchar *port;
    gchar *user;
    gchar *local_port;
};

typedef struct _ssh_tunnel_config_s ssh_tunnel_config_t;

void new_tray_icon(ssh_tunnel_config_t *config);

#endif
