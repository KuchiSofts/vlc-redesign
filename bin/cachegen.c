/*****************************************************************************
 * cachegen.c: LibVLC plugins cache generator
 *****************************************************************************
 * Copyright (C) 2010 Rémi Denis-Courmont
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <vlc/vlc.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#ifdef HAVE_GETOPT_H
# include <getopt.h>
#endif
#ifdef _WIN32
# include <windows.h>
#endif

#ifdef _WIN32
/* What runs this program may wait for it (the updater for 120 s at most,
 * the ARM64 tests of the CI for 11 minutes, longer than LIMIT_MS, the
 * package scripts without a limit), so a plugin that blocks while
 * it loads (a library of another program injected in this one, a security
 * suite holding the file) must not keep it running for ever. Loading every
 * plugin can take long without blocking, though: after an install or an
 * update each one is a new file, which an antivirus scans as it loads (more
 * than 90 s for all of them on a PC), and a cut at a fixed time left that
 * copy without a cache, loading every plugin at each start where it can't
 * write one (Program Files). So it gives up only once no library has loaded
 * or unloaded for STALL_MS (the old fixed limit: a single slow load is never
 * cut sooner than it was), or after LIMIT_MS in all; after FALLBACK_MS if
 * the loader can't tell it (LdrRegisterDllNotification, Windows Vista and
 * later). */
#define STALL_MS    (90 * 1000)
#define LIMIT_MS    (10 * 60 * 1000)
#define FALLBACK_MS (90 * 1000)
#define TICK_MS     1000

/* The libraries loaded and unloaded so far */
static volatile LONG loads;
static bool counting;

typedef VOID (CALLBACK *dll_notification_cb) (ULONG, const void *, PVOID);
typedef LONG (NTAPI *dll_notification_register) (ULONG, dll_notification_cb,
                                                 PVOID, PVOID *);

/* (called with the loader lock held: it only counts) */
static VOID CALLBACK DllNotified (ULONG reason, const void *data, PVOID opaque)
{
    (void) reason; (void) data; (void) opaque;
    InterlockedIncrement (&loads);
}

/* Milliseconds, without the time the PC was asleep (GetTickCount64 counts
 * it: woken after a sleep during the scan, it ended at once, no cache) */
static ULONGLONG Now (void)
{
    ULONGLONG t; /* (in 100 ns; it fails only on a bad pointer) */
    QueryUnbiasedInterruptTime (&t);
    return t / 10000;
}

static DWORD WINAPI Watchdog (void *data)
{
    SetEvent ((HANDLE) data);
    LONG seen = loads;
    /* (the time that passed, not the ticks slept: a busy PC wakes it late) */
    const ULONGLONG start = Now ();
    ULONGLONG last = start;
    for (;;)
    {
        Sleep (TICK_MS);
        const ULONGLONG now = Now ();
        const LONG count = loads;
        if (count != seen)
        {
            seen = count;
            last = now;
        }
        if (counting ? now - last >= STALL_MS || now - start >= LIMIT_MS
                     : now - start >= FALLBACK_MS)
            break;
    }
    fputs ("vlc-cache-gen: the plugins did not load in time\n", stderr);
    /* not ExitProcess(): the loader lock may be held by the hung load */
    TerminateProcess (GetCurrentProcess (), 2);
    return 0;
}

static void StartWatchdog (void)
{
    HMODULE ntdll = GetModuleHandleW (L"ntdll.dll");
    dll_notification_register reg = ntdll == NULL ? NULL :
        (dll_notification_register) (void (*) (void))
            GetProcAddress (ntdll, "LdrRegisterDllNotification");
    PVOID cookie;
    counting = reg != NULL && reg (0, DllNotified, NULL, &cookie) >= 0;

    HANDLE started = CreateEvent (NULL, TRUE, FALSE, NULL);
    if (started == NULL)
        return;
    HANDLE thread = CreateThread (NULL, 0, Watchdog, started, 0, NULL);
    /* running before the plugins load: a new thread needs the loader lock */
    if (thread != NULL)
    {
        if (WaitForSingleObject (started, 5000) == WAIT_OBJECT_0)
            CloseHandle (started);
        CloseHandle (thread);
    }
    else
        CloseHandle (started);
}
#endif

static void version (void)
{
    puts ("LibVLC plugins cache generation version "VERSION);
}

static void usage (const char *path)
{
    printf (
"Usage: %s <path>\n"
"Generate the LibVLC plugins cache for the specified plugins directory.\n",
            path);
}

int main (int argc, char *argv[])
{
#ifdef HAVE_GETOPT_H
    static const struct option opts[] =
    {
        { "help",       no_argument,       NULL, 'h' },
        { "version",    no_argument,       NULL, 'V' },
        { NULL,         no_argument,       NULL, '\0'}
    };

    int c;

    while ((c = getopt_long (argc, argv, "hV", opts, NULL)) != -1)
        switch (c)
        {
            case 'h':
                usage (argv[0]);
                return 0;
            case 'V':
                version ();
                return 0;
            default:
                usage (argv[0]);
                return 1;
        }
#else
    int optind = 1;
#endif

#ifdef _WIN32
    StartWatchdog ();
#endif

    for (int i = optind; i < argc; i++)
    {
        const char *path = argv[i];

        if (setenv ("VLC_PLUGIN_PATH", path, 1))
            abort ();

        const char *vlc_argv[5];
        int vlc_argc = 0;

        vlc_argv[vlc_argc++] = "--quiet";
        /* not the settings of the user: their interfaces (web, console),
         * one instance mode and VLM would start in this program too */
        vlc_argv[vlc_argc++] = "--ignore-config";
        vlc_argv[vlc_argc++] = "--reset-plugins-cache";
        vlc_argv[vlc_argc++] = "--"; /* end of options */
        vlc_argv[vlc_argc] = NULL;

        libvlc_instance_t *vlc = libvlc_new (vlc_argc, vlc_argv);
        if (vlc == NULL)
            return 1;
        libvlc_release(vlc);
    }

    return 0;
}
