#!/usr/bin/env python3
"""Packs the settings page for the firmware.

BTL_Macropad/web_page.h is the page as people edit it. The firmware doesn't carry it like that: it carries
BTL_Macropad/web_page_gz.h, the same page gzip-compressed and without its comments (under a third of the size), and browsers unpack it.

  python3 tools/pack_page.py           write web_page_gz.h again (run after every change to web_page.h)
  python3 tools/pack_page.py --check   fail if web_page_gz.h wasn't made from the web_page.h that's there now
"""
import gzip, hashlib, pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent / "BTL_Macropad"
src, out = root / "web_page.h", root / "web_page_gz.h"

m = re.search(r'R"BTLPAGE\((.*)\)BTLPAGE"', src.read_text(encoding="utf-8"), re.S)
if not m:
    sys.exit("web_page.h: can't find the page between R\"BTLPAGE( and )BTLPAGE\"")
# The firmware's copy leaves out what the browser doesn't need: the lines that are only a // comment, and the
# spaces at the start of lines. (So: no text in the page may depend on them. Backtick strings could, so there are none.)
if "`" in m.group(1):
    sys.exit("web_page.h: no backtick strings in the page, please: packing changes the start of their lines")
page = "\n".join(l.strip() for l in m.group(1).split("\n") if l.strip() and not l.lstrip().startswith("//")).encode("utf-8")
digest = hashlib.sha256(page).hexdigest()

if "--check" in sys.argv:
    old = out.read_text(encoding="utf-8") if out.exists() else ""
    if ("// page sha256: " + digest) not in old:
        sys.exit("web_page_gz.h is out of date: run  python3 tools/pack_page.py  and commit the result")
    print("web_page_gz.h matches web_page.h")
    sys.exit(0)

gz = gzip.compress(page, 9, mtime=0)
if gzip.decompress(gz) != page:
    sys.exit("packing went wrong: the packed page doesn't unpack to the same page")
rows = [", ".join(str(b) for b in gz[i:i + 24]) for i in range(0, len(gz), 24)]
out.write_text(
    "// BTL Macropad - the settings page, gzip-compressed. MADE BY tools/pack_page.py FROM web_page.h: don't edit.\n"
    "// Change web_page.h, then run  python3 tools/pack_page.py\n"
    "// page sha256: " + digest + "\n"
    "// page: %d bytes, packed: %d bytes\n" % (len(page), len(gz)) +
    "#pragma once\n#include <stddef.h>\n#include <stdint.h>\n"
    "static const size_t WEB_PAGE_GZ_LEN = %d;\n" % len(gz) +
    "static const uint8_t WEB_PAGE_GZ[] = {\n" + ",\n".join(rows) + "\n};\n", encoding="utf-8")
print("web_page_gz.h: %d bytes of page packed into %d" % (len(page), len(gz)))
