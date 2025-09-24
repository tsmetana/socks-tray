dnl Process this file with autoconf to produce a configure script.
AC_INIT([socks-tray],[0.0.1],[],[])
AM_INIT_AUTOMAKE([foreign])
AC_PREREQ([2.72])
AC_CONFIG_HEADERS(config.h)
AC_USE_SYSTEM_EXTENSIONS
CFLAGS="$CFLAGS"
AC_SUBST(CFLAGS)
AC_PROG_CC
AC_CHECK_INCLUDES_DEFAULT
AC_PROG_EGREP


PKG_CHECK_MODULES(GTK, gtk+-3.0,,)
PKG_CHECK_MODULES(GLIB, glib-2.0,,)
PKG_CHECK_MODULES(LIBNOTIFY, libnotify,,)

AC_SUBST([BUILD_DATE], $(LC_ALL=C date +"%a %b %d %Y"))

AC_CONFIG_FILES([
Makefile
src/Makefile
socks-tray.spec
])
AC_OUTPUT
