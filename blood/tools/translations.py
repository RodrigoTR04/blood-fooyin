#!/usr/bin/env python3
"""Collects the texts of the window and brings the files in translations/ up to date.

    python3 tools/translations.py                 # what's translated in translations/ is kept, and what isn't left out
    python3 tools/translations.py de              # everything that can be translated is in that language's file, or a new one

Texts that the C++ version has too start with what ../data/translations has for them. The files can be edited with Qt
Linguist or any editor. The player reads them from translations/ next to the program or in its own folder."""
import glob
import os
import re
import sys
from xml.etree import ElementTree
from xml.sax.saxutils import escape

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CPP = os.path.join(HERE, "..", "data", "translations")
OWN = os.path.join(HERE, "translations")
TEXT = r'"((?:[^"\\$]|\\.)*)"'
# Texts that come from tables are only looked up when they're drawn.
TABLES = re.compile(r'\b(?:const|let|for) .*[\[(]"|Choice \{|_name\(.*-> str|^    \("|=> \(?"|if .*return "')
# Those that nobody reads, or that are names.
OTHER = re.compile(r'^[a-z]|[a-z][A-Z]|^[A-Z][a-z]*::|[%$<>=\[\]{}\t]|^\W*$|^[A-Z0-9_#]+$')


def texts():
    """Each text with the file and line it's in."""
    out = {}
    for path in sorted(glob.glob(os.path.join(HERE, "app", "*.blood"))):
        if path.endswith("_tests.blood"):
            continue
        name = os.path.basename(path)
        for n, line in enumerate(open(path, encoding="utf-8"), 1):
            for text in of_table(name, line):
                if not re.search(r"^\W*$|^%", text):
                    out.setdefault(plain(text.replace("$$", "$")), (name, n))
            for m in re.finditer(r"\.(?:say|fill|counted)\(" + TEXT, line):
                out.setdefault(plain(m[1]), (name, n))
            # Lines of menus.
            for m in re.finditer(r'\b(?:worded|worded_group|act_as)\(p, (?:"[a-z-]+", )?' + TEXT, line):
                out.setdefault(plain(m[1]), (name, n))
            if TABLES.search(line):
                for m in re.finditer(TEXT, line):
                    if not OTHER.search(m[1]):
                        out.setdefault(plain(m[1]), (name, n))
    out.pop("", None)
    return out


def of_table(name, line):
    """The texts in a line of the tables about settings: names, what's said about them, and what can be chosen."""
    if name in ("pages_table.blood", "skin_table.blood"):
        cells = line.strip().strip('",').split("\\t")
        if name == "skin_table.blood":
            return cells[-2:] if cells[0] == "!" else cells[2:3]
        if cells[0] == "#":
            return cells[1].split("/")[-1:] + cells[2:3]
        choices = [x.split("=", 1)[1] for x in cells[16].split(";") if "=" in x] if len(cells) > 16 and cells[0] == "combo" else []
        return [x.replace("\\\\n", "\\n") for x in cells[13:15]] + choices if len(cells) > 14 else []
    row = re.match(r'\s+\(' + ", ".join([TEXT] * 6) + r"\)", line)
    if not row or not re.match(r"flag|number|real|word|pick|text|script|colour|brush|font|title", row[3]):
        return []
    kind, _, choices = row[3].partition(" ")
    some = [re.sub(r"^\w*[:=](?=.)", "", x) for x in choices.split("|")] if kind in ("word", "pick") else []
    # On the page of the advanced ones, the first is the category, and those inside of it.
    return [row[5], row[6]] + some + (row[1].split("/") if name == "advanced.blood" else [])


def plain(s):
    return re.sub(r"\\u\{([0-9a-fA-F]+)\}", lambda m: chr(int(m[1], 16)), s).replace('\\"', '"').replace("\\n", "\n").replace("\\\\", "\\")


def bare(s):
    """How texts are compared: without keys to press, dots at the end, or capitals."""
    return re.sub(r"\s+", " ", re.sub(r"&(?=\w)|[:….]+$", "", s)).strip().lower()


def read(path):
    """What a file has, as (translation, whether it still has to be looked at). One about a number has a list of forms."""
    out = {}
    if not os.path.exists(path):
        return out
    for m in ElementTree.parse(path).getroot().iter("message"):
        t = m.find("translation")
        if m.get("numerus") == "yes" and t is not None and t.get("type") not in ("vanished", "obsolete"):
            forms = [f.text or "" for f in t.iter("numerusform")]
            if forms and all(f.strip() for f in forms):
                out.setdefault(m.findtext("source") or "", (forms, t.get("type") == "unfinished"))
            continue
        if t is None or not (t.text or "").strip() or t.get("type") in ("vanished", "obsolete"):
            continue
        out.setdefault(m.findtext("source") or "", (t.text, t.get("type") == "unfinished"))
    return out


def fitting(ours, theirs, translation):
    """Gives the C++ version's translation the capitals and the end that the text has here."""
    t = re.sub(r"\(&\w\)|&(?=\w)", "", translation)
    t = re.sub(r"\s*[:….]+$", "", t.strip())
    if ours[:1].isupper():
        t = t[:1].upper() + t[1:]
    elif theirs[:1].isupper():
        t = t[:1].lower() + t[1:]
    return t + re.search(r"[:….]*$", ours)[0]


def update(code, all_texts, whole):
    path = os.path.join(OWN, f"fooyin_{code}.ts")
    old = read(path)
    cpp = {}
    theirs_too = read(os.path.join(CPP, f"fooyin_{code}.ts"))
    for source, (t, open_) in theirs_too.items():
        if isinstance(t, str):
            cpp.setdefault(bare(source), (source, t, open_))
    done = 0
    rows = []
    for text, (name, line) in all_texts.items():
        t, open_ = old.get(text, ("", True))
        if re.search(r"%L?n", text):
            if not isinstance(t, list):
                t, open_ = theirs_too.get(text, ([], True))
            if not isinstance(t, list):
                t = []
            done += bool(t)
            if t or whole:
                place = f'<location filename="../app/{name}" line="{line}"/>\n        ' if whole else ""
                forms = "".join(f"\n            <numerusform>{escape(f)}</numerusform>" for f in t or [""])
                rows.append((name, f'    <message numerus="yes">\n        {place}<source>{escape(text)}</source>\n        <translation{" type=" + chr(34) + "unfinished" + chr(34) if open_ or not t else ""}>{forms}\n        </translation>\n    </message>\n'))
            continue
        if isinstance(t, list):
            t, open_ = "", True
        if not t and text == text.strip() and bare(text) in cpp:
            source, theirs, open_ = cpp[bare(text)]
            t = fitting(text, source, theirs)
        done += bool(t)
        if not t and not whole:
            continue
        kind = ' type="unfinished"' if open_ or not t else ""
        place = f'<location filename="../app/{name}" line="{line}"/>\n        ' if whole else ""
        rows.append((name, f'    <message>\n        {place}<source>{escape(text)}</source>\n        <translation{kind}>{escape(t)}</translation>\n    </message>\n'))
    out = f'<?xml version="1.0" encoding="utf-8"?>\n<!DOCTYPE TS>\n<TS version="2.1" language="{code}" sourcelanguage="en">\n'
    for name in sorted({r[0] for r in rows}):
        out += f"<context>\n    <name>{name[:-6]}</name>\n" + "".join(r[1] for r in rows if r[0] == name) + "</context>\n"
    if not done and not whole:
        return 0
    os.makedirs(OWN, exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(out + "</TS>\n")
    return done


def main():
    codes = sys.argv[1:]
    whole = bool(codes)
    if not codes:
        found = glob.glob(os.path.join(CPP, "fooyin_*.ts")) + glob.glob(os.path.join(OWN, "fooyin_*.ts"))
        # The player is written in British English already.
        codes = sorted({os.path.basename(p)[7:-3] for p in found} - {"en", "en_GB"})
    all_texts = texts()
    for code in codes:
        print(f"{code}: {update(code, all_texts, whole)} of {len(all_texts)}")


if __name__ == "__main__":
    main()
