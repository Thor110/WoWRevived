#!/usr/bin/env python3
"""The manual remakes' first step (round 421, TASKLIST C0h): each page of a scanned manual (the English one, an image
PDF with no text) read by tesseract into a plan: its paragraphs, each with its box on the page (in pixels at the dpi
given), its English text and its lines, written as manuals/en/pNN.json. remake.py sets a translation of a plan over
the scan. Needs pdftoppm (poppler) and tesseract.

  ocr.py <manual.pdf> <out folder> [--dpi 300] [--pages 1-51]
"""
import csv, json, os, subprocess, sys, tempfile
from collections import defaultdict


def main(argv):
    if len(argv) < 3:
        print(__doc__); return 2
    pdf, out = argv[1], argv[2]
    dpi = int(argv[argv.index('--dpi') + 1]) if '--dpi' in argv else 300
    first, last = 1, None
    if '--pages' in argv:
        a, _, b = argv[argv.index('--pages') + 1].partition('-'); first, last = int(a), int(b or a)
    if last is None:
        info = subprocess.run(['pdfinfo', pdf], capture_output=True, text=True).stdout
        last = int(next(l.split()[-1] for l in info.splitlines() if l.startswith('Pages:')))
    os.makedirs(out, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        for n in range(first, last + 1):
            png = os.path.join(tmp, 'p')
            subprocess.run(['pdftoppm', '-r', str(dpi), '-png', '-f', str(n), '-l', str(n), '-singlefile', pdf, png], check=True)
            subprocess.run(['tesseract', png + '.png', os.path.join(tmp, 't'), '-l', 'eng', 'tsv'], capture_output=True, check=True)
            rows = list(csv.DictReader(open(os.path.join(tmp, 't.tsv'), encoding='utf-8'), delimiter='\t', quoting=csv.QUOTE_NONE))
            pars = defaultdict(list)
            for r in rows:
                if r['level'] == '5' and r['text'].strip() and float(r['conf']) > 30:
                    pars[(int(r['block_num']), int(r['par_num']))].append(r)
            blocks = []
            for key, ws in sorted(pars.items()):
                x0 = min(int(w['left']) for w in ws); y0 = min(int(w['top']) for w in ws)
                x1 = max(int(w['left']) + int(w['width']) for w in ws); y1 = max(int(w['top']) + int(w['height']) for w in ws)
                lines = defaultdict(list)
                for w in ws: lines[int(w['line_num'])].append(w['text'])
                text = ' '.join(' '.join(v) for _, v in sorted(lines.items()))
                conf = sum(float(w['conf']) for w in ws) / len(ws)
                if len(text) < 3 or conf < 60: continue           # specks, logos and pictures' edges
                blocks.append({'box': [x0, y0, x1, y1], 'lines': len(lines), 'conf': round(conf), 'en': text, 'html': ''})
            json.dump({'page': n, 'dpi': dpi, 'size': 8.8, 'face': 'Bookman', 'blocks': blocks},
                      open(os.path.join(out, 'p%02d.json' % n), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
            print('page %d: %d paragraphs' % (n, len(blocks)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
