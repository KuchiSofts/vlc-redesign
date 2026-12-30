"""Checks that an upload leaves nothing of the project behind: the version, the
changelog, the roadmap, the plan, the README, the platforms and the website,
the wiki, the translations, VideoLAN's master, the credits, every issue (of
this repository and the Android app's) and every discussion.

  python release-check.py                 an upload of work in progress (the
                                          version being prepared, not released)
  python release-check.py --release X.Y.Z the release of X.Y.Z (its tag)
  options: --base <ref>   what is already uploaded (default github/main)
           --offline      no GitHub or VideoLAN requests (the issue and
                          upstream checks are then reported as not done)

Exit 0 when every check passes, 1 otherwise. The pre-push hook runs it for
every push to the public repository and make-release.ps1 before packaging;
docs/RELEASE-CHECKLIST.md lists what a person does around it.

A release goes out only when nothing users asked for is left (--release): each
open issue is in the changelog of the version, nobody waits for an answer in a
discussion, no idea of a discussion is still planned (the 📋, 🔨 and 🟡 lines of
the roadmap), no pull request of a contributor is open, and no thread, closed
ones too, ends with a message nobody answered (threads.py). The one way out is
waiting.txt beside this file: what only its author can answer."""
import json, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
REPO = 'KuchiSofts/vlc-redesign'
UPSTREAM = 'origin/master'

args = sys.argv[1:]
release = args[args.index('--release') + 1] if '--release' in args else None
base = args[args.index('--base') + 1] if '--base' in args else 'github/main'
offline = '--offline' in args

results = []  # (ok, name, detail)
todo = []     # what a person does after the push


def check(ok, name, detail=''):
    results.append((bool(ok), name, detail))


def git(*a):
    r = subprocess.run(['git', '-C', ROOT] + list(a), capture_output=True, text=True, encoding='utf-8')
    return r.stdout.strip() if r.returncode == 0 else None


def read(path):
    try:
        with open(os.path.join(ROOT, path), encoding='utf-8') as f:
            return f.read()
    except OSError:
        return ''


def gh(*a):
    if offline:
        return None
    try:
        r = subprocess.run(['gh'] + list(a), capture_output=True, text=True, encoding='utf-8', timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return r.stdout if r.returncode == 0 else None


def vkey(v):
    return tuple(int(x) for x in v.split('.'))


# --- the version ------------------------------------------------------------
m = re.search(r'#define VLC_REDESIGN_VERSION "([0-9.]+)"', read('modules/gui/qt/util/redesign_version.hpp'))
version = m.group(1) if m else '?'
# the branch of a release goes up before its tag: once the changelog dates
# the version, an upload is its release
if not release and re.search(r'(?m)^## \[%s\] · \d{4}-\d{2}-\d{2}' % re.escape(version), read('CHANGELOG.md')):
    release = version
if release:
    check(version == release, 'Version in the app',
          'redesign_version.hpp says %s, the release is %s' % (version, release))
target = release or version

# --- what this upload changes -------------------------------------------------
if git('rev-parse', '--verify', '-q', base) is None:
    changed = []
    check(False, 'What is already uploaded', '%s is unknown: git fetch github' % base)
else:
    changed = (git('diff', '--name-only', base, 'HEAD') or '').splitlines()
docs_only = re.compile(r'^(docs/|site/|design/build/|po/|\.github/)|\.md$|^platforms\.yml$')
code_changed = [f for f in changed if not docs_only.search(f)]
check(git('status', '--porcelain', '--untracked-files=no') == '', 'Everything committed',
      'uncommitted changes to tracked files')

# --- the changelog ------------------------------------------------------------
changelog = read('CHANGELOG.md')
sections = re.split(r'(?m)^## ', changelog)
section = {}
for s in sections[1:]:
    head = s.split('\n', 1)[0]
    mm = re.match(r'\[([^\]]+)\]', head)
    if mm:
        section[mm.group(1)] = (head, s.split('\n', 1)[1] if '\n' in s else '')
entries = lambda body: [l for l in body.splitlines() if l.startswith('- ')]
if release:
    head, body = section.get(release, ('', ''))
    dated = re.search(r'\d{4}-\d{2}-\d{2}', head)
    check(head and dated, 'CHANGELOG: a dated section for %s' % release, '"## [%s] · YYYY-MM-DD" missing' % release)
    check(entries(body), 'CHANGELOG: what %s changes' % release, 'the section is empty')
    anchor = '#' + re.sub(r'[^a-z0-9 -]', '', head.lower()).replace(' ', '-')
    check(anchor in changelog.split('\n## ', 1)[0], 'CHANGELOG: %s in the contents line' % release,
          'no link %s in **Contents:**' % anchor)
    check(not entries(section.get('Unreleased', ('', ''))[1]), 'CHANGELOG: nothing left in Unreleased',
          'entries under [Unreleased] belong to %s or to the next version' % release)
    body_of_target = body
else:
    body_of_target = section.get('Unreleased', ('', ''))[1]
    if code_changed:
        check('CHANGELOG.md' in changed and entries(body_of_target), 'CHANGELOG: the changes of this upload',
              '%d code files changed, CHANGELOG.md [Unreleased] not updated' % len(code_changed))

# The developers' lines (the version started, VideoLAN's master merged, CI, Weblate) go under
# "### Technical": the release notes leave that part out and show every other one to users, and the
# What's new window shows Security, Added, Changed and Fixed
part, stray = '', []
for line in body_of_target.splitlines():
    if line.startswith('### '):
        part = line[4:].strip()
    elif part != 'Technical' and re.match(r"- (?:\*\*)?(?:Version [\d.]+ started|(?:\w+ )?CI\b|Weblate:"
                                           r"|(?:Android: )?VideoLAN's (?:vlc-android )?master merged)", line):
        stray.append('"%s" under %s' % (line[2:32], part or 'no heading'))
check(not stray, "CHANGELOG: the developers' lines under Technical",
      'shown to users as they are: %s' % '; '.join(stray))

# --- the documents every upload updates --------------------------------------
if code_changed or release:
    for path, why in (('ROADMAP.md', 'what is done and what is next'),
                      ('docs/MASTER-PLAN.md', 'the Now section and the dashboard'),
                      ('README.md', 'the platform bar, the features')):
        if path == 'README.md' and not release:
            continue
        check(path in changed, '%s updated' % path, '%s (%s) is not in this upload' % (path, why))
for path in ('README.md', 'ROADMAP.md', 'docs/MASTER-PLAN.md'):
    check(target in read(path), '%s names %s' % (path, target), 'no mention of %s' % target)
if release:
    for path in ('docs/wiki/Install-and-Update.md', 'docs/wiki/Home.md', 'docs/wiki/Platforms.md'):
        check(release in read(path), '%s names %s' % (path, release), 'the wiki still speaks of an older version')

# --- platforms, website, design tokens ----------------------------------------
platforms = read('platforms.yml')
win = re.search(r'(?ms)^  - id: windows.*?(?=^  - id: |\Z)', platforms)
win = win.group(0) if win else ''
if release:
    check(re.search(r'(?m)^\s+version: %s\s*$' % re.escape(release), win), 'platforms.yml: Windows at %s' % release,
          'set version: %s, date: and next:' % release)
    nxt = re.search(r'(?m)^\s+next: ([0-9.]+)', win)
    check(nxt and vkey(nxt.group(1)) > vkey(release), 'platforms.yml: the next version', 'next: must be after %s' % release)
    # every published platform goes out with the version, and About's "Also on" line is built from this file into
    # the release (site/platforms.json): a platform still at an older version would show it there (0.5.6 said 0.5.5)
    behind = []
    for part in re.findall(r'(?ms)^  - id: .*?(?=^  - id: |\Z)', platforms):
        pid = re.match(r'  - id: (\S+)', part).group(1)
        ver = re.search(r'(?m)^\s+version: ([0-9.]+)\s*$', part)
        # (a platform with no change in this version joins its release later: "follows: <release>")
        follows = re.search(r'(?m)^\s+follows: ([0-9.]+)\s*$', part)
        if ver and ver.group(1) != release and not (follows and follows.group(1) == release):
            behind.append('%s at %s' % (pid, ver.group(1)))
    check(not behind, 'platforms.yml: every platform at %s' % release,
          '%s; set version, date and next of each, then render.py' % ', '.join(behind))
else:
    nxt = re.search(r'(?m)^\s+next: ([0-9.]+)', win)
    check(nxt and nxt.group(1) == version, 'platforms.yml: next is %s' % version, 'next: should be the version being prepared')
r = subprocess.run([sys.executable, os.path.join(ROOT, 'extras/juxtopposed/platforms/render.py'), '--check'],
                   capture_output=True, text=True)
check(r.returncode == 0, 'README platform bar and website in step with platforms.yml',
      'run extras/juxtopposed/platforms/render.py')
r = subprocess.run([sys.executable, os.path.join(ROOT, 'design/tools/check_qml.py')], capture_output=True, text=True)
# (the first problem it lists: its last line is always the tokens' count)
out = (r.stdout + r.stderr).strip().splitlines()
if 'Traceback' in r.stderr:
    # (it failed: its error is its last line)
    out = r.stderr.strip().splitlines()[-1:]
check(r.returncode == 0, 'Design tokens match the app; QML files listed and imported',
      ([l.strip() for l in out if l.startswith('  ')][:1] or out[-1:] or [''])[0])
# nothing in QML writes the shortcuts switch: a popup or a field holds the
# shortcuts off through MainCtx.holdGlobalShortcuts (a switch written "off"
# stayed off when its writer closed out of order or was destroyed). A merge
# of VideoLAN's master can bring such a line back.
r = subprocess.run(['git', '-C', ROOT, 'grep', '-n', '-E',
                    r'useGlobalShortcuts\s*=([^=]|$)|property:\s*"useGlobalShortcuts"', '--', 'modules/gui/qt/*.qml'],
                   capture_output=True, text=True, encoding='utf-8')
# (git grep: 0 = found, 1 = nothing found, anything else = it did not run)
writers = r.stdout.strip().splitlines()
check(r.returncode == 1 and not writers, 'Keyboard: no QML writes MainCtx.useGlobalShortcuts',
      'use MainCtx.holdGlobalShortcuts(item, bool): ' + ', '.join(':'.join(w.split(':', 2)[:2]) for w in writers[:4])
      if writers else 'git grep failed: ' + r.stderr.strip()[:120])
# A QML singleton marked uncreatable gets no instance from Qt 6.12 on (the
# Windows builds): what QML reads from it is undefined, with no build error
# (About showed no version, 0.9.8 to 0.9.19). A merge of VideoLAN's master can
# bring the pair back. (A comment in such a class that writes the second macro
# with its bracket fails the check too.)
r = subprocess.run(['git', '-C', ROOT, 'grep', '-l', 'QML_SINGLETON', '--', 'modules/gui/qt/*.hpp', 'modules/gui/qt/*.h'],
                   capture_output=True, text=True, encoding='utf-8')
both = [path for path in r.stdout.splitlines()
        if any('QML_SINGLETON' in body and 'QML_UNCREATABLE(' in body
               for body in re.split(r'(?m)^(?:class|struct)\s', read(path)))]
# (1: no such class at all)
check(r.returncode in (0, 1) and not both, 'QML: no singleton is marked uncreatable',
      'drop QML_UNCREATABLE: ' + ', '.join(both[:4]) if both else 'git grep failed: ' + r.stderr.strip()[:120])
# the README's build badges show the builds of what is on main, its pushes:
# a run started by hand (a test signing, a release waiting for its approval
# in SignPath, one cancelled) must not turn a badge red
badges = re.findall(r'img\.shields\.io/github/actions/workflow/status/[^)\s]+', read('README.md'))
loose = [b.split('?')[0].rsplit('/', 1)[-1] for b in badges
         if not re.search(r'[?&]branch=main(&|$)', b) or not re.search(r'[?&]event=push(&|$)', b)]
check(badges and not loose, 'README build badges: the pushes to main only',
      '%s: add branch=main&event=push' % ', '.join(loose) if loose else 'no build badge found')

# the wiki's Roadmap page carries the status table and the next steps of
# ROADMAP.md, word for word: the wiki is where most people look
def roadmap_part(text):
    i = text.find('## Where each program stands')
    j = text.find('\n## ', text.find('## Next', i)) if i >= 0 else -1
    return text[i:j].strip() if i >= 0 and j > i else None
try:
    part = roadmap_part(open(os.path.join(ROOT, 'ROADMAP.md'), encoding='utf-8').read())
    wiki = open(os.path.join(ROOT, 'docs/wiki/Roadmap.md'), encoding='utf-8').read()
except OSError:
    part, wiki = None, ''
check(part is not None and part in wiki, 'docs/wiki/Roadmap.md in step with ROADMAP.md',
      'copy the "Where each program stands" and "Next" sections of ROADMAP.md into docs/wiki/Roadmap.md')

# --- translations ---------------------------------------------------------------
t_text = git('log', '-1', '--format=%ct', '-G', r'qsTr\(|qtr\(|_\("|N_\("', '--', 'modules/gui/qt')
t_pot = git('log', '-1', '--format=%ct', '--', 'po/vlc.pot')
check(t_text and t_pot and int(t_pot) >= int(t_text), 'Translations: po/vlc.pot has every new text',
      'texts changed after the last po/vlc.pot: potgen, msgmerge, translate, weblate-sync.py export')
# a file of the redesign with texts that po/POTFILES.in does not list never
# reaches vlc.pot: its texts stay English in every language
listed = set(l.strip() for l in read('po/POTFILES.in').splitlines() if l.strip() and not l.startswith('#'))
ours = set((git('diff', '--name-only', '%s...HEAD' % UPSTREAM) or '').split())
with_texts = set((git('grep', '-l', '-E', r'qsTr\(|qtr\(|\bN?_\("|NC_\(', '--',
                      'modules/gui/qt/*.cpp', 'modules/gui/qt/*.hpp', 'modules/gui/qt/*.qml',
                      'modules/misc/iptv/*.cpp') or '').split())
unlisted = sorted(f for f in with_texts & ours - listed if '/test' not in f)
check(not unlisted, 'Translations: po/POTFILES.in lists every file of the redesign with texts',
      'add to po/POTFILES.in: ' + ', '.join(unlisted[:8]) + (' ...' if len(unlisted) > 8 else ''))

# --- VideoLAN -----------------------------------------------------------------------
if not offline:
    subprocess.run(['git', '-C', ROOT, 'fetch', '-q', 'origin', 'master'], capture_output=True, timeout=300)
# VideoLAN's master as it was when the commit being uploaded was made: what it pushed after that did not exist
# when this was prepared, built and tested, and doesn't stop it (0.6.9 was stopped four times in one day, a
# round of CI each: VideoLAN pushes all day). Those commits are named, and are the first thing of the next upload.
head_time = git('log', '-1', '--format=%ct', 'HEAD')
# What this PC had fetched of it then, from the reflog of the remote branch (each fetch is written there with its
# time): a commit's date is when it was written, not when VideoLAN pushed it (b970733b26 was dated an hour before
# 0.7.1's merge commit and pushed three hours after it). Without a reflog (another clone), the commits dated before.
known = None
if head_time:
    known = git('rev-parse', '-q', '--verify',
                '%s@{%s}' % (UPSTREAM, git('log', '-1', '--format=%ci', 'HEAD')))
if known:
    behind = git('rev-list', '--count', 'HEAD..' + known)
else:
    behind = git('rev-list', '--count', '--before=%s' % head_time, 'HEAD..' + UPSTREAM) if head_time else None
if behind is None:
    check(False, "VideoLAN's master", 'cannot read %s' % UPSTREAM)
else:
    head_up = git('rev-parse', '--short=10', UPSTREAM)
    check(behind == '0', "VideoLAN's master merged",
          '%s commits of before this commit are not in it (up to %s): merge, build, test' % (behind, head_up))
    newer = git('rev-list', '--count', 'HEAD..' + UPSTREAM)
    if behind == '0' and newer not in (None, '0'):
        print('  note VideoLAN pushed %s commits after this commit was made (now at %s): '
              'merge them right after this upload' % (newer, head_up))
    if behind == '0':
        # (the commit of VideoLAN this one holds: its master, or where the two part)
        base = git('merge-base', 'HEAD', UPSTREAM)
        merged = [base[:10], git('rev-parse', '--short', base)] if base else []
        check(any(h and h in read('CHANGELOG.md') + read('docs/MASTER-PLAN.md') for h in merged),
              'The merged VideoLAN commit is written down',
              'name %s in the changelog or the plan' % (base[:10] if base else head_up))

# --- issues and credits ----------------------------------------------------------
roadmap = read('ROADMAP.md') + read('docs/MASTER-PLAN.md')
credits = read('CREDITS.md')
issues = gh('issue', 'list', '-R', REPO, '--state', 'all', '--limit', '500', '--json', 'number,state,title,author')
if issues is None:
    check(False, 'Issues', 'GitHub not reachable (gh) or --offline: every issue unchecked')
else:
    issues = json.loads(issues)
    mentioned = lambda n, text: re.search(r'(#|issues/)%d\b' % n, text)
    for i in issues:
        n, who = i['number'], i['author']['login']
        if i['state'] == 'OPEN':
            check(mentioned(n, body_of_target) or mentioned(n, roadmap), 'Issue #%d accounted for' % n,
                  '"%s": not in the changelog of %s, nor in the roadmap or the plan' % (i['title'], target))
            if release and mentioned(n, body_of_target):
                todo.append('Reply on #%d (what was fixed, in %s, how to update) and close it' % (n, release))
        if not who.startswith('app/') and (mentioned(n, body_of_target) or i['state'] == 'CLOSED'):
            check(('@' + who) in credits, 'Credit for @%s (#%d)' % (who, n), 'add them to CREDITS.md')

# waiting.txt: "<repository> <number> <date of the last message read> <why>";
# a message written after that date counts again
waiting = {}
for line in read('extras/juxtopposed/release/waiting.txt').splitlines():
    if line.strip() and not line.startswith('#'):
        repo, n, seen, why = line.split(None, 3)
        check(re.fullmatch(r'\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ', seen), 'waiting.txt: the date of %s #%s' % (repo, n),
              '%s: write it as 2026-12-24T17:16:02Z' % seen)
        waiting[(repo, int(n))] = seen


def handled(repo, n, last):
    return (repo, n) in waiting and waiting[(repo, n)] >= last


# (the open discussions the check below has named already)
named = set()
if release:
    name = REPO.split('/')[0]
    open_threads = ('query($r:String!){repository(owner:"%s",name:$r){'
               'issues(first:100,states:OPEN){totalCount nodes{number title createdAt author{login} '
               'comments(last:50){totalCount nodes{createdAt author{login}}}}} '
               'pullRequests(first:100,states:OPEN){totalCount nodes{number title author{__typename login}}} '
               'discussions(first:100,states:OPEN){totalCount nodes{number title createdAt author{login} '
               'comments(last:50){totalCount nodes{createdAt author{login} '
               'replies(last:50){totalCount nodes{createdAt author{login}}}}}}}}}') % name
    planned = [l for l in re.split(r'\n(?=\s*- )', read('ROADMAP.md')) if re.match(r'\s*- (📋|🔨|🟡)', l)]
    for repo in ('vlc-redesign', 'vlc-redesign-android'):
        answer = gh('api', 'graphql', '-f', 'query=' + open_threads, '-F', 'r=' + repo)
        if answer is None:
            check(False, 'Nothing left open: %s' % repo, 'GitHub not reachable (gh) or --offline: unchecked')
            continue
        r = json.loads(answer)['data']['repository']
        for kind in ('issues', 'pullRequests', 'discussions'):
            check(r[kind]['totalCount'] <= 100, 'Every one read: %s %s' % (repo, kind), 'more than 100: read the next page')
        # (the lists of messages: of an issue, of a discussion, under a comment)
        lists = [(x['number'], x['comments']) for x in r['issues']['nodes'] + r['discussions']['nodes']]
        lists += [(d['number'], c['replies']) for d in r['discussions']['nodes'] for c in d['comments']['nodes']]
        for n, l in lists:
            if l['totalCount'] > 50:
                check(False, 'Every message read: %s #%d' % (repo, n), 'more than 50 in one list: read the older ones too')
        by = lambda x: (x['author'] or {}).get('login', '')
        mark = '' if repo == 'vlc-redesign' else 'android'
        for i in r['issues']['nodes']:
            last = max([i['createdAt']] + [c['createdAt'] for c in i['comments']['nodes'] if by(c) != name])
            check(re.search(r'(?<!\w)%s#%d\b' % (mark, i['number']), body_of_target) or handled(repo, i['number'], last),
                  'Done before the release: %s #%d' % (repo, i['number']),
                  '"%s": fix it (changelog of %s), or waiting.txt when only its author can go on' % (i['title'], target))
        for i in r['pullRequests']['nodes']:
            # (Dependabot's are no request of a person)
            check(by(i) == name or (i['author'] or {}).get('__typename') == 'Bot', 'Done before the release: %s pull request #%d' % (repo, i['number']),
                  '"%s" of %s: merge or close it' % (i['title'], by(i)))
        for d in r['discussions']['nodes']:
            said = [d] + [m for c in d['comments']['nodes'] for m in [c] + c['replies']['nodes']]
            newest = max(said, key=lambda m: m['createdAt'])
            # (a message under an old comment too: by its date, not its place)
            last = max([m['createdAt'] for m in said if by(m) != name] or [''])
            if not (by(newest) == name or handled(repo, d['number'], last)):
                named.add((repo, d['number']))
            check(by(newest) == name or handled(repo, d['number'], last),
                  'Answered before the release: %s discussion #%d' % (repo, d['number']),
                  '"%s": %s wrote last (%s)' % (d['title'], by(newest), newest['createdAt']))
            left = [l for l in planned if re.search(r'(?<!\w)%s#%d\b' % (mark, d['number']), l)]
            check(not left or handled(repo, d['number'], last),
                  'Built before the release: %s discussion #%d' % (repo, d['number']),
                  'still planned in ROADMAP.md: %s' % (left[0].strip()[:90] if left else ''))

# A new message in an old thread, closed ones too (threads.py: a fault told in
# a closed issue, a question under a released feature). Every upload names
# them; a release waits until each is answered, or has its line in waiting.txt
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import threads
# (a release reads every thread there is, an upload the last 45 days)
unanswered = None if offline else threads.waiting(0 if release else 45)
if unanswered is None:
    check(False, 'New messages in old threads', 'GitHub not reachable (gh) or --offline: unchecked')
for t in unanswered or []:
    if handled(t['repo'], t['number'], t['at']) or (t['kind'] == 'discussion' and (t['repo'], t['number']) in named):
        continue
    told = '%s %s #%d, "%s": %s wrote last (%s)' % (t['repo'], t['kind'], t['number'], t['title'], t['who'], t['at'])
    if release:
        check(False, 'Answered before the release: %s %s #%d' % (t['repo'], t['kind'], t['number']), told)
    else:
        todo.append('Answer ' + told)

# the Android app's issues: accounted for like this repository's
android_issues = gh('issue', 'list', '-R', REPO + '-android', '--state', 'open', '--limit', '200',
                    '--json', 'number,title')
if android_issues is None:
    check(False, 'Android issues', 'GitHub not reachable (gh) or --offline: unchecked')
else:
    for i in json.loads(android_issues):
        n = i['number']
        hit = re.search(r'(android#|vlc-redesign-android/issues/)%d\b' % n, body_of_target + roadmap)
        check(hit, 'Android issue #%d accounted for' % n,
              '"%s": name it as android#%d in the changelog, the roadmap or the plan' % (i['title'], n))

# --- discussions -----------------------------------------------------------------------
# users report faults and ask for features there too: every open discussion has
# the owner's word last, or is in the changelog, the roadmap or the plan
OWNER = REPO.split('/')[0]
query = ('query{repository(owner:"%s",name:"%s"){discussions(first:100,states:OPEN,'
         'orderBy:{field:UPDATED_AT,direction:DESC}){nodes{number title author{login} category{name} '
         'comments(last:1){nodes{author{login} replies(last:1){nodes{author{login}}}}}}}}}') % tuple(REPO.split('/'))
discussions = gh('api', 'graphql', '-f', 'query=' + query)
if discussions is None:
    check(False, 'Discussions', 'GitHub not reachable (gh) or --offline: every discussion unchecked')
else:
    nodes = json.loads(discussions)['data']['repository']['discussions']['nodes']
    for d in nodes:
        n, who = d['number'], (d['author'] or {}).get('login', '')
        last = who
        for c in d['comments']['nodes']:
            last = (c['author'] or {}).get('login', '')
            for r in c['replies']['nodes']:
                last = (r['author'] or {}).get('login', '')
        named = re.search(r'(#|discussions/)%d\b' % n, body_of_target + roadmap)
        check(last == OWNER or named, 'Discussion #%d answered' % n,
              '"%s": %s wrote last; reply, or name it in the changelog or the plan' % (d['title'], last))
        if release and re.search(r'(#|discussions/)%d\b' % n, body_of_target):
            todo.append('Reply on discussion #%d (what was done, in %s, how to update)' % (n, release))

# --- a user's logins and tokens stay out of the log and the window's title --
# (what each part does is tested by the two tests named here)
check('vlc_LogHideSecrets(msg)' in read('src/misc/messages.c')
      and 'extras/juxtopposed/log-secrets.c' in read('extras/juxtopposed/ci/unit-tests.sh')
      and "Start-Vlc 'login'" in read('extras/juxtopposed/ci/launch-test.ps1'),
      "Users' secrets: hidden from the log, and looked for by the tests",
      'the logger no longer hides them, or a test of it is gone (CONTRIBUTING.md, Pull requests)')
# (private reports stand in no list of issues; only their number is said)
for repo in ('KuchiSofts/vlc-redesign', 'KuchiSofts/vlc-redesign-android'):
    reports = gh('api', 'repos/%s/security-advisories?state=triage&per_page=100' % repo, '--jq', 'length')
    if reports is None:
        check(False, 'Private security reports: %s' % repo, 'GitHub not reachable (gh) or --offline: unchecked')
    elif reports.strip() != '0':
        todo.append('%s: %s private security report(s) in triage: read and answer them (Security, Advisories)'
                    % (repo, reports.strip()))

# --- the designer's credit ------------------------------------------------------------
# Juxtopposed designed every screen (CC BY 4.0): named in every version and
# every place a user meets the program
for path in ('modules/gui/qt/dialogs/dialogs/qml/RedesignAboutDialog.qml', 'README.md', 'site/index.html',
             'CREDITS.md', 'docs/wiki/Credits-and-License.md'):
    check('Juxtopposed' in read(path), 'Designer credited: %s' % path, 'Juxtopposed is not named')
# The folders kept beside this project's clone. A worktree lies elsewhere:
# git names the clone it belongs to.
# (a Git before 2.31 does not know --path-format and echoes it: no path then)
common = git('rev-parse', '--path-format=absolute', '--git-common-dir')
BESIDE = os.path.dirname(os.path.dirname(os.path.dirname(common) if common and os.path.isabs(common) else ROOT))
unchecked = []  # a check that found nothing to read says so: it never passes in silence
android = os.path.join(BESIDE, 'vlc-android-redesign')
if not os.path.isdir(android):
    unchecked.append(('Designer credited: the Android app', 'no vlc-android-redesign folder beside this clone'))
else:
    # a text the app shows (strings.xml), not a comment in the code
    # (without the GIT_DIR a pre-push hook sets, which would search this repository instead)
    env = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
    found = subprocess.run(['git', '-C', android, 'grep', '-l', 'Juxtopposed', '--', 'application/*strings*.xml'],
                           capture_output=True, text=True, env=env).stdout.strip()
    check(found, 'Designer credited: the Android app', 'Juxtopposed is not named in the Android app')
if release:
    todo.append('The release notes start with the Juxtopposed credit header (release-notes.py)')

# --- outside the repository --------------------------------------------------------
private = os.path.join(BESIDE, 'VLC-Redesign-Roadmap.md')
if not os.path.exists(private):
    unchecked.append(('The owner\'s detailed roadmap (outside the repository) names %s' % target,
                      'no VLC-Redesign-Roadmap.md beside this clone'))
else:
    with open(private, encoding='utf-8') as f:
        text = f.read()
    check(target in text, 'The owner\'s detailed roadmap (outside the repository) names %s' % target, private)

# (a release is made where both are: there a missing one is a fault)
for name, why in unchecked if release else ():
    check(False, name, why)
if release:
    todo += ['GitHub release v%s: a full release: setup, zip and every package; an update release: the setups, the '
             'zips, every Linux package, the disk images and the macOS update zips (.app.zip), the APK; both with ONE small update (.vrdelta) for each Windows '
             'architecture, from the release before, and the list of each Windows package\'s files (-files.txt) (docs/RELEASE-CHECKLIST.md); '
             'always the source, SHA256SUMS.txt and SHA256SUMS.txt.sig' % release,
             'Announce %s in Discussions › Announcements' % release,
             'Weblate: weblate-sync.py export --upstream <merged VideoLAN commit>',
             'Check the website and the README on GitHub show %s' % release]

# --- report -------------------------------------------------------------------------
failed = [r for r in results if not r[0]]
print('Release check: %s (%d checks, %d to fix)' % ('release ' + release if release else 'upload of ' + version,
                                                     len(results), len(failed)))
for ok, name, detail in results:
    print('  %s %s%s' % ('ok ' if ok else 'FIX', name, '' if ok else ': ' + str(detail)))
if unchecked and not release:
    print('Not checked here:')
    for name, why in unchecked:
        print('  - %s (%s)' % (name, why))
if todo:
    print('After the push:')
    for t in todo:
        print('  - ' + t)
sys.exit(1 if failed else 0)
