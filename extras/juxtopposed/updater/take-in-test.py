# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
"""Test of "an update taken in from the user's folder" (vlc-redesign-update.c, --from).

The program takes nothing but what the release key signs, so the test has a
key of its own: a copy of the program built with it, never packaged.

  python take-in-test.py prepare <dir>
      Writes <dir>/key.pem (a new P-256 key), <dir>/redesign_update_key.h (its
      public half, in place of modules/gui/qt/util's), <dir>/update.rc (the
      version resource, as version 0.9.20) and <dir>/vlc.c (a stand-in for
      vlc.exe that notes how it was started). Then build, with MinGW:
        windres -i <dir>/update.rc -o <dir>/update-rc.o
        gcc -O2 -Wall -municode -mwindows -static -I <dir> -I modules/gui/qt/util \
            -o <dir>/vlc-redesign-update.exe extras/juxtopposed/updater/vlc-redesign-update.c \
            extras/juxtopposed/updater/logo-icons.c <dir>/update-rc.o \
            -ladvapi32 -lshell32 -lole32 -luuid -lwindowscodecs
        gcc -O2 -municode -mwindows -static -o <dir>/vlc.exe <dir>/vlc.c

  python take-in-test.py run <dir>
      Runs every case in <dir>/cases, with the user's own rights (a folder the
      user can write needs no more). Exit 0 when all pass.

Needs openssl on the PATH (Git for Windows has one).
"""
import hashlib, importlib.util, os, shutil, subprocess, sys, time

OLD, NEW = '0.9.20', '0.9.21'
VLC_C = r'''#include <windows.h>
#include <stdio.h>
int wmain(int argc, wchar_t **argv)
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    wcscpy(wcsrchr(path, L'\\') + 1, L"started.txt");
    FILE *f = _wfopen(path, L"w, ccs=UTF-8");
    for (int i = 1; f && i < argc; ++i)
        fwprintf(f, L"%ls\n", argv[i]);
    if (f)
        fclose(f);
    return 0;
}
'''


def sha(data):
    return hashlib.sha256(data).hexdigest()


def openssl(*args, data=None):
    return subprocess.run(('openssl',) + args, input=data, capture_output=True, check=True).stdout


def prepare(folder):
    os.makedirs(folder, exist_ok=True)
    key = os.path.join(folder, 'key.pem')
    openssl('ecparam', '-name', 'prime256v1', '-genkey', '-noout', '-out', key)
    # (the end of the DER public key: 04, X, Y)
    point = openssl('ec', '-in', key, '-pubout', '-outform', 'DER')[-64:]
    rows = [', '.join('0x%02x' % b for b in point[i:i + 8]) for i in range(0, 64, 8)]
    with open(os.path.join(folder, 'redesign_update_key.h'), 'w', newline='\n') as f:
        f.write('/* a test key: never the release key, never packaged */\n'
                'static const unsigned char vlc_redesign_update_key[64] = {\n    '
                + ',\n    '.join(rows) + '\n};\n')
    here = os.path.dirname(os.path.abspath(__file__))
    rc = open(os.path.join(here, 'vlc-redesign-update.rc.in'), encoding='utf-8').read()
    rc = (rc.replace('@REDESIGN_VERSION_NUMBER@', OLD.replace('.', ',') + ',0')
            .replace('@REDESIGN_VERSION@', OLD).replace('@COPYRIGHT_YEARS@', '1996-2026'))
    with open(os.path.join(folder, 'update.rc'), 'w', newline='\n', encoding='utf-8') as f:
        f.write(rc)
    with open(os.path.join(folder, 'vlc.c'), 'w', newline='\n') as f:
        f.write(VLC_C)
    print('prepared', folder)


def sign(key, data):
    """ECDSA P-256 over SHA-256 as r then s, 32 bytes each (openssl gives DER)."""
    der = openssl('dgst', '-sha256', '-sign', key, data=data)
    at = 2 + (der[1] & 0x7f if der[1] & 0x80 else 0)
    parts = []
    for _ in range(2):
        assert der[at] == 2
        n = der[at + 1]
        parts.append(der[at + 2:at + 2 + n].lstrip(b'\0').rjust(32, b'\0'))
        at += 2 + n
    return parts[0] + parts[1]


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)


class Case:
    """An installed copy of OLD, a stage of the user's for NEW, and the release that signs it."""

    def __init__(self, root, name, helper, vlc, key):
        self.name, self.key = name, key
        self.app = os.path.join(root, name, 'app')
        self.stage = os.path.join(root, name, 'stage')
        shutil.rmtree(os.path.join(root, name), ignore_errors=True)
        self.helper = open(helper, 'rb').read()
        same = {'vlc.exe': open(vlc, 'rb').read(), 'vlc-redesign-update.exe': self.helper,
                'lua/x.lua': b'-- the same in both versions\n'}
        self.old = dict(same, **{'libvlc.dll': b'old core ' * 9000, 'plugins/a/liba_plugin.dll': b'old plugin'})
        self.new = dict(same, **{'libvlc.dll': b'new core ' * 9000, 'plugins/a/liba_plugin.dll': b'new plugin!',
                                 'plugins/misc/libiptv_plugin.dll': b'the add-on Setup may leave out'})
        self.extra = {'plugins/old/libold_plugin.dll': b'gone in the new version', 'unins000.exe': b'uninstaller'}
        for rel, data in {**self.old, **self.extra}.items():
            write(os.path.join(self.app, rel), data)
        self.staged = {rel: data for rel, data in self.new.items()
                       if self.old.get(rel) != data and 'iptv' not in rel}
        self.removed = ['plugins/old/libold_plugin.dll']
        self.version = NEW

    def publish(self, version=None, files=None):
        """The stage as VLC writes it, with the signed proof of the release."""
        version = version or self.version
        files = self.new if files is None else files
        for rel, data in self.staged.items():
            write(os.path.join(self.stage, 'staged', rel), data)
        write(os.path.join(self.stage, 'removed.txt'), '\n'.join(self.removed).encode())
        listing = ''.join('%s %d %s\n' % (sha(d), len(d), rel) for rel, d in sorted(files.items())).encode()
        sums = ('%s  vlc-redesign-%s-win64.zip\n%s  vlc-redesign-%s-files.txt\n'
                % ('0' * 64, version, sha(listing), version)).encode()
        write(os.path.join(self.stage, 'files.txt'), listing)
        write(os.path.join(self.stage, 'SHA256SUMS.txt'), sums)
        write(os.path.join(self.stage, 'SHA256SUMS.txt.sig'), sign(self.key, sums))

    def run(self, version=None, stage=None, more=()):
        exe = os.path.join(self.app, 'vlc-redesign-update.exe')
        return subprocess.run([exe, '--from', stage or self.stage, '--version', version or self.version,
                               '--pid', '0', *more], timeout=120).returncode

    def files(self):
        found = {}
        for folder, _, names in os.walk(self.app):
            for n in names:
                rel = os.path.relpath(os.path.join(folder, n), self.app).replace(os.sep, '/')
                if not rel.startswith('.update/') and rel != 'started.txt':
                    found[rel] = open(os.path.join(folder, n), 'rb').read()
        return found

    def log(self):
        try:
            return open(os.path.join(self.app, '.update', 'update.log'), encoding='utf-8-sig').read()
        except OSError:
            return ''


failures = []


def check(case, what, ok):
    print('  %s %s: %s' % ('ok  ' if ok else 'FAIL', case.name, what))
    if not ok:
        failures.append('%s: %s' % (case.name, what))
        print('    log: ' + case.log().replace('\n', '\n         '))


def untouched(case, code):
    """Refused: the copy as it was, the installer named for the next time, no stage left in it."""
    check(case, 'refused (exit %d)' % code, code == 1)
    check(case, 'the copy is as it was', case.files() == {**case.old, **case.extra})
    failed = os.path.join(case.app, '.update', 'failed.txt')
    check(case, 'failed.txt names the version', os.path.exists(failed) and open(failed).read() == case.version)
    check(case, 'nothing left staged in the copy', not os.path.exists(os.path.join(case.app, '.update', 'staged')))


def run(folder):
    folder = os.path.abspath(folder)
    helper, vlc, key = (os.path.join(folder, n) for n in ('vlc-redesign-update.exe', 'vlc.exe', 'key.pem'))
    root = os.path.join(folder, 'cases')
    new = lambda name: Case(root, name, helper, vlc, key)

    c = new('good')
    c.publish()
    # the list the release tool writes is the one this test gives the program
    tool = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'release', 'make-delta.py')
    package, dist = (os.path.join(root, c.name, n) for n in ('package', 'dist'))
    for rel, data in c.new.items():
        write(os.path.join(package, rel), data)
    os.makedirs(dist)
    made = subprocess.run([sys.executable, tool, 'files', package, NEW, dist], capture_output=True)
    listing = os.path.join(dist, 'vlc-redesign-%s-files.txt' % NEW)
    check(c, "the release tool's list of these files is the same, byte for byte",
          made.returncode == 0 and os.path.exists(listing)
          and open(listing, 'rb').read() == open(os.path.join(c.stage, 'files.txt'), 'rb').read())
    # and it stops on a name the program would not take from a list
    spec = importlib.util.spec_from_file_location('make_delta', tool)
    make_delta = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(make_delta)
    refused = ['portable/vlcrc', '.update/x', 'a/../b', 'a/./b', 'a/b.', 'a /b', 'a~1/b', 'C:/x', 'a\\b', '/a',
               'a/', 'a//b', ' a', 'caf\u00e9.txt', 'x' * 151]
    check(c, 'the release tool refuses the names the program refuses',
          all(make_delta.listable(r) for r in list(c.new) + ['x' * 150])
          and not any(make_delta.listable(r) for r in refused))
    stage_before = sorted(os.listdir(os.path.join(c.stage, 'staged')))
    # (told to open VLC again, on a media: it never does)
    code = c.run(more=['--relaunch', '--resume', 'file:///C:/a%20b.mp4', '--time', '42'])
    expected = {rel: d for rel, d in c.new.items() if 'iptv' not in rel}
    expected['unins000.exe'] = c.extra['unins000.exe']
    check(c, 'applied (exit %d)' % code, code == 0)
    check(c, 'the copy is the release, the old plugin gone, the uninstaller kept', c.files() == expected)
    check(c, "the user's stage is not written to", sorted(os.listdir(os.path.join(c.stage, 'staged'))) == stage_before)
    check(c, 'no failed.txt', not os.path.exists(os.path.join(c.app, '.update', 'failed.txt')))
    check(c, 'VLC is not opened by it', not os.path.exists(os.path.join(c.app, 'started.txt')))

    # nothing is left to do (the files are the release's already): told to
    # open VLC again, it still never does
    c = new('nothing-left')
    for rel, data in c.new.items():
        if 'iptv' not in rel:
            write(os.path.join(c.app, rel), data)
    os.remove(os.path.join(c.app, 'plugins', 'old', 'libold_plugin.dll'))
    c.staged, c.removed = {}, []
    c.publish()
    code = c.run(more=['--relaunch', '--resume', 'file:///C:/a%20b.mp4', '--time', '42'])
    check(c, 'nothing to do (exit %d)' % code, code == 0)
    check(c, 'the copy is the release', c.files() == expected)
    check(c, 'VLC is not opened by it', not os.path.exists(os.path.join(c.app, 'started.txt')))

    # one job a run: a run that takes in, or makes the cache, never waits and opens VLC
    c = new('two-jobs')
    c.publish()
    code = c.run(more=['--wait', '1', '--resume', 'file:///C:/a%20b.mp4'])
    check(c, '--from with --wait refused (exit %d)' % code, code == 2)
    code = subprocess.run([os.path.join(c.app, 'vlc-redesign-update.exe'), '--cache', '--wait', '1', '--resume',
                           'file:///C:/a%20b.mp4'], timeout=120).returncode
    check(c, '--cache with --wait refused (exit %d)' % code, code == 2)
    code = c.run(more=['--cache'])
    check(c, '--from with --cache refused (exit %d)' % code, code == 2)
    check(c, 'the copy is as it was, VLC not opened', c.files() == {**c.old, **c.extra}
          and not os.path.exists(os.path.join(c.app, '.update'))
          and not os.path.exists(os.path.join(c.app, 'started.txt')))

    c = new('changed-file')
    c.publish()
    write(os.path.join(c.stage, 'staged', 'libvlc.dll'), b'bad core ' * 9000)   # (the size of the real one)
    untouched(c, c.run())

    c = new('longer-file')
    c.publish()
    write(os.path.join(c.stage, 'staged', 'libvlc.dll'), c.new['libvlc.dll'] + b'!')
    untouched(c, c.run())

    c = new('bad-signature')
    c.publish()
    sums = os.path.join(c.stage, 'SHA256SUMS.txt')
    write(sums, open(sums, 'rb').read().replace(b'win64.zip', b'win64.zap'))
    untouched(c, c.run())

    c = new('another-list')
    c.publish()
    listing = os.path.join(c.stage, 'files.txt')
    write(listing, open(listing, 'rb').read() + ('%s 4 evil.dll\n' % sha(b'evil')).encode())
    write(os.path.join(c.stage, 'staged', 'evil.dll'), b'evil')
    untouched(c, c.run())

    for version in (OLD, '0.9.19'):
        c = new('not-newer-' + version)
        c.version = version
        c.publish()
        untouched(c, c.run())

    c = new('not-a-version')
    c.publish()
    code = c.run('0.9.21 --app C:\\')
    check(c, 'refused (exit %d)' % code, code == 2)
    check(c, 'the copy is as it was, nothing written with that text',
          c.files() == {**c.old, **c.extra} and not os.path.exists(os.path.join(c.app, '.update')))

    # the stage is a folder of this PC, named whole, with no link on the way
    c = new('stage-elsewhere')
    c.publish()
    subprocess.run(['cmd', '/c', 'mklink', '/J', os.path.join(root, c.name, 'link'), c.stage],
                   capture_output=True, check=True)
    # (and a link on the way to it: "via" leads back to the folder the stage is in)
    subprocess.run(['cmd', '/c', 'mklink', '/J', os.path.join(root, c.name, 'via'), os.path.join(root, c.name)],
                   capture_output=True, check=True)
    for stage in ('stage', '\\\\localhost\\nothing\\stage', '\\\\?\\' + c.stage):
        code = c.run(stage=stage)
        check(c, 'refused: %s (exit %d)' % (stage.replace(root, '...'), code), code == 2)
    check(c, 'the copy is as it was', c.files() == {**c.old, **c.extra}
          and not os.path.exists(os.path.join(c.app, '.update')))
    # (a link: nothing of it is read, and the run goes on to undo one that was cut off)
    for stage in (os.path.join(root, c.name, 'link'), os.path.join(root, c.name, 'via', 'stage')):
        shutil.rmtree(os.path.join(c.app, '.update'), ignore_errors=True)
        untouched(c, c.run(stage=stage))
        check(c, 'it says the folder is not a plain one', 'is not a plain folder' in c.log())
    # (the run before was cut off after it added a file: undone, though the stage is a link now)
    shutil.rmtree(os.path.join(c.app, '.update'), ignore_errors=True)
    write(os.path.join(c.app, '.update', 'applying.txt'), b'0\tnew.dll\n')
    write(os.path.join(c.app, 'new.dll'), b'a file the run that was cut off added')
    code = c.run(stage=os.path.join(root, c.name, 'link'))
    check(c, 'a cut-off run with a link for a stage: undone, nothing taken in (exit %d)' % code,
          code == 1 and c.files() == {**c.old, **c.extra} and 'cut off in the middle: 1 files put back' in c.log()
          and not os.path.exists(os.path.join(c.app, '.update', 'applying.txt')))

    # the stage is gone when the program comes to it
    c = new('stage-gone')
    untouched(c, c.run())

    c = new('file-not-listed')
    c.publish()
    write(os.path.join(c.stage, 'staged', 'evil.dll'), b'evil')
    write(os.path.join(c.stage, 'staged', 'plugins', 'evil', 'libevil_plugin.dll'), b'evil')
    code = c.run()
    check(c, 'applied (exit %d)' % code, code == 0)
    check(c, 'only the files of the release are in the copy', c.files() == expected)

    c = new('stage-not-whole')
    c.publish()
    os.remove(os.path.join(c.stage, 'staged', 'plugins', 'a', 'liba_plugin.dll'))
    untouched(c, c.run())

    c = new('copy-changed')
    write(os.path.join(c.app, 'lua', 'x.lua'), b'-- changed by hand\n')
    c.old['lua/x.lua'] = b'-- changed by hand\n'
    c.publish()
    untouched(c, c.run())

    c = new('removed-list')
    c.removed += ['vlc.exe', 'unins000.exe', 'lua\\x.lua', '..\\..\\outside.txt', 'C:\\Windows\\win.ini',
                  'portable\\vlcrc', 'plugins']
    write(os.path.join(root, c.name, 'outside.txt'), b'not of the copy')
    c.publish()
    code = c.run()
    check(c, 'applied (exit %d)' % code, code == 0)
    check(c, 'nothing of the release, of Setup or outside the copy is removed',
          c.files() == expected and os.path.exists(os.path.join(root, c.name, 'outside.txt')))

    # removed.txt as Windows' editors save it applies; one that is not text,
    # holds a 0 or is no file refuses the update
    c = new('removed-list-saved')
    c.publish()
    write(os.path.join(c.stage, 'removed.txt'), b'\xef\xbb\xbf' + '\r\n'.join(c.removed).encode() + b'\r\n')
    code = c.run()
    check(c, 'applied (exit %d)' % code, code == 0)
    check(c, 'the copy is the release, the old plugin gone', c.files() == expected)
    for name, data, says in (('removed-list-not-text', b'plugins/old/libold_plugin.dll\n\xff\n', 'is not text'),
                             ('removed-list-with-0', b'plugins/old/libold_plugin.dll\n\0\n', "can't be read"),
                             ('removed-list-folder', None, "can't be read")):
        c = new(name)
        c.publish()
        os.remove(os.path.join(c.stage, 'removed.txt'))
        if data is None:
            os.makedirs(os.path.join(c.stage, 'removed.txt'))
        else:
            write(os.path.join(c.stage, 'removed.txt'), data)
        untouched(c, c.run())
        check(c, 'it says why: removed.txt %s' % says,
              'removed.txt ' + says in c.log() and 'more than' not in c.log() and 'too long' not in c.log())

    # the update replaces this program itself, while it runs from that file
    c = new('own-file')
    c.new['vlc-redesign-update.exe'] = c.helper + b'\0' * 512
    c.staged['vlc-redesign-update.exe'] = c.new['vlc-redesign-update.exe']
    c.publish()
    code = c.run()
    own = dict(expected, **{'vlc-redesign-update.exe': c.new['vlc-redesign-update.exe']})
    check(c, 'applied (exit %d)' % code, code == 0)
    check(c, 'the copy is the release, with the new file of the program', c.files() == own)
    own_case = c

    c = new('folder-link')
    os.makedirs(os.path.join(root, c.name, 'elsewhere'))
    subprocess.run(['cmd', '/c', 'mklink', '/J', os.path.join(c.app, '.update'),
                    os.path.join(root, c.name, 'elsewhere')], capture_output=True, check=True)
    c.publish()
    code = c.run()
    check(c, 'refused (exit %d)' % code, code == 2)
    check(c, 'the copy is as it was, nothing written through the link',
          c.files() == {**c.old, **c.extra} and not os.listdir(os.path.join(root, c.name, 'elsewhere')))

    # the stage is the folder that was opened: its path leads elsewhere while the program waits for VLC
    c = new('stage-swapped')
    c.publish()
    other = subprocess.Popen(['ping', '-n', '15', '127.0.0.1'], stdout=subprocess.DEVNULL)
    taking = subprocess.Popen([os.path.join(c.app, 'vlc-redesign-update.exe'), '--from', c.stage,
                               '--version', c.version, '--pid', str(other.pid)])
    # (its first line in the log comes after the stage is opened, before it waits)
    for _ in range(80):
        if 'update to' in c.log():
            break
        time.sleep(0.1)
    # (a virus scanner may still hold a file that was just written)
    for left in range(30, -1, -1):
        try:
            os.rename(c.stage, c.stage + '-real')
            break
        except PermissionError:
            if not left:
                raise
            time.sleep(0.1)
    os.makedirs(os.path.join(root, c.name, 'empty'))
    subprocess.run(['cmd', '/c', 'mklink', '/J', c.stage, os.path.join(root, c.name, 'empty')],
                   capture_output=True, check=True)
    check(c, 'the path was changed while the program still waited', other.poll() is None and taking.poll() is None)
    code = taking.wait(timeout=120)
    check(c, 'applied (exit %d)' % code, code == 0)
    check(c, 'the copy is the release: what was read is the folder that was opened', c.files() == expected)

    # a folder of the stage that is a link, with the right files behind it
    c = new('stage-folder-link')
    c.publish()
    inside, behind = os.path.join(c.stage, 'staged', 'plugins'), os.path.join(root, c.name, 'behind')
    shutil.move(inside, behind)
    subprocess.run(['cmd', '/c', 'mklink', '/J', inside, behind], capture_output=True, check=True)
    untouched(c, c.run())

    c = new('file-link')
    c.publish()
    real = os.path.join(root, c.name, 'real-core.dll')
    write(real, c.new['libvlc.dll'])
    os.remove(os.path.join(c.stage, 'staged', 'libvlc.dll'))
    try:
        os.symlink(real, os.path.join(c.stage, 'staged', 'libvlc.dll'))
    except OSError:
        print('  skip %s: this account cannot make a link to a file' % c.name)
    else:
        untouched(c, c.run())

    # --wait: VLC again once the other run has ended, as it was asked
    c = new('wait')
    other = subprocess.Popen(['ping', '-n', '4', '127.0.0.1'], stdout=subprocess.DEVNULL)
    waiter = subprocess.Popen([os.path.join(c.app, 'vlc-redesign-update.exe'), '--wait', str(other.pid), '--pid', '0',
                               '--app', c.app, '--resume', 'file:///C:/a%20b.mp4', '--time', '42'])
    started = os.path.join(c.app, 'started.txt')
    time.sleep(1.5)
    check(c, 'VLC is not opened while the other run goes on', other.poll() is None and not os.path.exists(started))
    waiter.wait(timeout=60)
    for _ in range(50):
        if os.path.exists(started):
            break
        time.sleep(0.1)
    told = open(started, encoding='utf-8-sig').read().split('\n') if os.path.exists(started) else []
    check(c, 'VLC is opened after it, where it was: %r' % told[:3],
          told[:3] == ['--redesign-resume-time=42', '--', 'file:///C:/a%20b.mp4'])

    # the run left for the cache also removes what was set aside (after some 40 s)
    backup = os.path.join(own_case.app, '.update', 'backup')
    for _ in range(120):
        if not os.path.exists(backup):
            break
        time.sleep(0.5)
    check(own_case, 'the old file of the program, set aside while it ran, is removed later', not os.path.exists(backup))

    print('%d failure(s)' % len(failures))
    for f in failures:
        print('  ' + f)
    return 1 if failures else 0


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'prepare':
        prepare(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == 'run':
        sys.exit(run(sys.argv[2]))
    else:
        sys.exit(__doc__)
