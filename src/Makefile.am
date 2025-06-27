AM_CPPFLAGS = \
	$(GTK_CFLAGS) $(APPINDICATOR_CFLAGS)

# Need to silence the dprecated declarations warnings
# GTK-3 deprecates the main widget this program uses...
AM_CFLAGS =\
	 -Wall\
	 -Wno-deprecated-declarations \
	 -g

bin_PROGRAMS = socks-tray

spotify_tray_SOURCES = \
	main.c \
	tray_status_icon.h \
	tray_status_icon.c \
	subprocess.c \
	subprocess.h
	tray_dbus.c \
	tray_dbus.h

spotify_tray_LDFLAGS = \
	$(GTK_LDFLAGS) $(APPINDICATOR_CFLAGS)

spotify_tray_LDADD =  \
	$(GTK_LIBS) $(APPINDICATOR_CFLAGS)

