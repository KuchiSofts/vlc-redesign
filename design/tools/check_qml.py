#!/usr/bin/env python3
# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
"""Checks that the desktop app uses the values of design/tokens.json.

For every token, $extensions["org.vlc-redesign"].code lists where the code
writes the value:

    {"file": "...", "find": "readonly property color textMuted: \"{value}\""}

"find" is literal text with {value} where the value stands (any run of
spaces or line breaks matches any other); "after" starts the search after a
literal anchor; "nth" picks one match (0 = the first), otherwise every match
must hold the value. For a shadow, "field" names the part (offsetY, blur,
spread, alpha) and "factor" what the code multiplies it by.

It also checks:
  - VLCStyle.redesign.accentChoices against accent.choice (order and colours),
  - Dim, Bright and Bright (light) of every accent against the rule
    (0.81 x, 0.26 x, #DEDEDE tinted 35 %; 1 per channel of rounding allowed),
  - the light colour map of VLCStyle.redesign.color() against the light
    tokens, both ways (a light token whose dark value the map turns into
    something else fails),
  - every color(dark, light) call of the QML: a light value given wins over
    the map, so one that differs from the map's value fails unless it is a
    listed exception (LIGHT_EXCEPTIONS, design/light-theme.md),
  - design/icons and design/fonts against the app's files (sync_assets.py),
  - design/build against what export.py generates now,
  - the QML files of buildsystem/qml.am against qml/meson.build, and that a
    file using a singleton of another module (SVGColorImage, Player...)
    imports that module.

    python design/tools/check_qml.py        # exit 1 on any difference

Standard library only.
"""

import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
TOKENS = ROOT / "design" / "tokens.json"
VLCSTYLE = ROOT / "modules" / "gui" / "qt" / "style" / "qml" / "VLCStyle.qml"
EXT = "org.vlc-redesign"

sys.path.insert(0, str(HERE))
import export  # noqa: E402
import sync_assets  # noqa: E402

COLOR_RE = r"(#[0-9A-Fa-f]{8}|#[0-9A-Fa-f]{6}|0x[0-9A-Fa-f]{2},\s*0x[0-9A-Fa-f]{2},\s*0x[0-9A-Fa-f]{2})"
NUMBER_RE = r"(-?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+))"


def walk(node, path=(), inherited=None):
    """Yields (path, token, $type) for every token"""
    if not isinstance(node, dict):
        return
    kind = node.get("$type", inherited)
    if "$value" in node:
        yield path, node, kind
        return
    for key, child in node.items():
        if not key.startswith("$"):
            yield from walk(child, path + (key,), kind)


def norm_color(text):
    text = text.strip()
    if text.startswith("0x"):
        return "#" + "".join(p.strip()[2:] for p in text.split(",")).upper()
    return text.upper()


def number(value):
    if isinstance(value, (int, float)):
        return float(value)
    return float(re.match(r"-?[0-9.]+", str(value)).group(0))


def literal(text):
    """Regex for literal text, any whitespace run matching any other"""
    parts = re.split(r"(\s+)", text)
    return "".join(r"\s+" if p.isspace() else re.escape(p) for p in parts if p)


def pattern(find, kind):
    if "{value}" not in find:
        raise ValueError(f"no {{value}} in {find!r}")
    before, after = find.split("{value}", 1)
    return re.compile(literal(before) + (COLOR_RE if kind == "color" else NUMBER_RE) + literal(after))


_files = {}


def source(rel):
    if rel not in _files:
        _files[rel] = (ROOT / rel).read_text(encoding="utf-8", errors="replace")
    return _files[rel]


def expected_value(token, kind, ref):
    """(value to compare, kind of comparison) for a code reference"""
    value = token["$value"]
    if kind == "shadow":
        field = ref["field"]
        if field == "alpha":
            color = value["color"]
            return int(color[7:9], 16) if len(color) == 9 else 255, "alpha"
        return number(value[field]) * ref.get("factor", 1), "number"
    if kind == "color":
        return value.upper(), "color"
    return number(value) * ref.get("factor", 1), "number"


def same(want, got, how):
    if how == "color":
        return norm_color(got) == want
    if how == "alpha":
        return round(float(got) * 255) == want
    return abs(float(got) - want) < 1e-6


def check_ref(name, token, kind, ref):
    rel = ref["file"]
    try:
        text = source(rel)
    except OSError:
        return [f"{name}: {rel} not found"]
    start = 0
    if "after" in ref:
        m = re.search(literal(ref["after"]), text)
        if not m:
            return [f"{name}: {rel}: anchor {ref['after']!r} not found"]
        start = m.end()
    regex = pattern(ref["find"], "color" if kind == "color" or ref.get("field") == "color" else "number")
    matches = list(regex.finditer(text, start))
    if "nth" in ref:
        if len(matches) <= ref["nth"]:
            return [f"{name}: {rel}: {ref['find']!r} not found (match {ref['nth']} of {len(matches)})"]
        matches = [matches[ref["nth"]]]
    if not matches:
        return [f"{name}: {rel}: {ref['find']!r} not found"]
    want, how = expected_value(token, kind, ref)
    problems = []
    for m in matches:
        if not same(want, m.group(1), how):
            line = text.count("\n", 0, m.start()) + 1
            shown = f"#{want:02X} alpha" if how == "alpha" else want
            problems.append(f"{name}: {rel}:{line} has {m.group(1)}, tokens.json {shown}")
    return problems


def get(tokens, dotted):
    node = tokens
    for key in dotted.split("."):
        node = node[key]
    return node


def rgb(hex_color):
    return [int(hex_color[i:i + 2], 16) for i in (1, 3, 5)]


def check_accents(tokens, style):
    problems = []
    choices = tokens["accent"]["choice"]
    names = [k for k in choices if not k.startswith("$")]
    m = re.search(r"accentChoices:\s*\[([^\]]*)\]", style)
    code = [c.upper() for c in re.findall(r"#[0-9A-Fa-f]{6}", m.group(1))] if m else []
    mine = [choices[n]["main"]["$value"].upper() for n in names]
    if code != mine:
        problems.append(f"accent.choice: VLCStyle accentChoices {code}, tokens.json {mine}")
    rule = tokens["accent"]["rule"]
    dim_f, bright_f = rule["dimFactor"]["$value"], rule["brightFactor"]["$value"]
    base, amount = rgb(rule["lightTintBase"]["$value"]), rule["lightTintAmount"]["$value"]
    default = tokens["accent"]["default"]["$value"].upper()
    for n in names:
        main = choices[n]["main"]["$value"].upper()
        c = rgb(main)
        if main == default:
            want_dim = rgb(tokens["accent"]["defaultDim"]["$value"])
            want_bright = rgb(tokens["accent"]["defaultBright"]["$value"])
        else:
            want_dim = [v * dim_f for v in c]
            want_bright = [v * bright_f for v in c]
        want_light = [b + (v - b) * amount for b, v in zip(base, c)]
        for part, want in (("dim", want_dim), ("bright", want_bright), ("brightLight", want_light)):
            got = rgb(choices[n][part]["$value"])
            if any(abs(g - w) > 1.0 for g, w in zip(got, want)):
                problems.append(f"accent.choice.{n}.{part}: {choices[n][part]['$value']}, the rule gives "
                                + "#" + "".join(f"{round(w):02X}" for w in want))
    return problems


def check_light_map(tokens, style):
    problems = []
    m = re.search(r"_lightColors:\s*\(\{(.*?)\}\)", style, re.S)
    if not m:
        return ["VLCStyle.qml: _lightColors not found"]
    table = {k.upper(): v.upper() for k, v in re.findall(r'"(#[0-9A-Fa-f]{6})":\s*"(#[0-9A-Fa-f]{6})"', m.group(1))}
    dark = {}
    for path, token, kind in walk(tokens["color"]["dark"], ("color", "dark")):
        dark.setdefault(token["$value"].upper(), []).append(".".join(path))
    pairs = {}
    for path, token, kind in walk(tokens["color"]["light"], ("color", "light")):
        link = token.get("$extensions", {}).get(EXT, {}).get("darkToken")
        if link:
            pairs[link] = (".".join(path), token["$value"].upper())
    for path_dark, (path_light, light) in pairs.items():
        value = get(tokens, path_dark)["$value"].upper()
        if value in table and table[value] != light:
            problems.append(f"{path_light}: {light}, but VLCStyle.redesign.color({value}) gives {table[value]}")
    for key, light in table.items():
        names = dark.get(key)
        if not names:
            problems.append(f"VLCStyle _lightColors {key} -> {light}: no dark token has {key}")
            continue
        if not any(n in pairs and pairs[n][1] == light for n in names):
            problems.append(f"VLCStyle _lightColors {key} -> {light}: no light token of {', '.join(names)} has {light}")
    return problems


# Calls whose light value is meant to differ from the map's (file, dark value,
# light value); design/light-theme.md gives the Figma evidence of each.
# Wherever Figma "Player - Light" shows a value, it is the map's, but for the
# rows of the Compact Library, which keep their own measured grey.
LIGHT_EXCEPTIONS = {
    ("modules/gui/qt/player/qml/CompactLibrary.qml", "#8F8F8F", "#8F8F8F"),
    ("modules/gui/qt/player/qml/CompactLibrary.qml", "#969696", "#8F8F8F"),
    # the subtitle panel's chosen language keeps its own lighter grey (2026-11-27,
    # when #1F1F1F got the menus' #9C9C9B in the map for #266)
    ("modules/gui/qt/player/qml/SubtitleTracksPanel.qml", "#1F1F1F", "#B4B4B3"),
}


def _call_args(text, start):
    """The top-level arguments of the call whose "(" ends at start"""
    depth, begin, out = 0, start, []
    for i in range(start, len(text)):
        ch = text[i]
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            if depth == 0:
                out.append(text[begin:i].strip())
                return out
            depth -= 1
        elif ch == "," and depth == 0:
            out.append(text[begin:i].strip())
            begin = i + 1
    return out


def check_light_calls(style):
    """A color(dark, light) call gives its light value, which wins over the
    map: one that differs from the map's must be a listed exception"""
    problems = []
    m = re.search(r"_lightColors:\s*\(\{(.*?)\}\)", style, re.S)
    if not m:
        return ["VLCStyle.qml: _lightColors not found"]
    table = {k.upper(): v.upper() for k, v in re.findall(r'"(#[0-9A-Fa-f]{6})":\s*"(#[0-9A-Fa-f]{6})"', m.group(1))}
    props = {k: v.upper() for k, v in re.findall(r'readonly property color (\w+):\s*"(#[0-9A-Fa-f]{6})"', style)}

    def resolve(arg):
        if re.fullmatch(r'"#[0-9A-Fa-f]{6}"', arg):
            return arg.strip('"').upper()
        ref = re.fullmatch(r"VLCStyle\.redesign\.(\w+)", arg)
        return props.get(ref.group(1)) if ref else None

    qml = ROOT / "modules" / "gui" / "qt"
    for path in sorted(list(qml.rglob("*.qml")) + list(qml.rglob("*.js"))):
        text = path.read_text(encoding="utf-8")
        rel = path.relative_to(ROOT).as_posix()
        for call in re.finditer(r"VLCStyle\.redesign\.color\(", text):
            args = _call_args(text, call.end())
            if len(args) < 2 or args[1] == "undefined":
                continue
            dark = resolve(args[0])
            if dark not in table:
                continue
            light = resolve(args[1]) if args[1].startswith('"') else None
            if light == table[dark] or (rel, dark, light) in LIGHT_EXCEPTIONS:
                continue
            line = text.count("\n", 0, call.start()) + 1
            problems.append(f"{rel}:{line}: color({dark}, {args[1]}) differs from the map's {table[dark]} "
                            "(write the map's value, leave the light value out, or list the exception)")
    return problems


QT = ROOT / "modules" / "gui" / "qt"
BACKSLASH = chr(92)


def qml_owners():
    """{file: (module, singleton)} of buildsystem/qml.am: its lists
    libqml_module_<module>_a_QML and _a_Singleton_QML"""
    owners, current, single = {}, None, False
    for line in (QT / "buildsystem" / "qml.am").read_text(encoding="utf-8").splitlines():
        start = re.match(r"libqml_module_(\w+?)_a_(Singleton_)?QML\s*\+?=\s*(.*)", line)
        if start:
            current, single, rest = start.group(1), bool(start.group(2)), start.group(3)
        elif current:
            rest = line
        else:
            continue
        # (make takes a comment on to the end of the joined lines: what
        # follows it in the list is no part of it)
        commented = "#" in rest
        rest = rest.split("#", 1)[0]
        for name in re.findall(r"[\w/.-]+\.qml", rest):
            owners[name] = (current, single)
        if commented or not rest.rstrip().endswith(BACKSLASH):
            current = None
    return owners


def meson_modules():
    """{file: (module, singleton)} and {module: URI} of qml/meson.build"""
    text = (QT / "buildsystem" / "qml" / "meson.build").read_text(encoding="utf-8")
    # (a commented line lists nothing; a # inside quotes is no comment)
    text = re.sub(r"(?m)^((?:[^'#\n]|'[^'\n]*')*)#.*$", r"\1", text)
    files, uris = {}, {}
    for block in re.split(r"qml_modules\s*\+=\s*\{", text)[1:]:
        block = re.split(r"\n\}", block, maxsplit=1)[0]
        name = re.search(r"'name'\s*:\s*'([^']+)'", block)
        target = re.search(r"'target'\s*:\s*'([^']+)'", block)
        if not name or not target:
            continue
        uris[target.group(1)] = name.group(1)
        for key, body in re.findall(r"'(\w+)'\s*:\s*files\((.*?)\)", block, flags=re.S):
            for path in re.findall(r"'([^']+\.qml)'", body):
                files[re.sub(r"^(\.\./)+", "", path)] = (target.group(1), key == "singletons")
    # (a file built only with an option: qml_<module>_extra_files += '...',
    # in this list only: one named in the Qt module's own meson.build is not
    # counted, this list starts each of those variables empty)
    for target, path in re.findall(r"qml_(\w+?)_extra_files\s*\+=\s*'([^']+\.qml)'", text):
        files[re.sub(r"^(\.\./)+", "", path)] = (target, False)
    return files, uris


def cpp_names():
    """({name: URI} of the singletons, {name: {URI}} of the other types)
    registered from C++ in a block with `const char* uri = "..."`:
    qmlRegisterSingleton*, qmlRegisterType, qmlRegisterUncreatableType,
    qmlRegisterUncreatableMetaObject, and the QML_ELEMENT / QML_NAMED_ELEMENT
    classes given to qmlRegisterTypesAndRevisions there (QML_SINGLETON ones
    are singletons)"""
    classes, single_classes = {}, set()
    for header in list(QT.rglob("*.hpp")) + list(QT.rglob("*.h")):
        text = header.read_text(encoding="utf-8", errors="replace")
        if "QML_" not in text:
            continue
        # (an export macro may stand before the name; `final` after it)
        starts = [(m.start(), m.group(1) or m.group(2)) for m in re.finditer(
            r"\b(?:class|struct)\s+(?:\w+\s+)??(\w+)\s*(?:final\s*)?[:{]|\bnamespace\s+(?:\w+\s*::\s*)*(\w+)\s*\{", text)]
        for macro in re.finditer(r"\bQML_(SINGLETON|ELEMENT|NAMED_ELEMENT)\b", text):
            owner = [s for s in starts if s[0] < macro.start()]
            if not owner:
                continue
            start, cls = owner[-1]
            following = [s[0] for s in starts if s[0] > start]
            end = following[0] if following else len(text)
            named = re.search(r"QML_NAMED_ELEMENT\(\s*(\w+)\s*\)", text[start:end])
            classes[cls] = named.group(1) if named else cls
            if macro.group(1) == "SINGLETON":
                single_classes.add(cls)
    singletons, types = {}, {}
    for source in QT.rglob("*.cpp"):
        text = source.read_text(encoding="utf-8", errors="replace")
        if "uri" not in text:
            continue
        # (a call in a comment registers nothing; raw strings, numbers (their
        # digit separators), strings and character literals are kept whole, so
        # a quote or a // in one does not start or end anything; a // comment
        # goes on after a backslash at the end of its line)
        text = re.sub(r'(?<!\w)(?:u8|[uUL])?R"([^()\\\s]{0,16})\(.*?\)\1"'
                      r"|(?<![\w.])\.?\d(?:'?[\w.]|[eEpP][+-])*"
                      r"|'(?:[^'\\\n]|\\.)+'"
                      r'|"(?:[^"\\\n]|\\.)*"'
                      r"|//(?:\\[ \t]*\n|[^\n])*|/\*.*?\*/",
                      lambda m: " " if m.group().startswith("/") else m.group(), text, flags=re.S)
        for block in re.split(r"const\s+char\s*\*\s*uri\s*=\s*", text)[1:]:
            uri = re.match(r'"([^"]+)"', block)
            if not uri:
                continue
            uri = uri.group(1)
            for name in re.findall(r'qmlRegisterSingleton\w*\s*(?:<[^>]*>)?\s*\(\s*uri\s*,[^;]*?"(\w+)"', block):
                singletons.setdefault(name, uri)
            for name in re.findall(r'qmlRegister(?:Uncreatable)?(?:Type|MetaObject)\s*(?:<[^>]*>)?\s*\([^;]*?\buri\b[^;]*?"(\w+)"',
                                   block):
                types.setdefault(name, set()).add(uri)
            # (any call of that form but a singleton's: a qmlRegisterType kept
            # in a variable, FlickableScrollHandler; nested template
            # arguments; qmlRegisterExtendedType)
            for callee, name in re.findall(r'\b(\w+)\s*(?:<[^;(]*>)?\s*\(\s*uri\s*,\s*\w+\s*,\s*\w+\s*,\s*"(\w+)"', block):
                if not callee.startswith("qmlRegisterSingleton"):
                    types.setdefault(name, set()).add(uri)
            for cls in re.findall(r"qmlRegisterTypesAndRevisions\s*<\s*(?:[\w:]+::)?(\w+)\s*>\s*\(\s*uri", block):
                if cls in single_classes:
                    singletons.setdefault(classes[cls], uri)
                elif cls in classes:
                    types.setdefault(classes[cls], set()).add(uri)
    return singletons, types


# comments, regular expressions (after an operator or an opening bracket)
# and strings of the three kinds: a name inside one is no use of it, but
# what a template string puts in with ${...} is code
NOT_CODE = re.compile(r"//[^\n]*|/\*.*?\*/"
                      r"|(?<=[(,=:\[!&|?{};])[ \t]*/(?![/*])(?:[^/\\\n\[]|\\.|\[(?:[^\]\\\n]|\\.)*\])+/[a-z]*"
                      r"|\"(?:[^\"\\\n]|\\.)*\"|'(?:[^'\\\n]|\\.)*'|`(?:[^`\\]|\\.)*`", re.S)


def without_strings(text):
    return NOT_CODE.sub(lambda m: " ".join(re.findall(r"\$\{([^}]*)\}", m.group()))
                        if m.group().startswith("`") else " ", text)


def check_qml_lists():
    """The two build systems list the same QML files, in the same modules
    (one left out of qml.am is missing from the module in the autotools
    builds, the desktop ones, and only shows when the app runs); a file that
    uses a singleton or a type of another module imports that module (a
    singleton it cannot find stops the binding that uses it, a type the
    whole file, again only when the app runs)."""
    problems = []
    owners = qml_owners()
    meson, uris = meson_modules()
    meson = {name: place for name, place in meson.items() if not name.startswith("tests/")}
    for name in sorted(set(meson) - set(owners)):
        problems.append(f"{name}: in qml/meson.build, not in qml.am")
    for name in sorted(set(owners) - set(meson)):
        problems.append(f"{name}: in qml.am, not in qml/meson.build")
    for name in sorted(set(owners) & set(meson)):
        if owners[name] != meson[name]:
            problems.append(f"{name}: qml.am has it in {owners[name]}, qml/meson.build in {meson[name]}"
                            " (module, singleton)")
    singletons, types = cpp_names()
    for name, (module, single) in owners.items():
        if module not in uris:
            continue
        if single:
            singletons.setdefault(Path(name).stem, uris[module])
        else:
            types.setdefault(Path(name).stem, set()).add(uris[module])
    # every name, with the modules that give it (lowercase ones are not types)
    given = {name: {uri} for name, uri in singletons.items()}
    for name, where in types.items():
        if name[:1].isupper():
            given.setdefault(name, set()).update(where)
    # (IconLabel, which QtQuick.Controls.impl gives too, is found there as
    # well: Menubar.qml uses Qt's one. SystemPalette, which QtQuick gives too,
    # counts as VLC's only, or almost every file would pass: a file that wants
    # Qt's one names it through an alias, QQ.SystemPalette)
    if "IconLabel" in given:
        given["IconLabel"].add("QtQuick.Controls.impl")
    for name, (module, single) in sorted(owners.items()):
        path = QT / name
        if not path.exists():
            problems.append(f"{name}: listed in qml.am, not in the tree")
            continue
        text = path.read_text(encoding="utf-8-sig", errors="replace")
        if bool(re.search(r"^\s*pragma\s+Singleton\b", text, flags=re.M)) != single:
            problems.append(f"{name}: " + ("listed as a singleton without pragma Singleton" if single
                                           else "pragma Singleton, not listed as a singleton"))
        code = without_strings(text)
        imports, aliases = set(), set()
        for line in code.splitlines():
            for part in line.split(";"):
                found = re.match(r"\s*import\s+([\w.]+)(?:\s+[\d.]+)?(?:\s+as\s+(\w+))?\s*$", part)
                if found and found.group(2):
                    aliases.add(found.group(2))
                elif found:
                    imports.add(found.group(1))
        # (names the file gives itself: its inline components and functions;
        # its enums' declarations are left out, their values are only reached
        # after a dot)
        local = set(re.findall(r"\b(?:component|function)\s+(\w+)\s*[:(]", code))
        code = re.sub(r"\benum\s+\w+\s*\{[^}]*\}", " ", code)
        own = uris.get(module)
        # (the names the file has, once: a search for each of some 600 names
        # in each of some 500 files took half a minute)
        words = set(re.findall(r"(?<![\w.])([A-Z]\w*)", code))
        for used in sorted(words & given.keys()):
            where = given[used]
            if (own in where or where & imports or used in aliases or Path(name).stem == used
                    or used in local):
                continue
            for use in re.finditer(r"(?<![\w.])" + used + r"(?!\w)", code):
                # (an object's key, { Name: ... }, is no use of it)
                before = code[:use.start()].rstrip()[-1:]
                if before in ("{", ",") and re.match(r"\s*:(?!:)", code[use.end():]):
                    continue
                problems.append(f"{name}: uses {used} without import " + " or ".join(sorted(where, key=lambda m: (not m.startswith("VLC."), m))))
                break
    return problems


def check_tool_button_palette():
    """The palettes give a tool button no background colour of their own
    while it is hovered or pressed, and none at rest but the transparent one:
    the redesign's buttons draw their own states. VideoLAN's palettes have
    such colours since 2026-12, for buttons their QML draws "flat"; merged
    in without that QML, each plain button got a box under the pointer (and,
    with the System colours, a box at rest)."""
    problems = []

    def code(rel):
        return re.sub(r"//[^\n]*", "", (QT / rel).read_text(encoding="utf-8"))

    rel = "style/systempalette.cpp"
    blocks = re.findall(r"C::ColorSet CS = C::ToolButton;(.*?)\n    \}", code(rel), flags=re.S)
    if len(blocks) != 2:
        problems.append(f"{rel}: the tool button of the two palettes not found ({len(blocks)})")
    for block in blocks:
        for section, state, value in re.findall(
                r"setColor\(\s*CS,\s*C::(Bg|Fg),\s*C::Primary,\s*C::(\w+),\s*([^;]*?)\);", block):
            if section == "Bg" and state != "Normal":
                problems.append(f"{rel}: a background for the {state.lower()} tool button")
            elif section == "Bg" and value != "Qt::transparent":
                problems.append(f"{rel}: the tool button at rest is {value}, not Qt::transparent")
            elif section == "Fg" and state == "Pressed":
                # (without it a pressed icon keeps the colour at rest, 60 %)
                problems.append(f"{rel}: a colour of its own for the pressed tool button's icon")

    own = r"\(\s*obj,\s*CS,\s*VQTC_SECTION_BG,\s*VQTC_NAME_PRIMARY,\s*VQTC_STATE_(\w+),\s*([^;]*?)\);"
    # the System colours: the system's button colour for every state, then the
    # fork's two lines that take it away at rest (and from a disabled button)
    rel = "style/systempalettethemeprovider.cpp"
    block = re.search(r"auto CS = VQTC_SET_TOOL_BUTTON;(.*?)\n    \}", code(rel), flags=re.S)
    if not block:
        problems.append(f"{rel}: the tool button not found")
    else:
        text = block.group(1)
        found = re.findall("setQtColor" + own, text)
        for state, value in found:
            if not (state in ("NORMAL", "DISABLED") and value == "buttonBgNormal"):
                problems.append(f"{rel}: a background of its own ({value}) for the {state.lower()} tool button")
        for state in ("NORMAL", "DISABLED"):
            if (state, "buttonBgNormal") not in found:
                problems.append(f"{rel}: the {state.lower()} tool button is not given buttonBgNormal"
                                " (the system's button colour shows behind every icon)")
        last = max((m.end() for m in re.finditer("setQtColor" + own, text)), default=0)
        if re.search(r"setQtColorSetBg\(\s*obj,\s*CS,\s*VQTC_NAME_PRIMARY", text[last:]):
            problems.append(f"{rel}: the system's button colour is written after the lines that take it away at rest")
    # GTK: the theme's own colours, none written over them
    rel = "style/gtkthemeprovider/gtkthemeprovider.cpp"
    block = re.search(r"auto CS = VQTC_SET_TOOL_BUTTON;(.*?)\n    \}", code(rel), flags=re.S)
    if not block:
        problems.append(f"{rel}: the tool button not found")
    else:
        for state, value in re.findall("setGtkColor" + own, block.group(1)):
            problems.append(f"{rel}: a background of its own ({value}) for the {state.lower()} tool button")
    return problems


def check_tokens(tokens):
    problems, checked, unchecked, refs = [], 0, [], 0
    for path, token, kind in walk(tokens):
        name = ".".join(path)
        if "$description" not in token:
            problems.append(f"{name}: no $description")
        code = token.get("$extensions", {}).get(EXT, {}).get("code", [])
        if not code:
            unchecked.append(name)
            continue
        checked += 1
        for ref in code:
            refs += 1
            problems += check_ref(name, token, kind, ref)
    return problems, checked, unchecked, refs


def main():
    tokens = json.loads(TOKENS.read_text(encoding="utf-8"))
    style = VLCSTYLE.read_text(encoding="utf-8")
    problems, checked, unchecked, refs = check_tokens(tokens)
    accent = check_accents(tokens, style)
    light = check_light_map(tokens, style) + check_light_calls(style)
    assets = sync_assets.compare()
    build = export.compare()
    lists = check_qml_lists()
    palette = check_tool_button_palette()
    for title, items in (("tokens and code", problems), ("accents", accent), ("light colours", light),
                         ("icons and fonts (run design/tools/sync_assets.py)", assets),
                         ("design/build (run design/tools/export.py)", build),
                         ("QML files of both build systems, and their imports", lists),
                         ("tool buttons: no background from the palettes", palette)):
        print(f"{title}: {'ok' if not items else f'{len(items)} difference(s)'}")
        for p in items:
            print(f"  {p}")
    print(f"{checked} tokens checked against {refs} places in the code; "
          f"{len(unchecked)} design-only tokens (no single place in the code holds them)")
    return 1 if problems or accent or light or assets or build or lists or palette else 0


if __name__ == "__main__":
    sys.exit(main())
