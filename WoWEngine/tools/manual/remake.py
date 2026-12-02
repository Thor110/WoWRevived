#!/usr/bin/env python3
"""The manual remakes' second step (round 421, TASKLIST C0h): a scanned manual with each translated page's text set
over the scan. For each page with a plan in the language's folder (manuals/de/pNN.json, made from ocr.py's English
plan with each paragraph's "html" filled in), the English paragraph is covered in white and the translation set in its
place in URW Bookman (the free twin of ITC Bookman, the manual's own type: bold, italic, underline from the html),
shrunk a little only where a translation runs longer; the pictures, page numbers and any page with no plan stay the
scan's own. Needs PyMuPDF and the URW base 35 fonts (fonts-urw-base35).

  remake.py <manual.pdf> <plans folder> <out.pdf>
"""
import glob, io, json, os, sys
import pymupdf

FONTS = '/usr/share/fonts/opentype/urw-base35/'
FACES = {
    'Bookman': ('URWBookman-Light.otf', 'URWBookman-Demi.otf', 'URWBookman-LightItalic.otf', 'URWBookman-DemiItalic.otf'),
    'C059': ('C059-Roman.otf', 'C059-Bold.otf', 'C059-Italic.otf', 'C059-BdIta.otf'),
}


def css_for(face, size):
    r, b, i, bi = FACES.get(face, FACES['Bookman'])
    return ("@font-face {font-family: m; src: url(%s);} @font-face {font-family: m; src: url(%s); font-weight: bold;} "
            "@font-face {font-family: m; src: url(%s); font-style: italic;} "
            "@font-face {font-family: m; src: url(%s); font-weight: bold; font-style: italic;} "
            "* { font-family: m; font-size: %.1fpt; line-height: 1.12; color: #111; margin: 0; } "
            ".c { text-align: center; } .u { text-decoration: underline; }") % (r, b, i, bi, size)


def erase_light_text(page, rect, threshold):
    """Text printed light on a dark picture (the contents page) taken out of it: the region's pixels lighter than
    the threshold (and a little round them) filled from the picture around them (a blur of what's left, divided by a
    blur of where it was left, so only the picture's own colours spread in), and the region put back as an image."""
    from PIL import Image, ImageFilter, ImageChops
    import numpy as np
    pix = page.get_pixmap(clip=rect, dpi=200)
    img = Image.frombytes('RGB', (pix.width, pix.height), pix.samples)
    lum = img.convert('L')
    mask = lum.point(lambda v: 255 if v > threshold else 0).filter(ImageFilter.MaxFilter(7))
    keep = np.asarray(ImageChops.invert(mask), dtype=np.float32) / 255.0
    a = np.asarray(img, dtype=np.float32)
    out = a.copy()
    for radius in (6, 14, 30):
        num = np.stack([np.asarray(Image.fromarray((a[..., c] * keep).astype(np.uint8)).filter(ImageFilter.GaussianBlur(radius)), dtype=np.float32) for c in range(3)], -1)
        den = np.asarray(Image.fromarray((keep * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(radius)), dtype=np.float32)[..., None] / 255.0
        fill = num / np.maximum(den, 1e-3)
        hole = (keep < 0.5)[..., None] & (den > 0.05)
        out = np.where(hole, fill, out)
        a = np.where(hole, fill, a); keep = np.where(hole[..., 0], 1.0, keep)
    buf = io.BytesIO()
    Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)).save(buf, 'PNG')
    page.insert_image(rect, stream=buf.getvalue(), overlay=True)


def main(argv):
    if len(argv) < 4:
        print(__doc__); return 2
    doc = pymupdf.open(argv[1])
    arch = pymupdf.Archive(FONTS)
    done = 0
    for path in sorted(glob.glob(os.path.join(argv[2], 'p*.json'))):
        plan = json.load(open(path, encoding='utf-8'))
        # a block with html is set; one with "cover": true and no html is only whited out (an English line the
        # translation took into the paragraph before it); the rest stay the scan's own
        covers = [b for b in plan['blocks'] if b.get('cover') and not b.get('html')]
        blocks = [b for b in plan['blocks'] if b.get('html')]
        page = doc[plan['page'] - 1]
        k = 72.0 / plan['dpi']
        if 'badge' in plan:
            # the cover's language badge (white capitals on black, in a condensed sans): its word painted over and
            # the language's own set in its place
            x0, y0, x1, y1 = plan['badge']['box']
            r = pymupdf.Rect(x0 * k, y0 * k, x1 * k, y1 * k)
            page.draw_rect(r, color=None, fill=plan['badge'].get('fill', (0.11, 0.07, 0.07)), overlay=True)
            page.insert_htmlbox(r, "<div class='c'><b>%s</b></div>" % plan['badge']['text'], archive=arch,
                css="@font-face {font-family: n; src: url(NimbusSansNarrow-Bold.otf); font-weight: bold;} "
                    "* { font-family: n; font-size: %.1fpt; color: #fff; margin: 0; } .c { text-align: center; }" % (r.height * 0.95))
        if 'erase' in plan:
            # (the contents page) light text over a dark picture: taken out of the picture rather than whited out,
            # and the page's blocks set in the plan's "ink" without a white cover
            x0, y0, x1, y1 = plan['erase']['box']
            erase_light_text(page, pymupdf.Rect(x0 * k, y0 * k, x1 * k, y1 * k), plan['erase'].get('threshold', 120))
        if not blocks and not covers: continue
        for blk in covers:
            x0, y0, x1, y1 = blk['box']
            pad = blk.get('pad', [2, 3, 6, 4])
            page.draw_rect(pymupdf.Rect(x0 * k - pad[0], y0 * k - pad[1], x1 * k + pad[2], y1 * k + pad[3]), color=None, fill=(1, 1, 1), overlay=True)
        css = css_for(plan.get('face', 'Bookman'), plan.get('size', 8.8))
        ink = plan.get('ink')
        # one size for the whole page: each paragraph tried on a blank page of the same size, and the smallest
        # scale any of them needs used for all, so a longer translation doesn't leave its paragraph smaller than
        # its neighbours (headings, set alone on their lines, are left out of the measuring)
        def rect_of(blk):
            x0, y0, x1, y1 = blk.get('room', blk['box'])
            pad = blk.get('pad', [2, 3, 6, 4])
            return pymupdf.Rect(x0 * k - pad[0], y0 * k - pad[1], x1 * k + pad[2], y1 * k + pad[3])
        # the room a translation may take: a paragraph that ends a little short of the page's text column (its
        # widest line) widened to it, and each paragraph allowed down into the white space before whatever is below
        # it (up to a line's height); paragraphs much narrower than the column (beside a picture) keep their width
        right = max(b['box'][2] for b in plan['blocks'])
        line = plan.get('size', 8.8) * 1.12 / k
        for blk in blocks:
            if 'room' in blk: continue
            x0, y0, x1, y1 = blk['box']
            if x1 < right and x1 > right - 0.15 * (right - x0): x1 = right
            below = [b['box'][1] for b in plan['blocks'] if b['box'][1] > y1 - 2 and b['box'][0] < x1 and b['box'][2] > x0]
            y1 = min([y1 + line] + [t - 0.9 * line for t in below]) if below else y1 + line
            blk['room'] = [x0, y0, x1, max(y1, blk['box'][3])]
        scratch = pymupdf.open()
        sp = scratch.new_page(width=page.rect.width, height=page.rect.height)
        scale = 1.0
        for blk in blocks:
            if blk.get('heading'): continue
            _, used = sp.insert_htmlbox(rect_of(blk), blk['html'], css=css, archive=arch, scale_low=0)
            scale = min(scale, used)
        scale = max(scale, 0.7)
        css = css_for(plan.get('face', 'Bookman'), plan.get('size', 8.8) * scale)
        if ink: css += ' * { color: %s; } .r { text-align: right; }' % ink
        for blk in blocks:
            rect = rect_of(blk)
            if 'erase' not in plan: page.draw_rect(rect, color=None, fill=(1, 1, 1), overlay=True)
            spare, _ = page.insert_htmlbox(rect, blk['html'], css=css, archive=arch, scale_low=0.85)
            if spare < 0: print('page %d: did not fit: %s' % (plan['page'], blk['html'][:70]))
        done += 1
    # said in the file itself: a remake, not a scan of a printed manual
    meta = doc.metadata
    meta['title'] = "Jeff Wayne's 'The War Of The Worlds' - manual"
    meta['subject'] = 'Remade by WoWRevived from the English manual: its text translated and set over the scan (not a scan of a printed manual)'
    meta['creator'] = 'WoWEngine tools/manual/remake.py'
    doc.set_metadata(meta)
    # (each paragraph set embeds its fonts again: subset them, and identical subsets are kept once)
    doc.subset_fonts()
    doc.save(argv[3], garbage=4, deflate=True)
    print('%d pages remade into %s' % (done, argv[3]))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
