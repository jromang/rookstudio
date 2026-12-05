#!/usr/bin/env python3
"""The user guide as pages of the website, one page per section, in its eight languages.

    site_guide.py [OUT]   writes OUT/content/guide/ (default: site/_gen) from docs/guide.md and its translations,
                          then OUT/assets/screenshots/ from docs/screenshots/.

The guide is one Markdown file per language, written for the program (F1) and for GitHub. On the site, each `## `
section becomes a page, at the same address in every language (/guide/quick-start/, /fr/guide/quick-start/): a
translation names its sections by their English id in a comment (`<!-- en: quick-start 92353f2c -->`). Every heading
keeps the id GitHub gives it in the whole file, written explicitly ({#id}), so that a link to `#an-anchor` becomes
a link to the page holding that anchor. Links to the repository's other files go to GitHub.

Prints the links it could not resolve and fails if there are any. Standard library only.
"""

import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOCS = ROOT / "docs"
REPO = "https://github.com/jromang/rookstudio/blob/main/"

# The guide's file suffix, and the site's language code (hugo.toml).
LANGUAGES = [("", "en"), ("fr", "fr"), ("de", "de"), ("es", "es"), ("it", "it"), ("pt_BR", "pt-br"), ("ru", "ru"),
             ("zh_CN", "zh-cn")]

HEADING = re.compile(r"^(#{1,6})\s+(.*?)\s*#*\s*$")
EN_ID = re.compile(r"^<!--\s*en:\s*(\S+)(?:\s+\S+)?\s*-->\s*$")
FENCE = re.compile(r"^\s*(```|~~~)")


def plain(text):
    """A heading's text as GitHub reads it to make its id: without the Markdown and the HTML."""
    text = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", text)  # links keep their text
    text = re.sub(r"<[^>]+>", "", text)  # tags (<kbd>)
    text = text.replace("\\<", "<").replace("\\>", ">").replace("\\", "")
    return re.sub(r"[*_`]", "", text).strip()


def github_slug(text):
    """GitHub's id of a heading (github-slugger): lower case, punctuation removed, spaces as hyphens."""
    slug = re.sub(r"[^\w\- ]", "", plain(text).lower())
    return slug.replace(" ", "-")


def read_guide(path):
    """The guide as (title, intro lines, sections); a section is a dict: id, title, lines, anchors."""
    lines = path.read_text(encoding="utf-8").splitlines()
    title, intro, sections = "", [], []
    seen = {}
    fenced = False
    for i, line in enumerate(lines):
        if FENCE.match(line):
            fenced = not fenced
        heading = None if fenced else HEADING.match(line)
        if heading and len(heading.group(1)) == 1 and not title:
            title = plain(heading.group(2))
            continue
        if heading:
            level, text = len(heading.group(1)), heading.group(2)
            base = github_slug(text)
            anchor = base if base not in seen else f"{base}-{seen[base]}"
            seen[base] = seen.get(base, 0) + 1
            if level == 2:
                en = None
                if i + 1 < len(lines) and (m := EN_ID.match(lines[i + 1])):
                    en = m.group(1)
                sections.append({"id": en or anchor, "anchor": anchor, "title": plain(text), "lines": [],
                                 "anchors": {anchor}})
                continue
            if sections:
                sections[-1]["anchors"].add(anchor)
                sections[-1]["lines"].append(f"{'#' * level} {text} {{#{anchor}}}")
                continue
        if EN_ID.match(line):
            continue
        (sections[-1]["lines"] if sections else intro).append(line)
    return title, intro, sections


def rewrite_links(text, prefix, where, problems, name):
    """The links of a page: #anchors to their page, the repository's files to GitHub, images left to the site."""

    def anchor_link(anchor):
        page = where.get(anchor)
        if page is None:
            problems.append(f"{name}: no heading for #{anchor}")
            return f"#{anchor}"
        section, is_section = page
        return f"{prefix}guide/{section}/" + ("" if is_section else f"#{anchor}")

    def replace(m):
        bang, label, target = m.group(1), m.group(2), m.group(3)
        if bang or re.match(r"[a-z]+:", target):
            return m.group(0)  # images (the site's render hook) and absolute URLs
        if target.startswith("#"):
            return f"[{label}]({anchor_link(target[1:])})"
        path, _, frag = target.partition("#")
        resolved = (DOCS / path).resolve()
        try:
            rel = resolved.relative_to(ROOT).as_posix()
        except ValueError:
            problems.append(f"{name}: a link out of the repository: {target}")
            return m.group(0)
        return f"[{label}]({REPO}{rel}{'#' + frag if frag else ''})"

    return re.sub(r"(!?)\[((?:[^\[\]]|\[[^\]]*\])*)\]\(([^)\s]+)\)", replace, text)


def front_matter(**fields):
    out = ["---"]
    for key, value in fields.items():
        if isinstance(value, str):
            value = '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'
        out.append(f"{key}: {value}")
    out.append("---")
    return "\n".join(out) + "\n\n"


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "site" / "_gen"
    guide_dir = out / "content" / "guide"
    if guide_dir.exists():
        shutil.rmtree(guide_dir)
    guide_dir.mkdir(parents=True)

    english_ids = None
    problems = []
    for suffix, lang in LANGUAGES:
        path = DOCS / (f"guide.{suffix}.md" if suffix else "guide.md")
        title, intro, sections = read_guide(path)
        ids = [s["id"] for s in sections]
        if english_ids is None:
            english_ids = ids
        elif ids != english_ids:
            missing = sorted(set(english_ids) - set(ids))
            extra = sorted(set(ids) - set(english_ids))
            problems.append(f"{path.name}: its sections differ from the English ones"
                            f" (missing {missing}, extra {extra})" if missing or extra else
                            f"{path.name}: its sections are in another order than the English ones")
        where = {}
        for s in sections:
            for a in s["anchors"]:
                where[a] = (s["id"], a == s["anchor"])
        prefix = "/" if lang == "en" else f"/{lang}/"
        ext = "md" if lang == "en" else f"{lang}.md"

        body = rewrite_links("\n".join(intro).strip(), prefix, where, problems, path.name)
        (guide_dir / f"_index.{ext}").write_text(front_matter(title=title) + body + "\n", encoding="utf-8")
        for weight, s in enumerate(sections, 1):
            body = rewrite_links("\n".join(s["lines"]).strip(), prefix, where, problems, path.name)
            (guide_dir / f"{s['id']}.{ext}").write_text(
                front_matter(title=s["title"], weight=weight, anchor=s["anchor"]) + body + "\n", encoding="utf-8")

    shots = out / "assets" / "screenshots"
    if shots.exists():
        shutil.rmtree(shots)
    shutil.copytree(DOCS / "screenshots", shots)

    for p in problems:
        print(p, file=sys.stderr)
    print(f"{len(LANGUAGES)} languages, {len(english_ids)} sections each, into {out}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
