# The manual remakes (TASKLIST C0h, C0k)

Only the English manual was ever scanned (resources/wotw-man-english-v1.pdf). The German and Spanish ones (and any
other language, later) are remade from it: each English paragraph of the scan is whited out and its translation set
in the same place, in URW Bookman (the free twin of ITC Bookman, the manual's own type). The pictures, the cover and
the page numbers stay the scan's. Each remake says in the PDF's own details that it is a remake, not a scan of a
printed manual; a real scan, if anyone has one, replaces it.

Needs: tesseract-ocr, poppler-utils (pdftoppm), PyMuPDF (`pip install pymupdf`), the URW base 35 fonts
(fonts-urw-base35).

## The steps

1. **The plan, once** (done; manuals/en): `ocr.py <manual.pdf> manuals/en` reads every page at 300 dpi and writes
   pNN.json per page: the paragraphs found, each with its box (300-dpi pixels), line count, confidence and English
   text ("en"), its "html" empty.
2. **A translation per language**: copy manuals/en to manuals/<xx> and fill each block's "html", a small fragment
   (`<b>`, `<i>`, `<br>`, `<div class='c'>` centred, `class='u'` underlined: in the manual an underline marks player
   input). Use the game's own words for its units, buildings and menus (wowdump --text TEXT-XX.ojd, both sides).
   Per block, optional: `"heading": true` (left out when the page's size is measured), `"cover": true` with empty
   html (only whited out: an English line taken into the paragraph before it), `"room"` (the box the text may take,
   if the automatic widening isn't right), `"pad"`. A block left with empty html stays the scan's. Page 1 may have
   `"badge": {"box": [...], "text": "DEUTSCH"}`, the cover's language badge.
3. **Build and look**: `remake.py <manual.pdf> manuals/<xx> <out.pdf>`. Each page is set at one size (the smallest
   any of its paragraphs needs, never under 70%), paragraphs widened to the text column and into the white space
   below them. It prints "did not fit" for any paragraph that overflows. Then `pdftoppm -r 100 -png` each page and
   look at it beside the English: no English left, nothing over a picture, nothing cut off.
4. **Ship**: the PDF named as the installer expects (wotw-man-<language>-v1.pdf) in resources, where the release
   and the launcher's Options, The manual, find it.

## For more languages

Steps 2 to 4 again for each. The translations only need to be functional; players can improve the plans (they are
plain JSON) and the PDF is made again from them. The same routine (plan, translate, check, build) is the one for the
game's text (language packs, TASKLIST C0g) and the engine's own strings (core/EngineText.h).
