#ifndef UI_TEXT_H
#define UI_TEXT_H

/* ============================================================================
   Table of fixed on-screen strings
   ----------------------------------------------------------------------------
   Every fixed string shown on screen lives here: to change a message only this
   file needs editing.

   Two hard rules (both learned the hard way):

   1) len must equal the real character count.
      When len is larger than strlen, Draw_Text(str, len, x, y) calls
      color(BLACK,WHITE,SOLID), flips BGP to a white background and pads with
      spaces. BGP is a global register, so the whole dialog turns white - it
      looks like a white progress bar. Always use UI_LEN() (sizeof based),
      never a hand-written number.

   2) A dialog is only 84px of text.
      box(35,37,125,108) spans 40px..125px and text starts at x=5 (40px), so
      there are 86px to play with - 10 ASCII characters, or 7 Chinese ones,
      because a zh glyph is 12px wide and an ASCII one 6px. Anything longer
      draws outside the frame. tools/check_ui_text.py measures this in pixels
      at build time and fails the build.

   The zh strings are written as GBK bytes ("\xCA\xB1\xBC\xE4" = 时间) because
   the on-screen font is indexed by GBK while this file is UTF-8. The readable
   form lives in the comment next to it.

   Usage:
       Draw_Text(UI_SAVE_OK, UI_LEN(UI_SAVE_OK), 5, 10);
       Draw_Text(UI_LOAD_NEW, 0, 5, 11);         len=0 pads to 17 cells
   ========================================================================== */

#include <gb/gb.h>

/* Length of a literal; the argument must be a string literal or a UI_* macro */
#define UI_LEN(s)               ((UINT8)(sizeof(s) - 1))

/* ---------- save dialog (Bank_fun.c Show_SAVE_info) ----------
   The zh strings on row 10 are all four characters wide (64px) on purpose:
   Saving -> SAVE OK / SAVE FAIL are drawn one after the other in the same row,
   and zh_text_row cannot pad with trailing spaces the way the English build
   does (it drops them when measuring, or " SET " would grey the area past the
   button). Equal widths mean the later message simply covers the earlier one.
   In "请按B键" the B is written \x42: a bare B after \xB4 would be read as a
   third hex digit. */
#ifdef LANG_ZH
#define UI_SAVE_TITLE           "\xB1\xB8\xB7\xDD\xB4\xE6\xB5\xB5"	/* 备份存档 */
#define UI_SAVE_BUSY            "\xD5\xFD\xD4\xDA\xB4\xE6\xB5\xB5"	/* 正在存档 */
#define UI_SAVE_OK              "\xB4\xE6\xB5\xB5\xCD\xEA\xB3\xC9"	/* 存档完成 */
#define UI_SAVE_FAIL            "\xB4\xE6\xB5\xB5\xCA\xA7\xB0\xDC"	/* 存档失败 */
#define UI_SAVE_FAIL_SD         "SD\xBF\xA8\xB4\xED\xCE\xF3"		/* SD卡错误 */
#define UI_SAVE_PRESS_B         "\xC7\xEB\xB0\xB4\x42\xBC\xFC"		/* 请按B键 */
#else
#define UI_SAVE_TITLE           "BACKUPSAVE"
#define UI_SAVE_BUSY            "Saving..."
#define UI_SAVE_OK              "SAVE OK! "
#define UI_SAVE_FAIL            "SAVE FAIL!"
#define UI_SAVE_FAIL_SD         "SD ERROR"
#define UI_SAVE_PRESS_B         "press B"
#endif
#define UI_BTN_NO               "[B]NO"
#define UI_BTN_OK               "[A]OK"



/* ---------- file list (Bank_fun.c Show_filename / Refresh_filename) ---------- */
#define UI_LIST_DIR             "DIR"



/* ---------- tab bar (UI.c) ---------- */
#define UI_TAB_SD               " SD "

#ifdef LANG_ZH
#define UI_TAB_SET              "\xC9\xE8\xD6\xC3"
#define UI_TAB_HELP             "\xB0\xEF\xD6\xFA"
#else
#define UI_TAB_SET              " SET "
#define UI_TAB_HELP             " HELP "
#endif

/* A whole row of 20 spaces: rewrites one tile row as blank, used to wipe
   graphics that should not be there (palette independent) */
#define UI_BLANK_LINE           "                    "
#define UI_ERROR_FILE           "Error file"
#define UI_BTN_RETURN           "[B]return"
#define UI_BTN_START            "[A]start"

/* ---------- help page (Help.c) ---------- */
#define UI_HELP_VER             "ver:"
#define UI_HELP_SITE            "www.ezflash.cn"

/* Kernel version. The first 3 characters are placeholders: Help.c replaces
   s[2]/s[3] with the FPGA version ("FWx" -> "FW15" style), so only the last
   8 characters change. The total length must stay 11.
   The final letter marks the build: e = English, c = Chinese. */
#ifdef LANG_ZH
#define UI_READING              "\xB6\xC1\xC8\xA1..."
#define UI_HELP_FWVER           "FWx  K1.06c"

/* ---------- time settings (RTC.c) ---------- */
#define UI_RTC_TIME             "\xCA\xB1\xBC\xE4"
#define UI_RTC_SET              "\xC9\xE8\xD6\xC3"
#define UI_RTC_SAV              "\xB1\xA3\xB4\xE6"
#define UI_RTC_AUTOSAVE         "\xD7\xD4\xB6\xAF\xB4\xE6\xB5\xB5\x3A"
/* ---------- boot self-test (main.c) ---------- */
#define UI_ERR_FS               "\xCE\xC4\xBC\xFE\xCF\xB5\xCD\xB3\xB4\xED\xCE\xF3"
#define UI_ERR_SD_INIT          "SD\xBF\xA8\xB3\xF5\xCA\xBC\xBB\xAF\xB4\xED\xCE\xF3"
#define UI_OK_SD_INIT           "SD\xBF\xA8\xB3\xF5\xCA\xBC\xBB\xAF\xD5\xFD\xC8\xB7"
#define UI_BATTERY              "\xB5\xE7\xB3\xD8"
#define UI_BATTERY_DRY          "\xBA\xC4\xBE\xA1"

/* ---------- recently played (main.c + Bank_fun.c Show_recent_list) ---------- */
#define UI_RECENT_TITLE         "\xD7\xEE\xBD\xFC\xC1\xD0\xB1\xED"
/* boot prompt while Recently_Commit repairs/appends the log; fits the 35..125 box */
#define UI_RECENT_BUSY          "\xB4\xA6\xC0\xED\xD7\xEE\xBD\xFC\xC1\xD0\xB1\xED"

/* ---------- load dialog (Bank_fun.c Show_LOAD_info) ---------- */
#define UI_LOAD_TITLE           "\xBC\xD3\xD4\xD8\xB4\xE6\xB5\xB5"
#define UI_LOAD_BUSY            "\xBC\xD3\xD4\xD8\xD3\xCE\xCF\xB7"
#define UI_LOAD_OK              "\xBC\xD3\xD4\xD8\xCD\xEA\xB3\xC9"
#define UI_LOAD_NONE            "\xC3\xBB\xD3\xD0\xB4\xE6\xB5\xB5"
#define UI_LOAD_NEW             "\xB4\xB4\xBD\xA8"
//--------------------------------------------------------------------
#else
#define UI_READING              "Reading..."
#define UI_HELP_FWVER           "FWx  K1.06e"

/* ---------- time settings (RTC.c) ---------- */
#define UI_RTC_TIME             "TIME:"
#define UI_RTC_SET              "SET"
#define UI_RTC_SAV              "SAV"
#define UI_RTC_AUTOSAVE         "AUTO SAVE:"
/* ---------- boot self-test (main.c) ---------- */
#define UI_ERR_FS               "File system error!"
#define UI_ERR_SD_INIT          "Micro SD init error"
#define UI_OK_SD_INIT           "Micro SD initial OK!"
#define UI_BATTERY              "BATTERY"
#define UI_BATTERY_DRY          "DRY!!!"

/* ---------- recently played (main.c + Bank_fun.c Show_recent_list) ---------- */
#define UI_RECENT_TITLE         "Recently play"
/* boot prompt while Recently_Commit repairs/appends the log; fits the 35..125 box */
#define UI_RECENT_BUSY          "Recent..."

/* ---------- load dialog (Bank_fun.c Show_LOAD_info) ---------- */
#define UI_LOAD_TITLE           "LOAD SAVE"
#define UI_LOAD_BUSY            "Loading..."
#define UI_LOAD_OK              "LOAD OK!  "
#define UI_LOAD_NONE            "NO sav fil"
#define UI_LOAD_NEW             "Make new"
#endif





/* ============================================================================
   Width check
   ----------------------------------------------------------------------------
   Not a compile-time assertion: SDCC emits sizeof("literal") into every module
   including this header (~290 extra bytes in each of 3 banks).

   A build script checks it instead: python tools/check_ui_text.py (run by
   build.bat and makefile; a missing python only warns and the build goes on).

   It decodes the \xNN escapes, measures the real pixel width (12px per GBK
   character, 6px per ASCII one) and compares that against the box each string
   is drawn in. It exits non-zero when a string spills out, so a too-long
   Chinese label stops the build instead of showing up cut off on hardware.
   ========================================================================== */

#endif /* UI_TEXT_H */
