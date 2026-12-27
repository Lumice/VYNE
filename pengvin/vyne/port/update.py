#!/usr/bin/env python3
"""Keeps the PengVIn port in step with VYNE. Python 3.8+, no packages, any system.

  update.py check              does port.patch still fit VYNE's source? Lists every place that does not
  update.py unpack FOLDER      writes VYNE as the port needs it to FOLDER, to edit there
  update.py pack FOLDER        makes port.patch again from the edited FOLDER
  update.py version [VERSION]  shows the port's version, or sets it in all three files

CLAUDE.md next to this folder says when to use which. The first two do what build.rs does:
if you change its rewrite() or SOURCES, change them here as well.
"""
import difflib
import hashlib
import os
import re
import sys

PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VYNE = os.path.dirname(os.path.dirname(PORT))
PATCH = os.path.join(PORT, "port", "port.patch")
SOURCES = ["samples/trainer", "sdk/include", "src/core", "src/games"]
MARK = ".vyne-port"


def read(path):
    with open(path, "rb") as f:
        return f.read()


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(text.encode("utf-8"))


def lines(text):
    return re.findall(r"[^\n]*\n|[^\n]+", text)


def rewrite(text):
    out = []
    for line in lines(text.replace("\r\n", "\n")):
        if line.startswith("#ifdef _WIN32"):
            line = "#if defined(_WIN32) || defined(VYNE_PENGVIN)" + line[len("#ifdef _WIN32"):]
        for old, new in (("__try", "VY_TRY"), ("__except", "VY_EXCEPT"),
                         ("std::fopen(", "vyFopen("), ("(*)(", "(__fastcall*)("),
                         ("std::memcmp(", "vyMemcmp("),
                         ("at[j] == 0x83 && at[j + 1] == 0x79 && at[j + 2] == 0x10", "vyIsNative(at, j)"),
                         ("p[k] == 0x83 && p[k + 1] == 0x79 && p[k + 2] == 0x10", "vyIsNative(p, k)")):
            line = line.replace(old, new)
        out.append(line)
    return "".join(out)


def sources():
    """VYNE's text files the port is built from, rewritten: {path in the repository: text}."""
    found = {}
    for top in SOURCES:
        for folder, _, names in os.walk(os.path.join(VYNE, *top.split("/"))):
            for name in names:
                path = os.path.join(folder, name)
                try:
                    text = read(path).decode("utf-8")
                except UnicodeDecodeError:
                    continue
                found[os.path.relpath(path, VYNE).replace(os.sep, "/")] = rewrite(text)
    return found


def stamp():
    """Changes when VYNE's source does: an unpacked folder made from older source would undo VYNE's changes."""
    return hashlib.sha256("".join(n + "\0" + t for n, t in sorted(sources().items())).encode("utf-8")).hexdigest()


def hunks():
    """port.patch as {file: [(line, old lines, new lines)]}."""
    files, left, current = {}, [0, 0], None
    for line in lines(read(PATCH).decode("utf-8")):
        if left == [0, 0]:
            if line.startswith("+++ b/"):
                current = files.setdefault(line[6:].rstrip(), [])
            elif line.startswith("@@ -"):
                at, old, new = re.match(r"@@ -(\d+)(?:,(\d+))? \+\d+(?:,(\d+))? @@", line).groups()
                left = [int(old or 1), int(new or 1)]
                current.append((int(at), [], []))
            continue
        if line[0] != "+":
            current[-1][1].append(line[1:])
            left[0] -= 1
        if line[0] != "-":
            current[-1][2].append(line[1:])
            left[1] -= 1
    return files


def patched(text, places):
    """text with every place applied that fits, and the places that do not fit."""
    have, out, done, moved, missed = lines(text), [], 0, 0, []
    for at, old, new in places:
        want = max(0, at - 1 + moved)
        fits = [i for i in range(done, len(have) - len(old) + 1) if have[i:i + len(old)] == old]
        if not fits:
            missed.append((at, old, new))
            continue
        i = min(fits, key=lambda i: abs(i - want))
        moved = i - (at - 1)
        out += have[done:i] + new
        done = i + len(old)
    return "".join(out + have[done:]), missed


def show(name, place):
    at, old, new = place
    print("\n%s, near line %d. The port's change was:" % (name, at))
    diff = list(difflib.unified_diff(old, new, n=99))[3:]
    sys.stdout.write("".join("    " + line for line in diff))


def shipped_warnings():
    """Data files VYNE's installer copies that the port does not have inside it."""
    cmake = read(os.path.join(VYNE, "CMakeLists.txt")).decode("utf-8")
    rust = read(os.path.join(PORT, "src", "shipped.rs")).decode("utf-8")
    wanted = {f for block in re.findall(r"install\(FILES([^)]*)\)", cmake) for f in re.findall(r"data/(\S+)", block)}
    return sorted(f for f in wanted if '"%s"' % f not in rust)


def apply_all():
    tree, failed = sources(), 0
    for name, places in hunks().items():
        if name not in tree:
            print("\n%s is gone from VYNE, but port.patch changes it." % name)
            failed += len(places)
            continue
        tree[name], missed = patched(tree[name], places)
        for place in missed:
            show(name, place)
        failed += len(missed)
    return tree, failed


def check():
    _, failed = apply_all()
    for name in shipped_warnings():
        print("\ndata/%s is installed on Windows. Add it to FILES in src/shipped.rs (not part of the patch)." % name)
        failed += 1
    print("\n%d to fix: see CLAUDE.md." % failed if failed else "port.patch fits VYNE. Now build and test.")
    return 1 if failed else 0


def unpack(folder):
    mark = os.path.join(folder, MARK)
    if os.path.isdir(folder) and os.listdir(folder) and not os.path.exists(mark):
        sys.exit("%s has other files in it: name a new folder." % folder)
    if os.path.exists(mark):
        sys.exit("%s is already unpacked: edit it and pack it, or delete it first." % folder)
    tree, failed = apply_all()
    for name, text in tree.items():
        write(os.path.join(folder, *name.split("/")), text)
    write(mark, stamp())
    print("\nWritten to %s. %s" % (folder, "Make the %d patch changes above in it, then pack it." % failed if failed else "Every change is in it."))
    return 0


def pack(folder):
    if not os.path.exists(os.path.join(folder, MARK)):
        sys.exit("%s was not made by unpack." % folder)
    if read(os.path.join(folder, MARK)).decode("utf-8") != stamp():
        sys.exit("VYNE's source changed since %s was unpacked: unpack to a new folder and edit that." % folder)
    out = []
    for name, before in sorted(sources().items(), key=lambda item: item[0].split("/")):
        path = os.path.join(folder, *name.split("/"))
        if not os.path.exists(path):
            sys.exit("%s is missing from %s." % (name, folder))
        after = read(path).decode("utf-8").replace("\r\n", "\n")
        if before == after:
            continue
        if not (before.endswith("\n") and after.endswith("\n")):
            sys.exit("%s has to end with a new line." % name)
        out += difflib.unified_diff(lines(before), lines(after), "a/" + name, "b/" + name, n=3)
    write(PATCH, "".join(out))
    print("port.patch: %d changed lines. Look at `git diff port/port.patch` before you commit it."
          % sum(line[0] in "+-" and line[:3] not in ("+++", "---") for line in out))
    return 0


def version(new=None):
    files = {
        "mod.toml": r'(?m)^(version = ")([^"]*)(")',
        "Cargo.toml": r'(?m)^(version = ")([^"]*)(")',
        "Cargo.lock": r'(name = "vyne"\r?\nversion = ")([^"]*)(")',
    }
    if new and not re.fullmatch(r"\d+\.\d+\.\d+-pengvin\.\d+", new):
        sys.exit("A version looks like 1.0.2-pengvin.1: VYNE's, then the port's own number.")
    for name, pattern in files.items():
        path = os.path.join(PORT, name)
        text = read(path).decode("utf-8")
        found = re.search(pattern, text)
        if new:
            write(path, text[:found.start(2)] + new + text[found.end(2):])
        print("%-10s %s%s" % (name, found.group(2), " -> " + new if new else ""))
    return 0


def main(args):
    commands = {"check": (check, 0, 0), "unpack": (unpack, 1, 1), "pack": (pack, 1, 1), "version": (version, 0, 1)}
    if not args or args[0] not in commands or not commands[args[0]][1] <= len(args) - 1 <= commands[args[0]][2]:
        sys.exit(__doc__)
    sys.exit(commands[args[0]][0](*args[1:]))


sys.stdout.reconfigure(errors="replace")  # Windows consoles that cannot show a character
main(sys.argv[1:])
