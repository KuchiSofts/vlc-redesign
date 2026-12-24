# stats module
vlc_modules += {
    'name' : 'stats',
    'sources' : files('stats.c'),
    'plugin_dir' : 'misc',
}

# audioscrobbler module
vlc_modules += {
    'name' : 'audioscrobbler',
    'sources' : files('audioscrobbler.c'),
    'dependencies' : [threads_dep, socket_libs],
    'plugin_dir' : 'misc',
}

# export module
vlc_modules += {
    'name' : 'export',
    'sources' : files(
        'playlist/export.c',
        'playlist/html.c',
        'playlist/m3u.c',
        'playlist/xspf.c',
    ),
    'plugin_dir' : 'misc',
}

# audio fingerprinter module
vlc_modules += {
    'name' : 'fingerprinter',
    'sources' : files(
        'fingerprinter.c',
        'webservices/acoustid.c',
    ),
    'dependencies' : [m_lib],
    'link_with' : vlc_json_lib,
    'plugin_dir' : 'misc',
}

# libxml2 module
libxml2_dep = dependency('libxml-2.0', version: '>= 2.5', required: get_option('libxml2'))
if libxml2_dep.found()
    vlc_modules += {
        'name' : 'xml',
        'sources' : files('xml/libxml.c'),
        'dependencies' : [libxml2_dep],
        'plugin_dir' : 'misc',
    }
endif

# medialibrary module
medialibrary_dep = dependency('medialibrary', version: ['>= 0.15.0', '< 0.16.0'], required: get_option('medialibrary'), method: 'pkg-config')
if medialibrary_dep.found()
    vlc_modules += {
        'name' : 'medialibrary',
        'sources' : files(
            'medialibrary/medialibrary.cpp',
            'medialibrary/MetadataExtractor.cpp',
            'medialibrary/entities.cpp',
            'medialibrary/Thumbnailer.cpp',
            'medialibrary/medialibrary.h',
            'medialibrary/cover_track.h',
            'medialibrary/playlist_rows.h',
            'medialibrary/fs/device.h',
            'medialibrary/fs/device.cpp',
            'medialibrary/fs/directory.h',
            'medialibrary/fs/directory.cpp',
            'medialibrary/fs/file.h',
            'medialibrary/fs/file.cpp',
            'medialibrary/fs/fs.h',
            'medialibrary/fs/fs.cpp',
            'medialibrary/fs/devicelister.cpp',
            'medialibrary/fs/devicelister.h',
            'medialibrary/fs/util.h',
            'medialibrary/fs/util.cpp',
        ),
        'dependencies' : [medialibrary_dep],
        'plugin_dir' : 'misc',
    }
endif


# The Live TV (IPTV) add-on: its own plugin, with QtCore, that the Qt
# interface finds at run time (include/vlc_iptv.h); a package can leave it out
iptv_qt_dep = dependency('qt6', modules: ['Core'], required: false)
# (WinHTTP on Windows, libcurl elsewhere: util/http_request.cpp)
iptv_http_deps = []
iptv_http_args = []
if host_system == 'windows'
    iptv_http_deps += cc.find_library('winhttp')
else
    iptv_curl_dep = dependency('libcurl', required: false)
    if iptv_curl_dep.found()
        iptv_http_deps += iptv_curl_dep
        iptv_http_args += '-DQT_HAS_LIBCURL'
    endif
endif
if get_option('qt').allowed() and iptv_qt_dep.found()
    iptv_catalog_h = custom_target('iptv_catalog_h',
        input: 'iptv/catalog/catalog.json',
        output: 'catalog.h',
        command: [find_program('python3'), files('iptv/embed_catalog.py'), '@INPUT@', '@OUTPUT@'])
    vlc_modules += {
        'name' : 'iptv',
        'sources' : [files(
            'iptv/iptv.cpp',
            'iptv/service.cpp',
            'iptv/playlist.cpp',
            'iptv/guide.cpp',
            'iptv/xtream.cpp',
            'iptv/servers.cpp',
            'iptv/autoguide.cpp',
            # the servers' APIs through the HTTP client of the interface
            '../gui/qt/util/http_request.cpp',
        ), iptv_catalog_h],
        'dependencies' : [iptv_qt_dep, z_dep, iptv_http_deps, gcrypt_dep, dl_lib, iconv_dep],
        'cpp_args' : iptv_http_args,
        'plugin_dir' : 'misc',
    }
endif

# Securetransport
if host_system == 'darwin'
    vlc_modules += {
        'name' : 'securetransport',
        'sources' : files('securetransport.c'),
        'dependencies' : [security_dep, corefoundation_dep],
        'plugin_dir' : 'misc',
    }
endif

# GnuTLS module
gnutls_dep = dependency('gnutls', version: '>= 3.7.0', required: get_option('gnutls'))
if gnutls_dep.found()

    gnutls_darwin_deps = []
    if host_system == 'darwin'
        # In theory these deps should be in the gnutls .pc file,
        # apparently they are missing there.
        gnutls_darwin_deps = [corefoundation_dep, security_dep]
    endif

    vlc_modules += {
        'name' : 'gnutls',
        'sources' : files('gnutls.c'),
        'dependencies' : [gnutls_dep, gnutls_darwin_deps],
        'plugin_dir' : 'misc',
    }
endif

# IOKit inhibit module (macOS only)
if have_osx
    vlc_modules += {
        'name' : 'iokit_inhibit',
        'sources' : files('inhibit/iokit-inhibit.c'),
        'dependencies' : [corefoundation_dep, iokit_dep],
        'plugin_dir' : 'misc',
    }
endif

if have_ios or have_tvos
    vlc_modules += {
        'name' : 'uikit_inhibit',
        'sources' : files('inhibit/uikit-inhibit.m'),
        'dependencies' : [uikit_dep, foundation_dep],
        'objc_args' : ['-fobjc-arc'],
        'plugin_dir' : 'misc',
    }
endif

if get_option('addon_manager')
    # Add-on manager module
    vlc_modules += {
        'name' : 'addonsvorepository',
        'sources' : files('addons/vorepository.c'),
        'plugin_dir' : 'misc',
    }
    # Add-on filesystem storage module
    vlc_modules += {
        'name' : 'addonsfsstorage',
        'sources' : files('addons/fsstorage.c'),
        'plugin_dir' : 'misc',
    }
endif

# Wayland inhibit module
if have_wayland
    # FIXME: Includes are currently set up in a way that they will not
    # include this file correctly. This needs to be fixed.
    wl_inhibit_client_proto = custom_target(
        'idle-inhibit-client-protocol-generator',
        output: 'idle-inhibit-client-protocol.h',
        input: wayland_protocols_dir / 'unstable/idle-inhibit/idle-inhibit-unstable-v1.xml',
        command: [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'],
    )
    wl_inhibit_proto = custom_target(
        'idle-inhibit-protocol-generator',
        output: 'idle-inhibit-protocol.c',
        input: wayland_protocols_dir / 'unstable/idle-inhibit/idle-inhibit-unstable-v1.xml',
        command: [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'],
    )

    vlc_modules += {
        'name' : 'wl_idle_inhibit',
        'sources' : [
            files('inhibit/wl-idle-inhibit.c'),
            wl_inhibit_client_proto,
            wl_inhibit_proto,
        ],
        'dependencies' : [wayland_deps],
        'plugin_dir' : 'misc',
    }
endif

# XCB screensaver inhibit module
if xcb_dep.found()
    vlc_modules += {
        'name' : 'xdg_screensaver',
        'sources' : files('inhibit/xdg.c'),
        'dependencies' : [xcb_dep],
        'plugin_dir' : 'misc',
    }
endif

# DBUS
if dbus_dep.found()
    vlc_modules += {
        'name' : 'dbus_screensaver',
        'sources' : files('inhibit/dbus.c'),
        'dependencies' : [dbus_dep],
        'plugin_dir' : 'misc',
    }
endif

subdir('preparser_serializer')
