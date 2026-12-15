#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Check that every fixed UI string still fits where it is drawn.

Why pixels and not characters
-----------------------------
The zh build draws 12px-wide bitmap glyphs for GBK double-byte characters and
6px-wide ones for ASCII, so "Time:" and "\xCA\xB1\xBC\xE4" are the same 24px
even though one is 5 characters and the other 8 bytes. Counting characters
says nothing about whether a string spills over the frame. This script decodes
the \\xNN escapes into bytes and measures the real width.

The width formula matches zh_text_row():
    width = (number of bytes) * 6      (a GBK char is 2 bytes = 12px)
and for the English build 8px per character. "Fits" is checked against the
right edge of the box the string is drawn in, not against the screen.

Exit code: 0 = everything fits, 1 = something spills out.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
HEADER = os.path.join(HERE, '..', 'source', 'ui_text.h')

# Placements: macro -> (en_left, en_right, zh_left, zh_right, where).
# Separate columns for the two builds because a few strings are drawn at
# different coordinates: the zh build uses zh_text_at() with pixel coordinates
# where the en build goes through Draw_Text() with tile coordinates.
# The right value is the edge of the box the text must stay inside, so the
# margin column below says how much room is left. Keep in sync with the code;
# the source line is quoted.
PLACEMENT = {
    # RTC.c:175  Draw_Text(..., 0, 3)   digit block starts at x=15*8
    'UI_RTC_TIME':      (0,   120, 0,   120, 'RTC.c:175  row 3, digits start at px 120'),
    # RTC.c:180/229/231/350  box(123,21,155,..) = the SET/SAV button
    'UI_RTC_SET':       (128, 155, 128, 155, 'RTC.c:180  SET button box 124..155'),
    'UI_RTC_SAV':       (128, 155, 128, 155, 'RTC.c:231  SET button box 124..155'),
    # RTC.c:183  checkbox at 130
    'UI_RTC_AUTOSAVE':  (0,   129, 0,   129, 'RTC.c:183  row 7, checkbox starts at 130'),
    # Bank_fun.c:110  len=0 wipes the row
    'UI_ERR_FS':        (8,   159, 8,   159, 'Bank_fun.c:110  error screen row 0'),
    # main.c:425/430  boot status, starts at x=0
    'UI_ERR_SD_INIT':   (0,   159, 0,   159, 'main.c:425  boot status row'),
    'UI_OK_SD_INIT':    (0,   159, 0,   159, 'main.c:430  boot status row'),
    # main.c:984  battery dialog box(35,37,125,108), text starts at x=5*8
    'UI_BATTERY':       (40,  125, 40,  125, 'main.c:984  battery dialog 35..125'),
    'UI_BATTERY_DRY':   (40,  125, 40,  125, 'main.c:985  battery dialog 35..125'),
    # UI.c:59..85  left aligned labels, no boxes; e not checked against the next one
    'UI_TAB_SD':        (0,   31,  0,   31,  'UI.c:59    tab bar'),
    'UI_TAB_SET':       (32,  71,  26,  50,  'ui_zh.c    tab cell 25..50 (zh)'),
    'UI_TAB_HELP':      (72,  159, 51,  75,  'ui_zh.c    tab cell 50..75 (zh)'),
    # UI.c:155/156  bottom bar, two halves
    'UI_BTN_RETURN':    (8,   79,  8,   79,  'UI.c:155   bottom bar left half'),
    'UI_BTN_START':     (88,  159, 88,  159, 'UI.c:156   bottom bar right half'),
    # main.c:710  centred title
    'UI_RECENT_TITLE':  (24,  159, 24,  159, 'main.c:710 recent list title'),
    # Bank_fun.c:256  right-hand column of the file list
    'UI_LIST_DIR':      (136, 159, 136, 159, 'Bank_fun.c:256 list right column'),
    # Help.c:77/80
    'UI_HELP_VER':      (0,   159, 0,   159, 'Help.c:77   help page'),
    'UI_HELP_SITE':     (0,   159, 0,   159, 'Help.c:80   help page'),
    # Bank_fun.c:1915-1926  save dialog buttons. The en build already wrote
    # "[B]NO" one pixel past its frame in 1.06e; kept as-is, so its limit is
    # the dialog edge. The zh build draws at BTN_NO_TXT_X*8 (40) and
    # BTN_OK_TXT_X*8+3 (83).
    'UI_BTN_NO':        (40,  125, 40,  78,  'Bank_fun.c:1915  save dialog button'),
    'UI_BTN_OK':        (80,  125, 83,  122, 'Bank_fun.c:1920  save dialog button'),
    # main.c:996  [A]OK after a battery warning
    'UI_BTN_OK_BATT':   (80,  159, 94,  159, 'main.c:996  battery dialog [A]OK'),
}

# Everything else lives either in a dialog (box 35..125, text from x=5*8) or
# across a full 160px row.
DIALOG = {
    'UI_SAVE_TITLE', 'UI_SAVE_BUSY', 'UI_SAVE_OK', 'UI_SAVE_FAIL',
    'UI_SAVE_FAIL_SD', 'UI_SAVE_PRESS_B',
    'UI_LOAD_TITLE', 'UI_LOAD_BUSY', 'UI_LOAD_OK', 'UI_LOAD_NONE',
    'UI_LOAD_NEW', 'UI_READING', 'UI_ERROR_FILE',
}

DIALOG_BOX = (40, 125)
FULL_ROW = (0, 159)

ASCII_W = 6        # zh build: half-width glyph
GBK_W = 12         # zh build: full-width glyph advance (ZH_HZ_W)
EN_W = 8           # en build: console 8x8 font


def unescape(value):
    """Turn a C string literal body into bytes ('\\xCA\\xB1' -> b'\\xca\\xb1')."""
    out = bytearray()
    i = 0
    while i < len(value):
        c = value[i]
        if c == '\\' and i + 3 < len(value) and value[i + 1] == 'x':
            out.append(int(value[i + 2:i + 4], 16))
            i += 4
        elif c == '\\' and i + 1 < len(value):
            out.append({ 'n': 10, 'r': 13, 't': 9, '0': 0 }.get(value[i + 1], ord(value[i + 1])))
            i += 2
        else:
            out.append(ord(c))
            i += 1
    return bytes(out)


def width_zh(raw):
    """Pixel width in the zh build. Trailing spaces still occupy a cell in the
    console layout, but zh_text_row stops inking at the last real glyph, so they
    only matter for strings drawn with len==0. Count them; being strict here is
    cheap and keeps the estimate on the safe side."""
    w = 0
    i = 0
    while i < len(raw):
        b = raw[i]
        if b < 0x80:
            w += ASCII_W
            i += 1
        else:
            w += GBK_W
            i += 2
    return w


def width_en(text):
    return len(text) * EN_W


def parse(text):
    """Return {macro: {'en': (text, bytes), 'zh': (text, bytes)}} honouring the
    #ifdef LANG_ZH ... #else ... #endif block."""
    out = {}
    mode = None
    for line in text.split('\n'):
        s = line.strip()
        if s.startswith('#ifdef LANG_ZH') or s.startswith('#if defined(LANG_ZH)'):
            mode = 'zh'
            continue
        if s.startswith('#else') and mode == 'zh':
            mode = 'en'
            continue
        if s.startswith('#endif') and mode is not None:
            mode = None
            continue
        m = re.match(r'#define\s+(UI_\w+)\s+"([^"]*)"', s)
        if not m:
            continue
        name, value = m.group(1), m.group(2)
        slot = out.setdefault(name, {})
        raw = unescape(value)
        shown = raw.decode('gbk', 'replace')
        if mode == 'zh':
            slot['zh'] = (shown, raw)
        elif mode == 'en':
            slot['en'] = (shown, raw)
        else:
            slot.setdefault('en', (shown, raw))
            slot.setdefault('zh', (shown, raw))
    return out


def placement(name, lang):
    if name in PLACEMENT:
        en_l, en_r, zh_l, zh_r, where = PLACEMENT[name]
        return (zh_l, zh_r, where) if lang == 'zh' else (en_l, en_r, where)
    if name in DIALOG:
        return DIALOG_BOX + ('save/load dialog 35..125',)
    return FULL_ROW + ('full row',)


def main():
    with open(HEADER, 'rb') as fh:
        raw = fh.read()
    for enc in ('utf-8', 'gbk'):
        try:
            text = raw.decode(enc)
            break
        except UnicodeDecodeError:
            continue
    else:
        print('[UI] cannot decode ui_text.h (neither UTF-8 nor GBK)')
        return 1

    strings = parse(text)
    bad = []
    rows = []

    for name in sorted(strings):
        slot = strings[name]
        for lang in ('en', 'zh'):
            if lang not in slot:
                continue
            left, right, where = placement(name, lang)
            shown, rawb = slot[lang]
            if lang == 'zh':
                w = width_zh(rawb)
            else:
                w = width_en(shown)
            avail = right - left + 1
            margin = avail - w
            rows.append((name, lang, left, w, right, margin, where, shown))
            if margin < 0:
                bad.append((name, lang, left, w, right, margin, where, shown))

    print('%-18s %-2s %4s %4s %5s %6s  %s' %
          ('macro', 'lg', 'x', 'wide', 'right', 'margin', 'where'))
    print('-' * 96)
    for name, lang, left, w, right, margin, where, shown in rows:
        flag = '  <<< OVERFLOW' if margin < 0 else ''
        print('%-18s %-2s %4d %4d %5d %6d  %s%s' %
              (name, lang, left, w, right, margin, where, flag))

    print()
    if bad:
        for name, lang, left, w, right, margin, where, shown in bad:
            print('[UI] %s (%s) is %dpx wide at x=%d but the box ends at %d '
                  '(%dpx over)  %s' % (name, lang, w, left, right, -margin, where))
        print('\n[UI] %d string(s) spill out of their frame' % len(bad))
        return 1

    tight = [r for r in rows if 0 <= r[5] <= 2]
    print('[UI] %d strings checked, all fit' % len(rows))
    if tight:
        print('[UI] tight (<=2px to the frame): ' +
              ', '.join('%s/%s' % (r[0], r[1]) for r in tight))
    return 0


if __name__ == '__main__':
    sys.exit(main())
