"""The threads of both repositories, open or closed, where a person who is not
the owner wrote last: a new issue or discussion nobody answered, and an old one
that got a new message (a fault told in a closed issue, a question under a
feature that was released).

  python threads.py [days]   those with a message in the last days
                             (default 45; 0: every thread there is)

Answered means: the owner wrote after it, or closed or merged the issue or
pull request after it (who closed a discussion GitHub does not tell, so that
never counts), or put a reaction on it (enough for a thank-you). A message its
writer changed later counts from that change; one hidden as spam does not
count. Exit 1 when one waits, 2 when GitHub cannot be reached. release-check.py runs it for every upload: it
names them, and a release waits for them (or for their line in waiting.txt)."""
import datetime
import json
import subprocess
import sys

OWNER = 'KuchiSofts'
REPOS = ('vlc-redesign', 'vlc-redesign-android')
MESSAGE = 'createdAt lastEditedAt editor{login} author{__typename login} reactions(first:20){nodes{user{login}}}'
CLOSER = 'timelineItems(last:1,itemTypes:[CLOSED_EVENT]){nodes{... on ClosedEvent{actor{login}}}}'
QUERIES = {
    'issue': 'issues(first:50,after:$c,orderBy:{field:UPDATED_AT,direction:DESC}){pageInfo{hasNextPage endCursor} '
             'nodes{number title closedAt updatedAt %s %s comments(last:60){nodes{isMinimized %s}}}}'
             % (CLOSER, MESSAGE, MESSAGE),
    'pull request': 'pullRequests(first:50,after:$c,orderBy:{field:UPDATED_AT,direction:DESC}){'
                    'pageInfo{hasNextPage endCursor} nodes{number title closedAt updatedAt %s %s '
                    'comments(last:60){nodes{isMinimized %s}} '
                    'reviews(last:30){nodes{isMinimized submittedAt author{__typename login}}}}}'
                    % (CLOSER, MESSAGE, MESSAGE),
    # (GitHub counts what a query could return, at most 500,000: 10 x 30 x 30 x 20)
    'discussion': 'discussions(first:10,after:$c,orderBy:{field:UPDATED_AT,direction:DESC}){'
                  'pageInfo{hasNextPage endCursor} nodes{number title updatedAt %s %s}}' % (MESSAGE, '%s'),
}
# The newest messages of a list are the ones that tell. A discussion is the one
# place where a new message can stand under an old one (a reply to an early
# comment): there the older comments are read too, page by page
COMMENTS = ('comments(last:30%%s){pageInfo{hasPreviousPage startCursor} '
            'nodes{isMinimized %s replies(last:30){nodes{isMinimized %s}}}}'
            % (MESSAGE, MESSAGE))
QUERIES['discussion'] %= COMMENTS % ''


def page_of(query, repo, cursor):
    a = ['gh', 'api', 'graphql', '-f', 'query=query($r:String!,$c:String){repository(owner:"%s",name:$r){%s}}'
         % (OWNER, query), '-F', 'r=' + repo]
    if cursor:
        a += ['-f', 'c=' + cursor]
    try:
        r = subprocess.run(a, capture_output=True, text=True, encoding='utf-8', timeout=120)
    except (OSError, subprocess.TimeoutExpired):
        return None
    if r.returncode:
        # (what gh says: a query GitHub refused reads otherwise like no network)
        print((r.stderr or '').strip().splitlines()[-1:] or 'gh failed', file=sys.stderr)
        return None
    return next(iter(json.loads(r.stdout)['data']['repository'].values()), None)


def older_comments(repo, thread):
    """Adds the comments before the newest 30 of a discussion; False when GitHub cannot be reached."""
    page = thread['comments']
    while page['pageInfo']['hasPreviousPage']:
        page = page_of('discussion(number:%d){%s}' % (thread['number'], COMMENTS % ',before:$c'), repo,
                       page['pageInfo']['startCursor'])
        if page is None:
            return False
        page = page['comments']
        thread['comments']['nodes'] += page['nodes']
    return True


def who(message):
    return (message.get('author') or {}).get('login', '')


def written(message):
    """When a message was written: a review when it was sent ('' while it is a draft), a person's message
    again when they changed it (a log or a new question added to an old message)."""
    at = message['submittedAt'] if 'submittedAt' in message else message['createdAt']
    edited = message.get('lastEditedAt')
    if edited and who(message) != OWNER and (message.get('editor') or {}).get('login') != OWNER:
        at = max(at or '', edited)
    return at or ''


def liked(message):
    return any((r.get('user') or {}).get('login') == OWNER for r in (message.get('reactions') or {}).get('nodes', []))


def last_word(thread):
    """The newest message of a person the owner has not answered: (date, login), or None."""
    said = [thread] + thread['comments']['nodes'] + (thread.get('reviews') or {}).get('nodes', [])
    for comment in thread['comments']['nodes']:
        said += (comment.get('replies') or {}).get('nodes', [])
    # (not yet sent, or hidden as spam: not said)
    said = [m for m in said if written(m) and not m.get('isMinimized')]
    # (a message with the owner's reaction is answered, and hides no earlier one)
    people = [m for m in said if who(m) != OWNER and (m.get('author') or {}).get('__typename') != 'Bot' and not liked(m)]
    if not people:
        return None
    last = max(people, key=written)
    # (closing or merging answers what was written before it, when the owner did it)
    closer = ((thread.get('timelineItems') or {}).get('nodes') or [{}])[-1] or {}
    closed = thread.get('closedAt') if (closer.get('actor') or {}).get('login') == OWNER else None
    answered = max([written(m) for m in said if who(m) == OWNER] + [closed or ''])
    return None if written(last) <= answered else (written(last), who(last) or 'ghost')


def waiting(days=45):
    """[{repo, kind, number, at, who, title}], newest first; None when GitHub cannot be reached."""
    since = ''
    if days:
        since = (datetime.datetime.now(datetime.timezone.utc) - datetime.timedelta(days=days)).strftime('%Y-%m-%dT%H:%M:%SZ')
    rows = []
    for repo in REPOS:
        for kind, query in QUERIES.items():
            cursor = None
            while True:
                page = page_of(query, repo, cursor)
                if page is None:
                    return None
                for thread in page['nodes']:
                    if kind == 'discussion' and not older_comments(repo, thread):
                        return None
                    last = last_word(thread)
                    if last and last[0] >= since:
                        rows.append({'repo': repo, 'kind': kind, 'number': thread['number'], 'at': last[0],
                                     'who': last[1], 'title': thread['title']})
                if not page['pageInfo']['hasNextPage'] or not page['nodes'] or page['nodes'][-1]['updatedAt'] < since:
                    break
                cursor = page['pageInfo']['endCursor']
    return sorted(rows, key=lambda r: r['at'], reverse=True)


def self_check():
    msg = lambda login, at, likes=(): {'createdAt': at, 'author': {'__typename': 'User', 'login': login},
                                       'reactions': {'nodes': [{'user': {'login': l}} for l in likes]}}
    thread = lambda first, comments, closed=None, by=OWNER: dict(
        first, closedAt=closed, comments={'nodes': comments},
        timelineItems={'nodes': [{'actor': {'login': by}}] if closed else []})
    assert last_word(thread(msg('ann', '1'), [])) == ('1', 'ann')                          # nobody answered
    assert last_word(thread(msg('ann', '1'), [msg(OWNER, '2')])) is None                   # answered
    assert last_word(thread(msg('ann', '1'), [msg(OWNER, '2'), msg('ann', '3')], '2')) == ('3', 'ann')  # after closing
    assert last_word(thread(msg('ann', '1'), [], '2')) is None                             # closed: answered
    assert last_word(thread(msg('ann', '1'), [msg(OWNER, '2'), msg('ann', '3', [OWNER])])) is None  # a reaction
    assert last_word(thread(msg('ann', '1'), [msg(OWNER, '2'), msg('ann', '3', ['bob'])])) == ('3', 'ann')
    reply = dict(msg(OWNER, '2'), replies={'nodes': [msg('ann', '4')]})                     # under an old comment
    assert last_word(thread(msg('ann', '1'), [reply, msg(OWNER, '3')])) == ('4', 'ann')
    bot = {'createdAt': '5', 'author': {'__typename': 'Bot', 'login': 'dependabot'}}
    assert last_word(thread(msg(OWNER, '1'), [bot])) is None
    assert last_word(thread(msg('ann', '1'), [], '2', 'ann')) == ('1', 'ann')               # closed by its writer
    asked = [msg(OWNER, '2'), msg('ann', '3'), msg('bob', '4', [OWNER])]                    # a reaction on a later one
    assert last_word(thread(msg('ann', '1'), asked)) == ('3', 'ann')
    edited = dict(msg('ann', '1'), lastEditedAt='3', editor={'login': 'ann'})               # changed after the answer
    assert last_word(thread(edited, [msg(OWNER, '2')])) == ('3', 'ann')
    tidied = dict(msg('ann', '1'), lastEditedAt='3', editor={'login': OWNER})               # by the owner: no news
    assert last_word(thread(tidied, [msg(OWNER, '2')])) is None
    spam = dict(msg('eve', '3'), isMinimized=True)
    assert last_word(thread(msg('ann', '1'), [msg(OWNER, '2'), spam])) is None
    draft = {'submittedAt': None, 'author': {'__typename': 'User', 'login': OWNER}}         # the owner's unsent review
    review = lambda nodes: dict(thread(msg('ann', '1'), [msg('ann', '2')]), reviews={'nodes': nodes})
    assert last_word(review([draft])) == ('2', 'ann')
    assert last_word(review([{'submittedAt': '3', 'author': {'__typename': 'User', 'login': OWNER}}])) is None


if __name__ == '__main__':
    self_check()
    found = waiting(int(sys.argv[1]) if len(sys.argv) > 1 else 45)
    if found is None:
        print('GitHub cannot be reached (gh)')
        sys.exit(2)
    for r in found:
        print('%s  %-21s %-12s #%-4d @%-20s %s' % (r['at'], r['repo'], r['kind'], r['number'], r['who'], r['title']))
    print('%d waiting for an answer' % len(found))
    sys.exit(1 if found else 0)
