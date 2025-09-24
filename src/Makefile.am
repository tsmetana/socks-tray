AM_CPPFLAGS = \
	$(GTK_CFLAGS) $(GLIB_CFLAGS) $(LIBNOTIFY_CFLAGS)

# Need to silence the dprecated declarations warnings
# GTK-3 deprecates the main widget this program uses...
AM_CFLAGS =\
	 -Wall\
	 -Wno-deprecated-declarations \
	 -g

bin_PROGRAMS = socks-tray

socks_tray_SOURCES = \
	main.c \
	tray_status_icon.h \
	tray_status_icon.c

socks_tray_LDFLAGS = \
	$(GTK_LDFLAGS) $(LIBNOTIFY_LDFLAGS) $(GLIB_LDFLAGS)

socks_tray_LDADD =  \
	$(GTK_LIBS) $(LIBNOTIFY_LIBS) $(GLIB_LIBS)

