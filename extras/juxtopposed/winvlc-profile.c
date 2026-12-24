/*****************************************************************************
 * winvlc-profile.c: whose settings a new copy starts with (bin/winvlc.c)
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Windows only. Runs the launcher's own CarryOverSettings() in copies of this
 * program named vlc.exe, in a new folder of the temporary folder, with
 * a registry key of its own in the place of HKCU and HKLM: neither the profiles
 * nor the notes of the user are read or changed.
 *   gcc -municode -O1 -static -Iinclude extras/juxtopposed/winvlc-profile.c -o winvlc-profile.exe -lole32
 *****************************************************************************/

/* (what config.h has) */
#define PACKAGE_NAME "vlc"
#define PACKAGE_VERSION "0"
#define _(text) (text)
/* (the administrators of a test: a group this user may not be in) */
#include <windows.h>
static WELL_KNOWN_SID_TYPE administrators = WinBuiltinAdministratorsSid;
#define WinBuiltinAdministratorsSid administrators
/* (the start of VLC itself: not called, so not linked) */
#define WinMain static __attribute__((unused)) ProgramMain
#include "../../bin/winvlc.c"
#include <sddl.h>

#define TEST_KEY L"Software\\VLC Redesign profile test"
#define MARK "mark="

static wchar_t root[MAX_PATH];
static HKEY user, machine;
static int failed;

static void Path(wchar_t *path, const wchar_t *name)
{
    if (!JoinPath(path, MAX_PATH, root, name))
        exit(2);
}

/* A file and the folders it is in */
static void Put(const wchar_t *name, const char *text)
{
    wchar_t path[MAX_PATH];
    Path(path, name);
    for (wchar_t *p = path + wcslen(root) + 1; (p = wcschr(p, L'\\')) != NULL; p++)
    {
        *p = L'\0';
        CreateDirectoryW(path, NULL);
        *p = L'\\';
    }
    FILE *file = _wfopen(path, L"wb");
    if (file == NULL)
        exit(2);
    fputs(text, file);
    fclose(file);
}

/* A copy whose settings and script carry a mark */
static void Copy(const wchar_t *folder, const char *mark)
{
    static const wchar_t *const names[] = { L"vlc.exe", L"vlc-waveform.exe", L"portable\\vlcrc",
                                            L"portable\\lua\\intf\\luaintf.lua" };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
    {
        wchar_t name[MAX_PATH];
        char text[64];
        JoinPath(name, MAX_PATH, folder, names[i]);
        snprintf(text, sizeof(text), MARK "%s\n", mark);
        Put(name, text);
    }
}

static void Note(const wchar_t *folder, ULONGLONG time)
{
    wchar_t path[MAX_PATH], profile[MAX_PATH];
    Path(path, folder);
    JoinPath(profile, MAX_PATH, path, L"portable");
    /* (one name for a folder, as the launcher notes it) */
    if (GetLongPathNameW(profile, path, MAX_PATH) == 0)
        exit(2);
    if (RegSetKeyValueW(user, PROFILES_KEY, path, REG_QWORD, &time, sizeof(time)) != ERROR_SUCCESS)
        exit(2);
}

/* The same for a profile whose folder was set aside since */
static void NoteOf(const wchar_t *name)
{
    wchar_t profile[MAX_PATH];
    const ULONGLONG time = 5;
    Path(profile, name);
    if (RegSetKeyValueW(user, PROFILES_KEY, profile, REG_QWORD, &time, sizeof(time)) != ERROR_SUCCESS)
        exit(2);
}

static void Installed(HKEY where, const wchar_t *folder)
{
    wchar_t path[MAX_PATH];
    Path(path, folder);
    if (RegSetKeyValueW(where, VLC_REDESIGN_UNINSTALL_KEY, L"InstallLocation", REG_SZ, path,
                        (wcslen(path) + 1) * sizeof(*path)) != ERROR_SUCCESS)
        exit(2);
}

static void Dated2099(const wchar_t *name)
{
    wchar_t path[MAX_PATH];
    Path(path, name);
    const SYSTEMTIME date = { .wYear = 2099, .wMonth = 1, .wDay = 1 };
    FILETIME time;
    SystemTimeToFileTime(&date, &time);
    HANDLE file = CreateFileW(path, FILE_WRITE_ATTRIBUTES, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE || !SetFileTime(file, NULL, NULL, &time))
        exit(2);
    CloseHandle(file);
}

/* The first start of the copy in new\: the mark of the settings it has then,
 * "" for none */
static void Starts(const char *what, const char *wanted)
{
    wchar_t self[MAX_PATH], copy[MAX_PATH], command[MAX_PATH + 16];
    char got[64] = "";
    Put(L"new\\portable\\made", "");
    Path(copy, L"new\\vlc.exe");
    GetModuleFileNameW(NULL, self, MAX_PATH);
    if (!CopyFileW(self, copy, FALSE))
        exit(2);
    swprintf(command, MAX_PATH + 16, L"\"%ls\" start", copy);
    STARTUPINFOW info = { .cb = sizeof(info) };
    PROCESS_INFORMATION process;
    DWORD code = 1;
    if (!CreateProcessW(copy, command, NULL, NULL, FALSE, 0, NULL, NULL, &info, &process))
        exit(2);
    WaitForSingleObject(process.hProcess, 20000);
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    wchar_t path[MAX_PATH];
    Path(path, L"new\\portable\\vlcrc");
    FILE *file = _wfopen(path, L"rb");
    if (file != NULL)
    {
        if (fgets(got, sizeof(got), file) == NULL)
            got[0] = '\0';
        got[strcspn(got, "\r\n")] = '\0';
        fclose(file);
    }
    const char *mark = strncmp(got, MARK, strlen(MARK)) == 0 ? got + strlen(MARK) : got;
    Path(path, L"new\\portable\\lua\\intf\\luaintf.lua");
    const BOOL script = GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
    const BOOL good = code == (wanted[0] == '\0') && strcmp(mark, wanted) == 0 && script == (wanted[0] != '\0');
    printf("%s: %s: \"%s\"%s, exit code %lu\n", good ? "ok" : "FAIL", what, mark, script ? " with its script" : "", code);
    failed += !good;
}

static void Library(const char *what, BOOL wanted)
{
    wchar_t path[MAX_PATH];
    Path(path, L"new\\portable\\ml\\ml.db");
    const BOOL got = GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
    printf("%s: %s: %s\n", got == wanted ? "ok" : "FAIL", what, got ? "with its library" : "without its library");
    failed += got != wanted;
}

static void Remove(const wchar_t *folder)
{
    /* (two zeros end the list) */
    wchar_t list[MAX_PATH + 1] = L"";
    CopyPath(list, MAX_PATH, folder);
    SHFILEOPSTRUCTW op = { .wFunc = FO_DELETE, .pFrom = list, .fFlags = FOF_NO_UI };
    SHFileOperationW(&op);
}

static void Fresh(void)
{
    Remove(root);
    CreateDirectoryW(root, NULL);
    RegDeleteTreeW(user, NULL);
    RegDeleteTreeW(machine, NULL);
}

/* Whether new\portable is the profile of the copy in new\ */
static void Profile(const char *what, BOOL wanted)
{
    wchar_t app[MAX_PATH], portable[MAX_PATH];
    Path(app, L"new");
    Path(portable, L"new\\portable");
    RegOverridePredefKey(HKEY_LOCAL_MACHINE, machine);
    const BOOL got = IsPortableProfile(app, portable);
    RegOverridePredefKey(HKEY_LOCAL_MACHINE, NULL);
    printf("%s: %s: %s\n", got == wanted ? "ok" : "FAIL", what, got ? "the profile" : "not the profile");
    failed += got != wanted;
}

/* Who may change a file or folder itself, not what is in it already */
#define ADMINS_ONLY L"D:P(A;;FA;;;BA)(A;;0x1200a9;;;WD)"
#define EVERYONE L"D:P(A;OICI;FA;;;WD)"
static void Protect(const wchar_t *name, const wchar_t *rights)
{
    wchar_t path[MAX_PATH];
    PSECURITY_DESCRIPTOR security;
    Path(path, name);
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(rights, SDDL_REVISION_1, &security, NULL)
     || !SetFileSecurityW(path, DACL_SECURITY_INFORMATION, security))
        exit(2);
    LocalFree(security);
}

/* The first start of the copy in new\, the one of everyone, whose portable\
 * Setup set aside: the mark the user's own in %APPDATA% has then, "" for
 * none, NULL for none and an error told */
static void Adopts(const char *what, const char *wanted, BOOL protected)
{
    wchar_t self[MAX_PATH], copy[MAX_PATH], command[MAX_PATH + 16], path[MAX_PATH];
    char got[64] = "";
    Path(copy, L"new\\vlc.exe");
    GetModuleFileNameW(NULL, self, MAX_PATH);
    if (!CopyFileW(self, copy, FALSE))
        exit(2);
    Protect(L"new", protected ? ADMINS_ONLY : EVERYONE);
    swprintf(command, MAX_PATH + 16, L"\"%ls\" start", copy);
    STARTUPINFOW info = { .cb = sizeof(info) };
    PROCESS_INFORMATION process;
    DWORD code = 99;
    if (!CreateProcessW(copy, command, NULL, NULL, FALSE, 0, NULL, NULL, &info, &process))
        exit(2);
    WaitForSingleObject(process.hProcess, 20000);
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    Protect(L"new", EVERYONE);
    Path(path, L"appdata\\VLC Redesign\\vlcrc");
    FILE *file = _wfopen(path, L"rb");
    if (file != NULL)
    {
        if (fgets(got, sizeof(got), file) == NULL)
            got[0] = '\0';
        got[strcspn(got, "\r\n")] = '\0';
        fclose(file);
    }
    Path(path, L"new\\portable-shared\\vlcrc");
    const BOOL kept = GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
    const BOOL good = code == (wanted == NULL ? 4 : wanted[0] == '\0') && strcmp(got, wanted ? wanted : "") == 0 && kept;
    printf("%s: %s: \"%s\"%s, exit code %lu\n", good ? "ok" : "FAIL", what, got, kept ? "" : ", the one set aside is gone", code);
    failed += !good;
}

/* new\ as Setup leaves it */
static void SetAside(void)
{
    Fresh();
    Put(L"new\\portable-shared\\vlcrc", MARK "aside\n");
    Put(L"new\\portable-shared\\ml\\ml.db", "library");
    Put(L"new\\portable-shared\\language", "he");
    Installed(machine, L"new");
    Put(L"appdata\\made", "");
}

/* Whether the note of new\portable outlives the start of any copy */
static void Noted(const char *what, BOOL wanted)
{
    HKEY key;
    wchar_t profile[MAX_PATH];
    Path(profile, L"new\\portable");
    if (RegOpenKeyExW(user, PROFILES_KEY, 0, KEY_ALL_ACCESS, &key) != ERROR_SUCCESS)
        exit(2);
    PruneProfiles(key);
    const BOOL got = RegQueryValueExW(key, profile, NULL, NULL, NULL, NULL) == ERROR_SUCCESS;
    RegCloseKey(key);
    printf("%s: %s: %s\n", got == wanted ? "ok" : "FAIL", what, got ? "noted" : "not noted");
    failed += got != wanted;
}

/* What a file says; NULL: there is no such file or folder */
static void Holds(const char *what, const wchar_t *name, const char *wanted)
{
    wchar_t path[MAX_PATH];
    char got[64] = "";
    Path(path, name);
    const BOOL there = GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
    FILE *file = _wfopen(path, L"rb");
    if (file != NULL)
    {
        got[fread(got, 1, sizeof(got) - 1, file)] = '\0';
        fclose(file);
    }
    const BOOL good = wanted == NULL ? !there : there && strcmp(got, wanted) == 0;
    printf("%s: %s: %s\n", good ? "ok" : "FAIL", what, there ? got : "not there");
    failed += !good;
}

static void Keys(void)
{
    if (RegCreateKeyExW(HKEY_CURRENT_USER, TEST_KEY L"\\user", 0, NULL, 0, KEY_ALL_ACCESS, NULL,
                        &user, NULL) != ERROR_SUCCESS
     || RegCreateKeyExW(HKEY_CURRENT_USER, TEST_KEY L"\\machine", 0, NULL, 0, KEY_ALL_ACCESS, NULL,
                        &machine, NULL) != ERROR_SUCCESS)
        exit(2);
}

int wmain(int argc, wchar_t **argv)
{
    Keys();
    if (argc > 1 && wcscmp(argv[1], L"start") == 0)
    {
        if (_wgetenv(L"NOT_AN_ADMINISTRATOR") != NULL)
            administrators = WinBuiltinGuestsSid;
        /* for this process alone */
        if (RegOverridePredefKey(HKEY_CURRENT_USER, user) != ERROR_SUCCESS
         || RegOverridePredefKey(HKEY_LOCAL_MACHINE, machine) != ERROR_SUCCESS)
            return 3;
        DWORD error;
        wchar_t kept[MAX_PATH];
        /* (4: what VLC tells, with an error and a folder) */
        return CarryOverSettings(&error, kept) ? 0 : kept[0] == L'\0' ? 1
             : error != ERROR_SUCCESS && ExistsIn(kept, L"vlcrc") ? 4 : 5;
    }

    wchar_t temp[MAX_PATH], folder[MAX_PATH], name[64];
    DWORD len = GetTempPathW(MAX_PATH, temp);
    if (len == 0 || len >= MAX_PATH)
        return 2;
    /* (the long names, as the registry has them, not "RUNNER~1") */
    len = GetLongPathNameW(temp, folder, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
        return 2;
    folder[wcslen(folder) - 1] = L'\0';
    swprintf(name, 64, L"winvlc-profile-%lu", GetCurrentProcessId());
    if (!JoinPath(root, MAX_PATH, folder, name))
        return 2;

    Fresh();
    Copy(L"vlc-planted", "planted");
    Starts("a copy no one started, next to the new one", "");

    Fresh();
    Copy(L"vlc-zip\\vlc-planted", "planted");
    Starts("a copy no one started, a folder deeper", "");

    Fresh();
    Copy(L"program", "shared");
    Installed(machine, L"program");
    Starts("the shared folder of the copy installed for everyone", "");
    Note(L"program", 5);
    Starts("the same, after this user started it", "");

    Fresh();
    Copy(L"old", "old");
    Note(L"old", 5);
    Starts("the copy this user started last", "old");

    Fresh();
    Copy(L"old", "old");
    Put(L"old\\portable\\ml\\ml.db", "library");
    Note(L"old", 5);
    Starts("the same, with a library", "old");
    Library("a copy that is closed", TRUE);

    Fresh();
    Copy(L"old", "old");
    Put(L"old\\portable\\ml\\ml.db", "library");
    Note(L"old", 5);
    wchar_t library[MAX_PATH];
    Path(library, L"old\\portable\\ml\\ml.db");
    /* (as SQLite opens it) */
    HANDLE open = CreateFileW(library, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              NULL, OPEN_EXISTING, 0, NULL);
    if (open == INVALID_HANDLE_VALUE)
        return 2;
    Starts("the same, while that copy runs", "old");
    Library("a copy that runs", FALSE);
    CloseHandle(open);

    Fresh();
    Copy(L"old", "old");
    Copy(L"older", "older");
    Copy(L"vlc-planted", "planted");
    Note(L"old", 5);
    Note(L"older", 4);
    Dated2099(L"older\\portable\\vlcrc");
    Dated2099(L"vlc-planted\\portable\\vlcrc");
    Starts("the last start counts, not the dates of the files", "old");

    Fresh();
    Copy(L"old", "old");
    Note(L"old", 5);
    Put(L"old\\portable\\standalone", "");
    Starts("a copy that keeps to itself", "");

    /* which folder is the profile: src/win32/profile.h, for the core too */
    Fresh();
    Put(L"new\\portable\\made", "");
    Profile("an empty folder of a copy of one user", TRUE);
    Installed(machine, L"new");
    Profile("the same, installed for everyone (0.9.18)", FALSE);
    Put(L"new\\portable\\setup-choices.ini", "");
    Profile("the same with the answers of Setup alone", FALSE);
    Put(L"new\\portable\\vlcrc", "");
    Profile("the same with settings", TRUE);

    Fresh();
    Copy(L"old", "old");
    Note(L"old", 5);
    Put(L"new\\portable\\vlcrc", MARK "own\n");
    Put(L"new\\portable\\lua\\intf\\luaintf.lua", "");
    Starts("a copy with settings of its own", "own");

    /* (for the processes started here) */
    wchar_t appdata[MAX_PATH];
    Path(appdata, L"appdata");
    SetEnvironmentVariableW(L"APPDATA", appdata);

    SetAside();
    Adopts("everyone's copy that this user never started", "", FALSE);
    NoteOf(L"new\\portable");
    Noted("its settings set aside", TRUE);
    Put(L"appdata\\VLC Redesign\\language", "en");
    Adopts("the same, after this user started it", MARK "aside", FALSE);
    wchar_t taken[MAX_PATH];
    Path(taken, L"appdata\\VLC Redesign\\ml\\ml.db");
    const BOOL library_taken = GetFileAttributesW(taken) != INVALID_FILE_ATTRIBUTES;
    printf("%s: its library\n", library_taken ? "ok" : "FAIL");
    failed += !library_taken;
    Noted("the same, taken over", FALSE);

    /* another user of the PC: an empty %APPDATA%, a note of their own */
    Path(taken, L"appdata");
    Remove(taken);
    Put(L"appdata\\made", "");
    NoteOf(L"new\\portable");
    Put(L"new\\portable-shared-2\\vlcrc", MARK "later\n");
    Adopts("another user, and a later one set aside", MARK "later", FALSE);

    /* a program folder that only an administrator can change */
    SetAside();
    NoteOf(L"new\\portable");
    Adopts("Program Files, a profile no other user can write to (no UAC)", MARK "aside", TRUE);
    SetAside();
    NoteOf(L"new\\portable");
    SetEnvironmentVariableW(L"NOT_AN_ADMINISTRATOR", L"1");
    Adopts("the same, for a user who is no administrator", "", TRUE);
    SetEnvironmentVariableW(L"NOT_AN_ADMINISTRATOR", NULL);
    static const struct { const char *what; const wchar_t *name, *rights; } open_to_all[] = {
        { "Program Files, a profile every user can write to (0.3.1)", L"new\\portable-shared", EVERYONE },
        { "the same, writable and not deletable", L"new\\portable-shared", L"D:P(A;;FA;;;BA)(A;;0x1201bf;;;BU)(A;;0x1200a9;;;WD)" },
        { "the same, new files alone", L"new\\portable-shared", L"D:P(A;;FA;;;BA)(A;;0x1200ab;;;WD)" },
        { "the same, its settings alone", L"new\\portable-shared\\vlcrc", EVERYONE },
    };
    for (size_t i = 0; i < sizeof(open_to_all) / sizeof(open_to_all[0]); i++)
    {
        SetAside();
        NoteOf(L"new\\portable");
        Protect(open_to_all[i].name, open_to_all[i].rights);
        Adopts(open_to_all[i].what, "", TRUE);
        Protect(open_to_all[i].name, EVERYONE);
    }
    /* cut off while it copied: from the start again */
    SetAside();
    NoteOf(L"new\\portable");
    Put(L"appdata\\VLC Redesign.new\\vlcrc", MARK "half\n");
    Put(L"appdata\\VLC Redesign.new\\ml\\ml.db", "half");
    Adopts("a copy cut off", MARK "aside", FALSE);
    Holds("its library", L"appdata\\VLC Redesign\\ml\\ml.db", "library");
    Holds("what was cut off", L"appdata\\VLC Redesign.new", NULL);
    Noted("the same", FALSE);
    /* all over again: nothing changes */
    NoteOf(L"new\\portable");
    Put(L"appdata\\VLC Redesign\\vlcrc", MARK "since\n");
    Adopts("a rerun, after a change", MARK "since", FALSE);

    /* cut off before it was put in place */
    SetAside();
    NoteOf(L"new\\portable");
    Put(L"appdata\\VLC Redesign\\language", "en");
    Put(L"appdata\\VLC Redesign.ready\\vlcrc", MARK "whole\n");
    Put(L"appdata\\VLC Redesign.ready\\language", "he");
    Put(L"appdata\\VLC Redesign.ready\\ml\\ml.db", "ready");
    /* (held, as by an indexer: the one rename fails, nothing changes) */
    Path(library, L"appdata\\VLC Redesign.ready\\ml\\ml.db");
    open = CreateFileW(library, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (open == INVALID_HANDLE_VALUE)
        return 2;
    Adopts("a whole copy with a file that is held", NULL, FALSE);
    Holds("its library", L"appdata\\VLC Redesign.ready\\ml\\ml.db", "ready");
    Holds("the profile's own", L"appdata\\VLC Redesign\\ml", NULL);
    Holds("chosen in Setup", L"appdata\\VLC Redesign\\language", "en");
    Noted("the same", TRUE);
    CloseHandle(open);
    Adopts("the same, not held any more", MARK "whole", FALSE);
    Holds("its library", L"appdata\\VLC Redesign\\ml\\ml.db", "ready");
    Holds("chosen in Setup", L"appdata\\VLC Redesign\\language", "en");
    Holds("what was cut off", L"appdata\\VLC Redesign.ready", NULL);
    Noted("the same", FALSE);

    /* a whole copy beside a profile in use since: both stay as they are */
    SetAside();
    NoteOf(L"new\\portable");
    Put(L"appdata\\VLC Redesign\\vlcrc", MARK "since\n");
    Put(L"appdata\\VLC Redesign.ready\\vlcrc", MARK "whole\n");
    Put(L"appdata\\VLC Redesign.ready\\ml\\ml.db", "ready");
    Adopts("a whole copy beside settings made since", MARK "since", FALSE);
    Holds("no library for them", L"appdata\\VLC Redesign\\ml", NULL);
    Holds("that of the copy", L"appdata\\VLC Redesign.ready\\ml\\ml.db", "ready");

    /* the rest of a library is no part of another one */
    SetAside();
    NoteOf(L"new\\portable");
    Put(L"appdata\\VLC Redesign\\ml\\ml.db-wal", "old");
    Adopts("a profile with an old -wal", MARK "aside", FALSE);
    Holds("not beside the library", L"appdata\\VLC Redesign\\ml\\ml.db-wal", NULL);
    Holds("its library", L"appdata\\VLC Redesign\\ml\\ml.db", "library");
    Holds("the old one", L"appdata\\VLC Redesign.old\\ml\\ml.db-wal", "old");

    /* a profile moved elsewhere, with a junction in its place */
    SetAside();
    NoteOf(L"new\\portable");
    Put(L"other drive\\Settings\\language", "en");
    wchar_t command[2 * MAX_PATH + 64], junction[MAX_PATH];
    Path(junction, L"appdata\\VLC Redesign");
    Path(library, L"other drive\\Settings");
    swprintf(command, 2 * MAX_PATH + 64, L"cmd /c mklink /J \"%ls\" \"%ls\" >nul", junction, library);
    if (_wsystem(command) != 0)
        return 2;
    Adopts("a junction", MARK "aside", FALSE);
    Holds("its folder", L"other drive\\Settings\\ml\\ml.db", "library");
    Holds("chosen in Setup", L"other drive\\Settings\\language", "en");
    if (!(GetFileAttributesW(junction) & FILE_ATTRIBUTE_REPARSE_POINT))
    {
        printf("FAIL: the junction is gone\n");
        failed++;
    }
    RemoveDirectoryW(junction);

    /* a file that can't be read: nothing, and all of it once it can */
    SetAside();
    NoteOf(L"new\\portable");
    Path(library, L"new\\portable-shared\\language");
    open = CreateFileW(library, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (open == INVALID_HANDLE_VALUE)
        return 2;
    Adopts("a file that is locked", NULL, FALSE);
    Holds("its library", L"appdata\\VLC Redesign\\ml\\ml.db", NULL);
    Holds("the part copied", L"appdata\\VLC Redesign.new", NULL);
    Noted("the same", TRUE);
    CloseHandle(open);
    Adopts("the same, not locked any more", MARK "aside", FALSE);
    Holds("the file that was locked", L"appdata\\VLC Redesign\\language", "he");

    SetAside();
    NoteOf(L"new\\portable");
    Put(L"appdata\\VLC Redesign\\vlcrc", MARK "there\n");
    Adopts("settings in %APPDATA% already", MARK "there", FALSE);

    Remove(root);
    RegCloseKey(user);
    RegCloseKey(machine);
    RegDeleteTreeW(HKEY_CURRENT_USER, TEST_KEY);
    printf("whose settings a new copy takes: %d failed\n", failed);
    return failed != 0;
}
