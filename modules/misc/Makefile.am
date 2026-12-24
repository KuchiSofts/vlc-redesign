miscdir = $(pluginsdir)/misc
misc_PLUGINS =
misc_LTLIBRARIES =
misc_RPATH =
if HAVE_PARTIAL_LINKING
noinst_LTLIBRARIES += $(misc_PLUGINS)
else
misc_LTLIBRARIES += $(misc_PLUGINS)
misc_RPATH += -rpath '$(miscdir)'
endif

libstats_plugin_la_SOURCES = misc/stats.c
misc_PLUGINS += libstats_plugin.la

libaudioscrobbler_plugin_la_SOURCES = misc/audioscrobbler.c
libaudioscrobbler_plugin_la_LIBADD = $(SOCKET_LIBS)
misc_PLUGINS += libaudioscrobbler_plugin.la

libexport_plugin_la_SOURCES = \
	misc/playlist/html.c \
	misc/playlist/m3u.c \
	misc/playlist/xspf.c \
	misc/playlist/export.c
misc_PLUGINS += libexport_plugin.la

libfingerprinter_plugin_la_SOURCES =  \
	misc/webservices/acoustid.c misc/webservices/acoustid.h \
        misc/webservices/json_helper.h \
	misc/fingerprinter.c
libfingerprinter_plugin_la_CPPFLAGS = $(AM_CPPFLAGS) -I$(srcdir)/misc
libfingerprinter_plugin_la_LIBADD = libvlc_json.la $(LIBM)
misc_PLUGINS += libfingerprinter_plugin.la

libgnutls_plugin_la_SOURCES = misc/gnutls.c misc/ca_bundle.h
libgnutls_plugin_la_CFLAGS = $(AM_CFLAGS) $(GNUTLS_CFLAGS)
libgnutls_plugin_la_LIBADD = $(GNUTLS_LIBS)
if HAVE_WIN32
libgnutls_plugin_la_LIBADD += $(SOCKET_LIBS)
endif
libgnutls_plugin_la_LDFLAGS = $(AM_LDFLAGS) $(misc_RPATH)
if HAVE_DARWIN
libgnutls_plugin_la_LDFLAGS += -Wl,-framework,Security,-framework,CoreFoundation
endif
EXTRA_LTLIBRARIES += libgnutls_plugin.la
misc_PLUGINS += $(LTLIBgnutls)

if HAVE_DARWIN
libsecuretransport_plugin_la_SOURCES = misc/securetransport.c
libsecuretransport_plugin_la_CFLAGS = $(AM_CFLAGS) $(SECURETRANSPORT_CFLAGS)
libsecuretransport_plugin_la_LIBADD = $(SECURETRANSPORT_LIBS)
libsecuretransport_plugin_la_LDFLAGS = $(AM_LDFLAGS) $(misc_RPATH) -Wl,-framework,Security,-framework,CoreFoundation
misc_PLUGINS += libsecuretransport_plugin.la
endif


libemscripten_inhibit_plugin_la_SOURCES = misc/inhibit/emscripten.c
if HAVE_EMSCRIPTEN
misc_PLUGINS += libemscripten_inhibit_plugin.la
endif

if HAVE_OSX
libiokit_inhibit_plugin_la_SOURCES = misc/inhibit/iokit-inhibit.c
libiokit_inhibit_plugin_la_LDFLAGS = $(AM_LDFLAGS) -Wl,-framework,CoreFoundation,-framework,IOKit
misc_PLUGINS += libiokit_inhibit_plugin.la
endif

libuikit_inhibit_plugin_la_SOURCES = misc/inhibit/uikit-inhibit.m
libuikit_inhibit_plugin_la_LDFLAGS = $(AM_LDFLAGS) -Wl,-framework,UIKit,-framework,Foundation
libuikit_inhibit_plugin_la_OBJCFLAGS = $(AM_OBJCFLAGS) -fobjc-arc
if HAVE_IOS_OR_TVOS
misc_PLUGINS += libuikit_inhibit_plugin.la
endif
if HAVE_XROS
misc_PLUGINS += libuikit_inhibit_plugin.la
endif

libxdg_screensaver_plugin_la_SOURCES = misc/inhibit/xdg.c
if HAVE_XCB
if !HAVE_WIN32
misc_PLUGINS += libxdg_screensaver_plugin.la
endif
endif

libdbus_screensaver_plugin_la_SOURCES = misc/inhibit/dbus.c
libdbus_screensaver_plugin_la_CFLAGS = $(AM_CFLAGS) $(DBUS_CFLAGS)
libdbus_screensaver_plugin_la_LIBADD = $(DBUS_LIBS)
if HAVE_DBUS
misc_PLUGINS += libdbus_screensaver_plugin.la
endif

libwl_idle_inhibit_plugin_la_SOURCES = misc/inhibit/wl-idle-inhibit.c
nodist_libwl_idle_inhibit_plugin_la_SOURCES = \
	misc/inhibit/idle-inhibit-client-protocol.h \
	misc/inhibit/idle-inhibit-protocol.c
libwl_idle_inhibit_plugin_la_CPPFLAGS = $(AM_CPPFLAGS) -I$(builddir)/misc/inhibit
libwl_idle_inhibit_plugin_la_CFLAGS = $(WAYLAND_CLIENT_CFLAGS)
libwl_idle_inhibit_plugin_la_LIBADD = $(WAYLAND_CLIENT_LIBS)
if HAVE_WAYLAND
misc_PLUGINS += libwl_idle_inhibit_plugin.la
BUILT_SOURCES += $(nodist_libwl_idle_inhibit_plugin_la_SOURCES)
endif

misc/inhibit/idle-inhibit-client-protocol.h: \
		$(WAYLAND_PROTOCOLS)/unstable/idle-inhibit/idle-inhibit-unstable-v1.xml \
		misc/Makefile.am
	$(AM_V_GEN)$(WAYLAND_SCANNER) client-header $< $@

misc/inhibit/idle-inhibit-protocol.c: \
		$(WAYLAND_PROTOCOLS)/unstable/idle-inhibit/idle-inhibit-unstable-v1.xml \
		misc/Makefile.am
	$(AM_V_GEN)$(WAYLAND_SCANNER) private-code $< $@

libaddonsvorepository_plugin_la_SOURCES = \
	misc/addons/vorepository.c misc/addons/xmlreading.h
libaddonsfsstorage_plugin_la_SOURCES = \
	misc/addons/fsstorage.c misc/addons/xmlreading.h
if ENABLE_ADDONMANAGERMODULES
misc_PLUGINS += \
	libaddonsvorepository_plugin.la \
	libaddonsfsstorage_plugin.la
endif

libxml_plugin_la_SOURCES = misc/xml/libxml.c
libxml_plugin_la_CFLAGS = $(AM_CFLAGS) $(LIBXML2_CFLAGS)
libxml_plugin_la_LIBADD = $(LIBXML2_LIBS)
libxml_plugin_la_LDFLAGS = $(AM_LDFLAGS) $(misc_RPATH) $(LDFLAGS_xml)
EXTRA_LTLIBRARIES += libxml_plugin.la
misc_PLUGINS += $(LTLIBxml)

libmedialibrary_plugin_la_SOURCES = \
	misc/medialibrary/medialibrary.cpp \
	misc/medialibrary/MetadataExtractor.cpp \
	misc/medialibrary/entities.cpp \
	misc/medialibrary/Thumbnailer.cpp \
	misc/medialibrary/medialibrary.h \
	misc/medialibrary/cover_track.h \
	misc/medialibrary/playlist_rows.h \
	misc/medialibrary/LazyPreparser.h \
	misc/medialibrary/fs/device.h \
	misc/medialibrary/fs/device.cpp \
	misc/medialibrary/fs/directory.h \
	misc/medialibrary/fs/directory.cpp \
	misc/medialibrary/fs/file.h \
	misc/medialibrary/fs/file.cpp \
	misc/medialibrary/fs/fs.h \
	misc/medialibrary/fs/fs.cpp \
	misc/medialibrary/fs/devicelister.cpp \
	misc/medialibrary/fs/devicelister.h \
	misc/medialibrary/fs/util.h \
	misc/medialibrary/fs/util.cpp

libmedialibrary_plugin_la_CXXFLAGS = $(AM_CXXFLAGS) $(MEDIALIBRARY_CFLAGS)
libmedialibrary_plugin_la_LIBADD = $(MEDIALIBRARY_LIBS)
libmedialibrary_plugin_la_LDFLAGS = $(AM_LDFLAGS) $(misc_RPATH)
EXTRA_LTLIBRARIES += libmedialibrary_plugin.la
misc_PLUGINS += $(LTLIBmedialibrary)

include misc/preparser_serializer/Makefile.am

# The Live TV (IPTV) add-on: its own plugin, with QtCore, that the Qt
# interface finds at run time (include/vlc_iptv.h); a package can leave it out
libiptv_plugin_la_SOURCES = \
	misc/iptv/iptv.cpp \
	misc/iptv/service.cpp misc/iptv/service.hpp \
	misc/iptv/playlist.cpp misc/iptv/playlist.hpp \
	misc/iptv/guide.cpp misc/iptv/guide.hpp \
	misc/iptv/xtream.cpp misc/iptv/xtream.hpp \
	misc/iptv/servers.cpp misc/iptv/servers.hpp \
	misc/iptv/autoguide.cpp misc/iptv/autoguide.hpp \
	misc/iptv/idle_watch.hpp misc/iptv/seal.hpp \
	gui/qt/util/http_request.cpp gui/qt/util/http_request.hpp
nodist_libiptv_plugin_la_SOURCES = misc/iptv/catalog.h
libiptv_plugin_la_CPPFLAGS = $(AM_CPPFLAGS) -I$(builddir)/misc/iptv
libiptv_plugin_la_CXXFLAGS = $(AM_CXXFLAGS) $(IPTV_QT_CFLAGS) -fPIC
# ($(LIBDL): dladdr, dlopen, keeping the plug-in loaded, on a glibc before 2.34)
libiptv_plugin_la_LIBADD = $(IPTV_QT_LIBS) $(LIBZ) $(LIBDL)
# (a list in a code page: misc/iptv/playlist.cpp)
libiptv_plugin_la_LIBADD += $(LTLIBICONV)
# (a provider's list, kept sealed: misc/iptv/seal.hpp)
if HAVE_GCRYPT
libiptv_plugin_la_CXXFLAGS += $(GCRYPT_CFLAGS)
libiptv_plugin_la_LIBADD += $(GCRYPT_LIBS)
endif
if HAVE_REDESIGN_BYTES
# VLC Redesign: the Rust readers of bytes from other people (the answers of
# mDNS) for this plug-in too, from the same crate as the Qt interface's
# (gui/qt/Makefile.am), built here in a folder of its own: the two makes may
# run at once, and cargo locks its folder
iptv_bytes_srcdir = $(top_srcdir)/extras/juxtopposed/rust/redesign-bytes
iptv_bytes_lib = misc/iptv/redesign-bytes/@RUST_TARGET@/release/libredesign_bytes.a
$(iptv_bytes_lib): $(iptv_bytes_srcdir)/src/lib.rs $(iptv_bytes_srcdir)/src/bspatch.rs \
		$(iptv_bytes_srcdir)/src/dns.rs $(iptv_bytes_srcdir)/Cargo.toml $(iptv_bytes_srcdir)/Cargo.lock
	$(AM_V_GEN)CARGO_TARGET_DIR="$(abs_builddir)/misc/iptv/redesign-bytes" RUSTUP_TOOLCHAIN=stable \
		$(CARGO) build --release --offline --locked --target=@RUST_TARGET@ \
		--manifest-path "$(iptv_bytes_srcdir)/Cargo.toml" && touch $@
libiptv_plugin_la_CPPFLAGS += -DHAVE_REDESIGN_BYTES -I$(iptv_bytes_srcdir)
libiptv_plugin_la_LIBADD += $(iptv_bytes_lib)
CLEANFILES += $(iptv_bytes_lib)
clean-local: clean-iptv-bytes
clean-iptv-bytes:
	rm -rf misc/iptv/redesign-bytes
endif
libiptv_plugin_la_LDFLAGS = $(AM_LDFLAGS) $(misc_RPATH)
# the servers' APIs (Jellyfin, Tvheadend...) through the HTTP client of the
# interface: WinHTTP on Windows, libcurl elsewhere
if HAVE_WIN32
libiptv_plugin_la_LIBADD += -lwinhttp
endif
if HAVE_QT_LIBCURL
libiptv_plugin_la_CXXFLAGS += $(QT_LIBCURL_CFLAGS) -DQT_HAS_LIBCURL
libiptv_plugin_la_LIBADD += $(QT_LIBCURL_LIBS)
endif
EXTRA_DIST += misc/iptv/catalog/catalog.json misc/iptv/iptv.pro misc/iptv/embed_catalog.py
# the catalog of the build, in the plugin (a newer one is fetched daily)
misc/iptv/catalog.h: misc/iptv/catalog/catalog.json
	$(AM_V_GEN)mkdir -p misc/iptv && { \
	  echo 'static const char iptv_catalog[] = R"vlcjson('; \
	  cat $(srcdir)/misc/iptv/catalog/catalog.json; \
	  echo ')vlcjson";'; } > $@.tmp && mv -f $@.tmp $@
if HAVE_IPTV
misc_PLUGINS += libiptv_plugin.la
BUILT_SOURCES += misc/iptv/catalog.h
endif
