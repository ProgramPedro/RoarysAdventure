#!/usr/bin/env python3
"""Turn one of the docs/*.md reports into a single print-ready HTML file.

Why this exists: the reports are written in Markdown, but the course wants a
PDF. No Markdown tool is installed on the machine we build on, and asking a
grader to install one is not reasonable, so this script does the conversion
itself using nothing but the standard library. Images are inlined as data
URIs, which means the output is ONE file that can be moved anywhere and still
render -- open it in a browser and use File > Print > Save as PDF.

Usage:
    python3 tools/md_to_print_html.py docs/final-report.md out.html

This handles the Markdown the reports actually use -- headings, bold, italic,
inline code, fenced code blocks, tables, blockquotes, bullet and task lists,
images, links and horizontal rules. It is not a general Markdown engine and
does not try to be.
"""

import base64
import html
import mimetypes
import pathlib
import re
import sys

# ---------------------------------------------------------------------------
# Inline formatting
# ---------------------------------------------------------------------------
# Order matters here. Code spans are pulled out FIRST and replaced with
# placeholders, so that a `**` living inside backticks is never mistaken for
# bold. The placeholders are put back at the very end.

def inline(text, base_dir):
    spans = []

    def stash_code(match):
        spans.append(match.group(1))
        return f"\x00{len(spans) - 1}\x00"

    text = re.sub(r"`([^`]+)`", stash_code, text)
    text = html.escape(text)

    # Images before links: the image syntax is a link with a ! in front, so a
    # link rule would happily eat half of one.
    text = re.sub(r"!\[([^\]]*)\]\(([^)]+)\)",
                  lambda m: image_tag(m.group(2), m.group(1), base_dir), text)
    text = re.sub(r"\[([^\]]+)\]\(([^)]+)\)",
                  r'<a href="\2">\1</a>', text)

    text = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"(?<![\w*])\*([^*]+)\*(?![\w*])", r"<em>\1</em>", text)
    text = re.sub(r"(?<![\w_])_([^_]+)_(?![\w_])", r"<em>\1</em>", text)

    def restore(match):
        return f"<code>{html.escape(spans[int(match.group(1))])}</code>"

    return re.sub(r"\x00(\d+)\x00", restore, text)


def image_tag(src, alt, base_dir):
    """Embed the image so the HTML stands on its own."""
    path = (base_dir / src).resolve()
    if not path.is_file():
        # Say so on the page rather than failing silently -- a missing figure
        # in a submitted report is exactly the thing you want to notice.
        return f'<span class="missing">[missing image: {html.escape(src)}]</span>'
    kind = mimetypes.guess_type(path.name)[0] or "image/png"
    data = base64.b64encode(path.read_bytes()).decode("ascii")
    return (f'<img src="data:{kind};base64,{data}" '
            f'alt="{html.escape(alt)}">')


# ---------------------------------------------------------------------------
# Block structure
# ---------------------------------------------------------------------------

def convert(md, base_dir):
    out = []
    lines = md.split("\n")
    i = 0
    # Open list/quote state. Markdown lets these run across blank lines, so we
    # cannot just close them at the end of every paragraph.
    in_list = False
    in_quote = False

    def close_list():
        nonlocal in_list
        if in_list:
            out.append("</ul>")
            in_list = False

    def close_quote():
        nonlocal in_quote
        if in_quote:
            out.append("</blockquote>")
            in_quote = False

    while i < len(lines):
        raw = lines[i]
        line = raw.strip()

        # Fenced code block: copy verbatim, no inline formatting at all.
        if line.startswith("```"):
            close_list(); close_quote()
            i += 1
            body = []
            while i < len(lines) and not lines[i].strip().startswith("```"):
                body.append(lines[i])
                i += 1
            i += 1
            out.append("<pre><code>" + html.escape("\n".join(body))
                       + "</code></pre>")
            continue

        if not line:
            close_quote()
            i += 1
            continue

        if re.fullmatch(r"-{3,}|\*{3,}|_{3,}", line):
            close_list(); close_quote()
            out.append("<hr>")
            i += 1
            continue

        heading = re.match(r"(#{1,6})\s+(.*)", line)
        if heading:
            close_list(); close_quote()
            level = len(heading.group(1))
            out.append(f"<h{level}>{inline(heading.group(2), base_dir)}"
                       f"</h{level}>")
            i += 1
            continue

        # Table: a header row, a separator row of dashes, then the body.
        if (line.startswith("|") and i + 1 < len(lines)
                and re.fullmatch(r"\|[\s:|-]+\|", lines[i + 1].strip())):
            close_list(); close_quote()
            out.append(table(lines, i, base_dir))
            while i < len(lines) and lines[i].strip().startswith("|"):
                i += 1
            continue

        if line.startswith(">"):
            close_list()
            if not in_quote:
                out.append("<blockquote>")
                in_quote = True
            out.append(f"<p>{inline(line.lstrip('> ').strip(), base_dir)}</p>")
            i += 1
            continue

        bullet = re.match(r"[-*+]\s+(.*)", line)
        if bullet:
            close_quote()
            if not in_list:
                out.append("<ul>")
                in_list = True
            item = bullet.group(1)
            # Task list items. These carry the manual-check results, so they
            # have to survive into the PDF as ticked or unticked boxes.
            task = re.match(r"\[([ xX])\]\s*(.*)", item)
            if task:
                mark = "&#9745;" if task.group(1).lower() == "x" else "&#9744;"
                out.append(f'<li class="task">{mark} '
                           f'{inline(task.group(2), base_dir)}')
            else:
                out.append(f"<li>{inline(item, base_dir)}")
            # Gather continuation lines, which are indented under the bullet.
            i += 1
            while (i < len(lines) and lines[i].strip()
                   and not re.match(r"\s*([-*+]|#|>|\||```)", lines[i])
                   and lines[i].startswith(("  ", "\t"))):
                out.append(" " + inline(lines[i].strip(), base_dir))
                i += 1
            out.append("</li>")
            continue

        # Anything else is a paragraph. Soft-wrapped lines belong to the same
        # paragraph, so keep reading until something structural turns up.
        close_quote()
        if in_list:
            # An indented block after a list item continues that item.
            if raw.startswith(("  ", "\t")):
                out.append(f"<li class='cont'>{inline(line, base_dir)}</li>")
                i += 1
                continue
            close_list()
        body = [line]
        i += 1
        while (i < len(lines) and lines[i].strip()
               and not re.match(r"\s*([-*+]\s|#|>|\||```|-{3,})", lines[i])):
            body.append(lines[i].strip())
            i += 1
        out.append(f"<p>{inline(' '.join(body), base_dir)}</p>")

    close_list(); close_quote()
    return "\n".join(out)


def table(lines, start, base_dir):
    def cells(row):
        return [c.strip() for c in row.strip().strip("|").split("|")]

    head = cells(lines[start])
    rows = []
    i = start + 2
    while i < len(lines) and lines[i].strip().startswith("|"):
        rows.append(cells(lines[i]))
        i += 1

    parts = ["<table>", "<thead><tr>"]
    parts += [f"<th>{inline(c, base_dir)}</th>" for c in head]
    parts.append("</tr></thead><tbody>")
    for row in rows:
        parts.append("<tr>")
        parts += [f"<td>{inline(c, base_dir)}</td>" for c in row]
        parts.append("</tr>")
    parts.append("</tbody></table>")
    return "".join(parts)


# Sized for US Letter with one inch margins, which is what the print dialog
# defaults to. The page-break rules keep a heading from being orphaned at the
# bottom of a page and stop figures and tables being split across two.
CSS = """
@page { size: letter; margin: 0.9in 0.85in; }
body { font: 10.5pt/1.5 "Helvetica Neue", Helvetica, Arial, sans-serif;
       color: #111; max-width: 7in; margin: 0 auto; padding: 1in 0.5in; }
h1 { font-size: 20pt; margin: 0 0 .15em; letter-spacing: -0.01em; }
h2 { font-size: 14pt; margin: 1.6em 0 .5em; padding-bottom: .25em;
     border-bottom: 1px solid #ccc; page-break-after: avoid; }
h3 { font-size: 11.5pt; margin: 1.3em 0 .4em; page-break-after: avoid; }
h2 + p, h3 + p, h2 + ul, h3 + ul { page-break-before: avoid; }
p, li { orphans: 2; widows: 2; }
ul { padding-left: 1.3em; margin: .5em 0; }
li { margin: .25em 0; }
li.task { list-style: none; margin-left: -1.1em; }
li.cont { list-style: none; margin-left: -1.1em; }
code { font: 9.5pt/1.4 "SF Mono", Menlo, Consolas, monospace;
       background: #f3f3f3; padding: .1em .3em; border-radius: 3px; }
pre { background: #f6f6f6; border: 1px solid #e0e0e0; border-radius: 4px;
      padding: .7em .9em; overflow-x: auto; page-break-inside: avoid; }
pre code { background: none; padding: 0; font-size: 8.5pt; line-height: 1.35; }
table { border-collapse: collapse; width: 100%; margin: .9em 0;
        font-size: 9pt; page-break-inside: avoid; }
th, td { border: 1px solid #ccc; padding: .4em .55em; text-align: left;
         vertical-align: top; }
th { background: #f0f0f0; font-weight: 600; }
blockquote { margin: 1em 0; padding: .6em .9em; background: #fff8e1;
             border-left: 3px solid #e6a700; page-break-inside: avoid; }
blockquote p { margin: .25em 0; }
img { max-width: 100%; height: auto; display: block; margin: 1em auto .4em;
      border: 1px solid #ccc; border-radius: 3px; page-break-inside: avoid; }
hr { border: none; border-top: 1px solid #ddd; margin: 1.8em 0; }
a { color: #0b57d0; }
.missing { color: #b00; font-weight: 600; }
@media print { body { padding: 0; } a { color: #111; text-decoration: none; } }
"""


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 1
    src = pathlib.Path(sys.argv[1]).resolve()
    dst = pathlib.Path(sys.argv[2]).resolve()
    md = src.read_text(encoding="utf-8")
    title = next((l.lstrip("# ").strip() for l in md.split("\n")
                  if l.startswith("# ")), src.stem)
    body = convert(md, src.parent)
    dst.write_text(
        "<!doctype html>\n<html lang=\"en\"><head>"
        "<meta charset=\"utf-8\">"
        f"<title>{html.escape(title)}</title>"
        f"<style>{CSS}</style></head><body>\n{body}\n</body></html>\n",
        encoding="utf-8")
    kb = dst.stat().st_size / 1024
    print(f"wrote {dst}  ({kb:.0f} KB)")
    print("Open it in a browser, then File > Print > Save as PDF.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
