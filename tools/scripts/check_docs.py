"""check_docs.py: what the texts say about the repository still has to be there. Run it with make lint.

Looks at README.md, nonmatching/README.md, docs/ and the reasons in configs/debt_allowlist.json for

- names of functions, variables, files and make targets that no longer exist,
- links to files and headings that are missing,
- line numbers, which are wrong after the next change of the file: name the function,
- counts in docs/remaining-workarounds.md that are not those of check_debt.py.

docs/regions.html is generated and not checked.
"""

import collections
import html
import json
import os
import re
import subprocess
import sys
from pathlib import Path

import check_debt

ROOT = Path(__file__).resolve().parents[2]
WORKAROUNDS = "docs/remaining-workarounds.md"
ALLOWLIST = "configs/debt_allowlist.json"
GENERATED = {"docs/regions.html"}
# Where a name has to be for the texts to mention it.
CODE = ("src/", "include/", "configs/", "tools/", "nonmatching/", "Makefile", ".clang-format")
MAKEFILES = ("Makefile", "tools/retail.mk")

# Examples of a spelling, former names, and names of other projects.
WORDS = {
    "camelCase", "g_PascalCase", "s_PascalCase", "MODULENAME_Entry", "TypeName", "UPPER_SNAKE_CASE",
    "argN", "unk_b5c", "unk_10f0",
}  # fmt: skip
# Files that the build or a tool writes, or that somebody has to supply.
FILES = {
    "base.c", "remote.c", "env.sh", "matched.json", "candidate.json", "discovery.json", "retail_files.h",
}  # fmt: skip

FILE = re.compile(r"(?<![\w*>}])[\w/.-]*\w\.(?:c|h|inc|s|py|sh|md|txt|json|html|yaml)\b(:\d+)?")
# Two humps, an underscore, or the prefix of a variable. The names of object files in the library do not count.
NAME = re.compile(r"(?<![\w./*-])(?:[A-Za-z]\w*(?:[a-z][A-Z]|_)\w*)(?![\w*]|\.[\w.]|/)")
MAKE = re.compile(r"\bmake\b((?: +(?:-j ?\d*|[A-Z_]+=\S+|[a-z][a-z-]*))+)")
LINK = re.compile(r"\]\(([^)\s]+)\)")


def tracked():
    command = ["git", "ls-files"]
    return subprocess.run(command, capture_output=True, text=True, check=True, cwd=ROOT).stdout.split("\n")[:-1]


def anchors(name):
    """The places of a page that a link can lead to."""
    text = (ROOT / name).read_text()
    if name.endswith(".html"):
        return set(re.findall(r'\bid="([^"]+)"', text))
    heads = re.findall(r"^#+ (.*)$", text, re.M)
    return {re.sub(r"[^\w -]", "", head.strip().lower()).replace(" ", "-") for head in heads}


class Repository:
    def __init__(self):
        self.files = tracked()
        self.paths = {"/" + name for name in self.files}
        self.parts = {name.rsplit("/", 1)[-1]: [] for name in self.files}
        for name in self.files:
            self.parts[name.rsplit("/", 1)[-1]].append(set(name.split("/")))
        self.words = set(WORDS)
        for name in self.files:
            if name.startswith(CODE) and name != ALLOWLIST and not name.endswith(".md"):
                path = ROOT / name
                if path.is_file():
                    self.words.update(re.findall(r"[A-Za-z_]\w*", path.read_text(errors="replace")))
        self.targets = set()
        for name in MAKEFILES:
            for line in re.findall(r"^([a-z][a-z -]*):", (ROOT / name).read_text(), re.M):
                self.targets.update(line.split())

    def has_file(self, name):
        """The path, or its end, or a short form that leaves folders out: SAMPLER/battle/battle_draw2.s."""
        base = name.rsplit("/", 1)[-1]
        if name in ("docs/local/sources.html", "docs/local/perfect-guide.html", "docs/local/stage32.html"):
            return True  # generated locally from the checkout or the user's discs
        if base in FILES or name.startswith(("build/", "assets/", "decomp/", "psyz/")):
            return True
        if name.endswith(".inc") and base[:-4] in self.words:
            return True  # content that the build extracts, named after its variable
        folders = {part for part in name.split("/")[:-1] if part not in (".", "..")}
        return any(folders <= parts for parts in self.parts.get(base, ()))


def code_of(name, text):
    """Pairs of a line number and a piece of a text that is code."""
    if name == ALLOWLIST:
        for line, content in enumerate(text.split("\n"), 1):
            if '"reason"' in content:
                yield line, content.split(":", 1)[1]
        return
    if name.endswith(".html"):
        text = re.sub(r"<(script|style)\b.*?</\1>", lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
        for line, content in enumerate(text.split("\n"), 1):
            yield line, html.unescape(re.sub(r"<[^>]*>", " ", content))
        return
    fenced = False
    for line, content in enumerate(text.split("\n"), 1):
        if content.startswith("```"):
            fenced = not fenced
        elif fenced:
            yield line, content
        else:
            for piece in re.findall(r"`([^`]+)`", content):
                yield line, piece


def problems(name, text, repository):
    """Pairs of a line and what is wrong with it."""
    for line, piece in code_of(name, text):
        for match in FILE.finditer(piece):
            path = match[0].split(":")[0]
            if match[1]:
                yield line, f"{match[0]}: name the function in place of the line"
            if not path.startswith(("_", "/")) and not repository.has_file(path):
                yield line, f"there is no file {path}"
        for match in NAME.finditer(FILE.sub(" ", piece)):
            word = match[0]
            if word.endswith("_") or word in repository.words or re.match(r"\.OBJ\b", piece[match.end() :]):
                continue
            # Pages in HTML have prose there as well: only what is certainly a name of ours.
            if name.endswith(".html") and not re.match(r"[gs]_|(?:[A-Z][a-z0-9]+){3}", word):
                continue
            yield line, f"no source has the name {word}"
        for match in MAKE.finditer(piece if name.endswith(".md") else ""):
            for word in match[1].split():
                if re.fullmatch(r"[a-z][a-z-]*", word) and word not in repository.targets:
                    yield line, f"there is no make {word}"
    if name.endswith(".md"):
        for line, content in enumerate(text.split("\n"), 1):
            for link in LINK.findall(content):
                if "://" in link:
                    continue
                path, _, place = link.partition("#")
                target = os.path.normpath(os.path.join(os.path.dirname(name), path)) if path else name
                if "/" + target not in repository.paths:
                    yield line, f"the link {link} leads to no file"
                elif place and place not in anchors(target):
                    yield line, f"the link {link} leads to no heading"


def count_problems(text, counts):
    """The column After of the table, for the rows that name a kind of check_debt.py."""
    for line, content in enumerate(text.split("\n"), 1):
        cells = [cell.strip() for cell in content.split(" | ")]
        kinds = [kind for kind in re.findall(r"`(\w+)`", cells[0]) if kind in check_debt.KINDS]
        if content.startswith("| ") and kinds and len(cells) > 2 and int(cells[2]) != counts[kinds[0]]:
            yield line, f"{kinds[0]} is {counts[kinds[0]]}, not {cells[2]}"


def main():
    repository = Repository()
    found = []
    names = [n for n in repository.files if n.startswith("docs/") and n.endswith((".md", ".html")) and n not in GENERATED]
    for name in ["README.md", "nonmatching/README.md", *names, ALLOWLIST]:
        text = (ROOT / name).read_text()
        found += [(name, *problem) for problem in problems(name, text, repository)]
        if name == WORKAROUNDS:
            counts = collections.Counter(finding[0] for finding in check_debt.scan_all())
            found += [(name, *problem) for problem in count_problems(text, counts)]
    for name in json.loads((ROOT / ALLOWLIST).read_text()).values():
        found += [(ALLOWLIST, 1, f"there is no file {path}") for path in name if "/" + path not in repository.paths]
    for name, line, message in found:
        print(f"{name}:{line}: {message}")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
