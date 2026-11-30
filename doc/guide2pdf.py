#!/usr/bin/env python3
"""Generate doc/Oratcl_Users_Guide_and_Reference.pdf from the Markdown guide.

Usage: doc/guide2pdf.py VERSION     (for example: doc/guide2pdf.py 5.0.2)

Needs the Python "markdown" package and Google Chrome (headless, for the PDF).
The conversion note at the top of the guide is replaced by the version line.
"""
import pathlib
import subprocess
import sys
import tempfile

import markdown

if len(sys.argv) != 2:
    sys.exit(__doc__)
version = sys.argv[1]

doc = pathlib.Path(__file__).resolve().parent
lines = (doc / "Oratcl_Users_Guide_and_Reference.md").read_text().split("\n")
start = next(i for i, line in enumerate(lines) if line.startswith(">"))
end = start
while end < len(lines) and lines[end].startswith(">"):
    end += 1
lines[start:end] = [f"*Version {version}*"]

md = markdown.Markdown(
    extensions=["fenced_code", "tables", "toc", "sane_lists"],
    extension_configs={"toc": {"toc_depth": "2-3"}},
)
body = md.convert("\n".join(lines))

css = """
@page { size: Letter; margin: 0.8in 0.8in 0.9in 0.8in; }
body { font-family: 'DejaVu Serif', Georgia, serif; font-size: 10.5pt; line-height: 1.4; }
h1 { font-size: 24pt; margin-bottom: 0; }
h2 { font-size: 17pt; border-bottom: 1px solid #888; padding-bottom: 2px;
     margin-top: 1.6em; page-break-after: avoid; }
h3 { font-size: 13pt; page-break-after: avoid; }
h4 { font-size: 11pt; page-break-after: avoid; }
pre { background: #f4f4f4; border: 1px solid #ddd; padding: 6px 8px; font-size: 8.8pt;
      white-space: pre-wrap; word-wrap: break-word; page-break-inside: avoid; }
code { font-family: 'DejaVu Sans Mono', monospace; font-size: 9pt; background: #f4f4f4; }
pre code { background: none; }
table { border-collapse: collapse; margin: 0.6em 0; font-size: 9.5pt; }
th, td { border: 1px solid #999; padding: 3px 6px; vertical-align: top; }
th { background: #eee; }
img { max-width: 100%; }
blockquote { border-left: 3px solid #bbb; margin-left: 0; padding-left: 10px; color: #444; }
"""
html = (
    "<!DOCTYPE html><html><head><meta charset='utf-8'>"
    "<title>Oratcl User's Guide and Reference</title>"
    f"<base href='{doc.as_uri()}/'><style>{css}</style></head><body>{body}</body></html>"
)

with tempfile.TemporaryDirectory() as tmp:
    page = pathlib.Path(tmp) / "guide.html"
    page.write_text(html)
    subprocess.run(
        [
            "google-chrome", "--headless", "--no-sandbox", "--disable-gpu",
            "--no-pdf-header-footer",
            f"--print-to-pdf={doc / 'Oratcl_Users_Guide_and_Reference.pdf'}",
            page.as_uri(),
        ],
        check=True,
        stderr=subprocess.DEVNULL,
    )
