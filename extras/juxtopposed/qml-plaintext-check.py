#!/usr/bin/env python3
# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
"""Fails when a QML Text shows outside data (a media title, a channel name, a device name...) in the default format.

A Text with no textFormat is AutoText: a string that looks like HTML is drawn as HTML, and an <img> in it is loaded
from its address. So a playlist, a guide or a device on the network could change what the interface shows and make
the app ask a server of theirs. Every Text whose text: is not a fixed string needs a textFormat (Text.PlainText,
or Text.StyledText where the QML builds the HTML itself and escapes what it puts in).

    python3 extras/juxtopposed/qml-plaintext-check.py      # exit 1 on any such Text
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'modules', 'gui', 'qt')
# a text: that names one of these shows data from outside the app
OUTSIDE = re.compile(r'(?:\b|_)(model\.|modelData|title|name|artist|album|programme|program|channel|description|subtitle|'
                     r'display|label|mrl|url|lang|genre|showName|show|provider|source|summary|text|'
                     r'value|version|author|status|folder|error|message|detail|note)\w*'
                     # (and the end of a longer name: folderName, latestVersion, errorText, fileNames)
                     r'|[a-z0-9](Name|Title|Text|Version|Url|Mrl|Path|Summary|Status|Value|Author|Error|Label|Folder|'
                     r'Message|Detail|Note)s?\b', re.I)
# what stands for the body of a JavaScript  text: { ... }  in an item's own lines
SCRIPT = '<script>'
STRING = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'')
# an expression that goes on: its line ends open, or the next one starts with what cannot start a line of QML
OPEN_END = re.compile(r'(?:[?:+\-*%(,\[=&|<!]|\breturn)$')
GOES_ON = re.compile(r'[?:+*%)\],.&|=<>]')
# a // comment at the end of a line (not one inside a string)
COMMENT = re.compile(STRING.pattern + r'|(//.*$)')
# a text that is fixed: a string, or a translated one, and nothing else (its strings emptied first)
FIXED = re.compile(r'(?:(?:qsTr|qsTrId|qsTranslate|I18n\.\w+)\(\s*""(?:\s*,\s*(?:""|[\w.]+))*\s*\)|"")$')
# the ${...} of a template string: its braces are no item's
TEMPLATE = re.compile(r'\$\{([^{}]*)\}')


def no_comment(line):
    """the line without the // comment at its end"""
    return COMMENT.sub(lambda m: '' if m.group(1) else m.group(0), line).rstrip()


def text_of(own):
    """the whole expression of an item's own text:, its lines joined; None when it has none"""
    lines = [no_comment(line) for line in own.split('\n')]
    for n, line in enumerate(lines):
        # (at the start of a line, or behind a ';' on a line of several properties)
        m = re.search(r'(?:^|;)\s*text:\s*(.*)$', line)
        if not m:
            continue
        expr = m.group(1).strip()
        for more in lines[n + 1:]:
            more = more.strip()
            if not more:
                continue
            if expr and not OPEN_END.search(expr) and expr.count('(') <= expr.count(')') and not GOES_ON.match(more):
                break
            expr = (expr + ' ' + more).strip()
        return expr
    return None


def own_lines(raw):
    """an item's own lines (its children left out), and the body of its own JavaScript  text: { ... }"""
    own, script, depth, start, opened, is_text = [], '', 0, 0, 0, False
    for i, c in enumerate(raw):
        if c == '{':
            if depth == 0:
                own.append(raw[start:i])
                opened, is_text = i, re.search(r'(^|\n)[ \t]*text:[ \t]*$', raw[:i]) is not None
            depth += 1
        elif c == '}' and depth:
            depth -= 1
            if depth == 0:
                if is_text:
                    script = raw[opened + 1:i]
                    own.append(SCRIPT)
                start = i + 1
    own.append(raw[start:])
    return ''.join(own), script


def blocks(src):
    """(line, own lines, the body of a JavaScript text:) of every Text { ... }"""
    for m in re.finditer(r'(^|[\s:])(Text|T\.Label|Controls\.Label|Label)\s*\{', src):
        depth, i = 1, m.end()
        while i < len(src) and depth:
            if src[i] == '{':
                depth += 1
            elif src[i] == '}':
                depth -= 1
            i += 1
        yield (src.count('\n', 0, m.start(2)) + 1,) + own_lines(src[m.end():i - 1])


TEXT_ROOT = re.compile(r'^\s*(Text|T\.Label|Controls\.Label|Label|T\.TextArea|TextEdit)\s*\{', re.M)
# components whose root is a Text and that leave textFormat to their users, with the reason
ROOT_ALLOWED = {
    'LabelExt.qml': 'the update pane colours the version with <font>',
    'RedesignSectionTitle.qml': "the app's own section names only",
    'EditorDummyButton.qml': "the toolbar editor's own button names",
    'RedesignTextArea.qml': 'a text box: what is typed is never parsed (TextArea is plain by default)',
}


def root_type(src):
    """the type of the file's root object (after the imports), or None"""
    body = re.sub(r'//[^\n]*|/\*.*?\*/', '', src, flags=re.S)
    last = body.rfind('\nimport ')
    m = TEXT_ROOT.search(body[body.find('\n', last + 1) if last >= 0 else 0:])
    first = re.search(r'^\s*[A-Z][\w.]*\s*\{', body[body.find('\n', last + 1) if last >= 0 else 0:], re.M)
    return m.group(1) if m and first and m.start() == first.start() else None


def flagged(src):
    """(line, text expression) of every Text of src that shows outside data with no textFormat"""
    for line, own, script in blocks(TEMPLATE.sub(r'$(\1)', src)):
        expr = text_of(own)
        if not expr or 'textFormat' in own:
            continue
        if FIXED.match(STRING.sub('""', expr)):
            continue
        # (a JavaScript body: what it names outside its fixed strings, on one line)
        if expr.startswith(SCRIPT):
            expr = ' '.join(STRING.sub('""', script).split())
        if OUTSIDE.search(expr):
            yield line, expr


# (QML, how many of its Text items must be reported): the check checked, at every run
SAMPLES = (
    ('Text {\n text: model.title\n}', 1),
    ('Text {\n text:\n  model.title\n}', 1),
    ('Text {\n text: folderButton.folderName\n}', 1),
    ('Text {\n text: {\n  if (a)\n   return qsTr("Play")\n  return row.value\n }\n}', 1),
    ('Text {\n text: {\n  return a ? qsTr("Name") : qsTr("Title")\n }\n}', 0),
    ('Text {\n textFormat: Text.PlainText\n text: {\n  return row.value\n }\n}', 0),
    ('Text {\n text: qsTr("Fixed")\n Rectangle {\n  property string s: {\n   return model.title\n  }\n }\n}', 0),
    ('Text {\n text: qsTr("Fixed")\n T.ToolTip.text: model.title\n}', 0),
    # an expression on more lines than one
    ('Text {\n text: a ? qsTr("A")\n  : model.title\n}', 1),
    ('Text {\n text: a ?\n  qsTr("A") : model.title\n}', 1),
    ('Text {\n text: qsTr("%1 of them")\n  .arg(model.title)\n}', 1),
    ('Text {\n text: qsTr("Fixed")\n font.family: model.title\n}', 0),
    # the end of a longer name, a name behind an underscore, a body with something behind its brace
    ('Text {\n text: root.shortcutText\n}', 1),
    ('Text {\n text: root.fileNames\n}', 1),
    ('Text {\n text: root._name\n}', 1),
    ('Text {\n text: root.message\n}', 1),
    ('Text {\n text: {\n  return model.title\n } // (a note)\n}', 1),
    # a comment behind an open line, several properties on a line, a template string, a fixed start
    ('Text {\n text: busy ? // (why)\n  qsTr("A") : model.title\n}', 1),
    ('Text { color: c; text: model.title }', 1),
    ('Text {\n text: `${model.title}`\n}', 1),
    ('Text {\n text: qsTr("A")\n  || model.title\n}', 1),
    ('Text {\n text: qsTr("Title") // (its name)\n}', 0),
    ('Text {\n text: I18n.qtr("Name")\n}', 0),
    ('Text {\n text: qsTr("%n title(s)", "", root.count)\n}', 0),
)


def main():
    for qml, count in SAMPLES:
        assert len(list(flagged(qml))) == count, 'the check itself is wrong on: ' + qml
    found = []
    for folder, _, names in os.walk(ROOT):
        for name in sorted(names):
            if not name.endswith('.qml'):
                continue
            path = os.path.join(folder, name)
            with open(path, encoding='utf-8') as f:
                src = f.read()
            # a component that is a Text (the player's title, a label): its users set its text, so it says
            # how the text is drawn itself
            kind = root_type(src)
            if kind and name not in ROOT_ALLOWED and not re.search(r'(?m)^ {4}textFormat:', src):
                found.append('%s  a %s component with no textFormat of its own' % (os.path.relpath(path, ROOT), kind))
            for line, expr in flagged(src):
                found.append('%s:%d  text: %s' % (os.path.relpath(path, ROOT), line, expr[:90]))
    for f in found:
        print(f)
    if found:
        print('%d Text item(s) show outside data with the default (rich) format: add textFormat: Text.PlainText'
              % len(found))
        return 1
    print('qml-plaintext-check: every Text that shows outside data has a textFormat')
    return 0


if __name__ == '__main__':
    sys.exit(main())
