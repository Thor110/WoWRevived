#!/usr/bin/env python3
"""The seasonal touches' calendar (round 424): docs/CALENDAR.md, every day of the year (366, 29 February with them,
for leap years) with what it holds, read from src/core/Seasons.h's table (the one place a day is added).

  make_calendar.py [out.md]
"""
import calendar, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def days():
    text = (ROOT / 'src' / 'core' / 'Seasons.h').read_text(encoding='utf-8')
    out = {}
    for m in re.finditer(r'\{\s*(\d+),\s*(\d+),\s*"([^"]+)",\s*\{\s*\{\s*"((?:[^"\\]|\\.)*)"(?:.|\n)*?\},\s*\{\s*"((?:[^"\\]|\\.)*)"', text):
        out[(int(m.group(1)), int(m.group(2)))] = (m.group(3), m.group(4), m.group(5))
    return out


def main(argv):
    out = Path(argv[1]) if len(argv) > 1 else ROOT / 'docs' / 'CALENDAR.md'
    held = days()
    lines = ['# The seasonal touches\' calendar', '',
             'Made by tools/make_calendar.py from src/core/Seasons.h (add a day there, then run it again). Always on, with',
             'no setting (round 627; the old [Modern] "Seasonal touches" line leaves the ini). Each day is the player\'s own local date,',
             'so it comes as midnight reaches them; 29 February is listed for leap years and only comes in one.', '',
             f'{len(held)} of 366 days hold a touch so far.', '']
    for month in range(1, 13):
        lines += [f'## {calendar.month_name[month]}', '', '| Day | Touch | The Humans\' cheer | The Martians\' cheer |', '|---|---|---|---|']
        for day in range(1, calendar.monthrange(2024, month)[1] + 1):   # (2024: a leap year, so 29 February is there)
            touch, human, martian = held.get((month, day), ('', '', ''))
            note = ' (leap years)' if (month, day) == (2, 29) else ''
            lines.append(f'| {day}{note} | {touch} | {human} | {martian} |')
        lines.append('')
    out.write_text('\n'.join(lines), encoding='utf-8')
    print(f'{out}: 366 days, {len(held)} with a touch')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
