// font layout: 12 rows x 8 bits, 6 pixels wide per row (6 bits used)
#include <gb/gb.h>
#include <gb/drawing.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <stdlib.h>
#include "main.h"

#ifdef LANG_ZH
#include "ui_zh.h"
#include "zh_bg.h"		/* tracks the color() background (zh_text_row uses it to fill a row) */
#else
/* Fast rectangle fill (fill_fast.c, bank 1): writes both VRAM bit planes
   per tile, replacing large box(...,M_FILL) fills (23,000 .plot calls). */
void fill_fast_rect(UINT8 x0, UINT8 y0, UINT8 x1, UINT8 y1, UINT8 bg) __banked;
/* Same, but draws a framed box: interior in bg, 1px border in fg. This is what
   box(...,M_FILL) does, minus its per-pixel .plot path. */
void fill_box(UINT8 x1, UINT8 y1, UINT8 x2, UINT8 y2, UINT8 fg, UINT8 bg) __banked;
/* Same dialog, drawn with the LCD off: the box crosses LYC=72, and a delayed
   tile-set swap rendered the previous screen's white text inside the dialog. */
void fill_box_safe(UINT8 x1, UINT8 y1, UINT8 x2, UINT8 y2, UINT8 fg, UINT8 bg) __banked;
/* Full-screen clear with the LCD off, so no tile write can be lost to mode 3
   between page switches. Used by DrawGB pages 0 and 4. */
void fill_clear_screen(void) __banked;
#endif

#define UI_BANK
#include "banks.h"


void DrawGB(UINT8 page)__banked
{
#ifdef LANG_ZH
	/* zh build: all text uses 12px APA (Draw_Text single entry), console is gone,
	      so mode(M_TEXT_OUT)+cls is gone as well - that pair belongs to console:
	     - mode(M_TEXT_OUT) removes the graphics LCD ISR and reloads the 96-char font
	     - the first drawing primitive afterwards (tabbar or the caller's box) then
	       triggers .gmode and rebuilds the whole canvas
	   i.e. two wasted passes per page switch, plus a flash. Now one white fill:
	     - when .mode != 1 the box triggers .gmode (clear canvas + install LCD ISR)
	     - otherwise it is a plain white fill: fast, no flash
	   The white fill also clears zh_box_track's record, so each page starts clean. */
	/* page 3 is the English "clean all": it clears the list area only, keeping the
	   tab bar. In zh, page 0 already cleared everything, so clearing again would
	   wipe the fresh SD/SET/HELP tabs (seen on hardware). Return early. */
	if (page == 3U) return;

	/* The screen clear uses the fast fill (both bit planes per tile); box(M_FILL)
	   is per-pixel .plot: 23,000 calls, about 0.8s per page switch on hardware.
	   Here it is 5,760 byte writes, 20-30ms, and it clears the grey-bg record too. */
	zh_fill_white_rows(0U, 143U);
	color(BLACK, WHITE, SOLID);

	/* All three pages draw the tab bar with zh_tabbar() in 12px (active white,
	   others dark grey). The SD page calls it from list_zh.c (which adds the index). */
	if (page == 1U || page == 2U)
		zh_tabbar(page);
#else
	color(BLACK,WHITE,SOLID);

	/* The two separator rows used line(), i.e. the library's ApplyPixel: a STAT
	   spin followed by a read-modify-write with interrupts enabled. A read in
	   mode 3 returns 0xFF, so an interrupt landing between the spin and the write
	   paints eight solid pixels (docs/drawing-timing.md, "Why stock streaks").
	   A full-width 1px row is just a byte fill: protected, and two byte pairs per
	   tile instead of eight plot_point calls.
	   They are drawn per page, after the clear: page 0 lets its fill run over the
	   whole screen, and drawing the rows afterwards is what puts the bar back. */
	if(page==0)
	{
		/* Whole screen in one pass. Callers used to do DrawGB(0); DrawGB(3);
		   two passes that still left a frame in which the old screen showed
		   through - the moment the Reading dialog's leftovers were visible. */
		fill_clear_screen();
		fill_fast_rect(0U, 9U, 159U, 9U, 3U);
		fill_fast_rect(0U, 8U, 159U, 8U, 3U);

		color(BLACK,DKGREY,SOLID);
		Draw_Text(UI_TAB_SD, UI_LEN(UI_TAB_SD), 0, 0);

		color(BLACK,WHITE,SOLID);
		Draw_Text(UI_TAB_SET, UI_LEN(UI_TAB_SET), 4, 0);
		Draw_Text(UI_TAB_HELP, UI_LEN(UI_TAB_HELP), 9, 0);
	}
	else if(page==1)
	{
		/* Full clear: the old y>=15-only clear left y=10..14 untouched, and a
		   delayed/missed tile there showed up as a blue dot after a page switch. */
		fill_clear_screen();
		fill_fast_rect(0U, 9U, 159U, 9U, 3U);
		fill_fast_rect(0U, 8U, 159U, 8U, 3U);

		color(BLACK,DKGREY,SOLID);
		Draw_Text(UI_TAB_SET, UI_LEN(UI_TAB_SET), 4, 0);

		color(BLACK,WHITE,SOLID);
		Draw_Text(UI_TAB_SD, UI_LEN(UI_TAB_SD), 0, 0);
		Draw_Text(UI_TAB_HELP, UI_LEN(UI_TAB_HELP), 9, 0);
	}
	else if(page==2)
	{
		fill_clear_screen();
		fill_fast_rect(0U, 9U, 159U, 9U, 3U);
		fill_fast_rect(0U, 8U, 159U, 8U, 3U);

		color(BLACK,DKGREY,SOLID);
		Draw_Text(UI_TAB_HELP, UI_LEN(UI_TAB_HELP), 9, 0);

		color(BLACK,WHITE,SOLID);
		Draw_Text(UI_TAB_SD, UI_LEN(UI_TAB_SD), 0, 0);
		Draw_Text(UI_TAB_SET, UI_LEN(UI_TAB_SET), 4, 0);
	}
	else if(page==3)
	{
		fill_fast_rect(0U, 15U, 159U, 143U, 0U);
		fill_fast_rect(0U, 9U, 159U, 9U, 3U);
		fill_fast_rect(0U, 8U, 159U, 8U, 3U);
		color(BLACK,WHITE,SOLID);
	}
	else if(page==4)
	{	/* Clear the whole screen including the tab bar (used by the recent list). */
		fill_clear_screen();
		color(BLACK,WHITE,SOLID);
		fill_fast_rect(0U, 9U, 159U, 9U, 3U);
		fill_fast_rect(0U, 8U, 159U, 8U, 3U);
	}
#endif /* !LANG_ZH */
}


//---------------------------------------------------------------------------------
void Show_reading(void)__banked
{
	/* zh keeps box(M_FILL): its fill records the rectangle in zh_box_track, which
	   zh_text_row needs to paint the right background. The en build uses fill_box
	   instead - the library fill is one .plot per pixel with no interrupt
	   protection, the streak source described in docs/drawing-timing.md. */
	color(BLACK,DKGREY,SOLID);
#ifdef LANG_ZH
	box(35,37,125,108,M_FILL);	/* zh: box() is tracked, zh_text_row reads the rect */
#else
	/* en: box(M_FILL) is 6,500 unprotected .plot calls; a byte fill plus four
	   1px edges paints the same pixels without the read-modify-write race. */
	fill_box_safe(35U, 37U, 125U, 108U, 3U, 2U);
	color(BLACK,DKGREY,SOLID);	/* fill_fast_rect's edge pass leaves BLACK/WHITE:
	                                   keep the state box(M_FILL) used to leave behind */
#endif
	

	Draw_Text(UI_READING, UI_LEN(UI_READING), 5, 8);	
}
//---------------------------------------------------------------------------------
void Show_loading(void)__banked
{
	/* zh keeps box(M_FILL): its fill records the rectangle in zh_box_track, which
	   zh_text_row needs to paint the right background. The en build uses fill_box
	   instead - the library fill is one .plot per pixel with no interrupt
	   protection, the streak source described in docs/drawing-timing.md. */
	color(BLACK,DKGREY,SOLID);
#ifdef LANG_ZH
	box(35,37,125,108,M_FILL);	/* zh: box() is tracked, zh_text_row reads the rect */
#else
	/* en: box(M_FILL) is 6,500 unprotected .plot calls; a byte fill plus four
	   1px edges paints the same pixels without the read-modify-write race. */
	fill_box_safe(35U, 37U, 125U, 108U, 3U, 2U);
	color(BLACK,DKGREY,SOLID);	/* fill_fast_rect's edge pass leaves BLACK/WHITE:
	                                   keep the state box(M_FILL) used to leave behind */
#endif
	Draw_Text(UI_LOAD_BUSY, UI_LEN(UI_LOAD_BUSY), 5, 8);	
}
//---------------------------------------------------------------------------------
/* Boot-time Recently_Commit() can rewrite/append the recent-play log. Show the
   same dialog shape as Reading/Loading so the screen is not blank while the
   card is busy. */
void Show_recent_busy(void)__banked
{
	color(BLACK,DKGREY,SOLID);
#ifdef LANG_ZH
	box(35,37,125,108,M_FILL);
#else
	fill_box_safe(35U, 37U, 125U, 108U, 3U, 2U);
	color(BLACK,DKGREY,SOLID);
#endif
	Draw_Text(UI_RECENT_BUSY, UI_LEN(UI_RECENT_BUSY), 5, 8);
}
//---------------------------------------------------------------------------------
void Show_Error_file(void)__banked
{
	/* zh keeps box(M_FILL): its fill records the rectangle in zh_box_track, which
	   zh_text_row needs to paint the right background. The en build uses fill_box
	   instead - the library fill is one .plot per pixel with no interrupt
	   protection, the streak source described in docs/drawing-timing.md. */
	color(BLACK,DKGREY,SOLID);
#ifdef LANG_ZH
	box(35,37,125,108,M_FILL);	/* zh: box() is tracked, zh_text_row reads the rect */
#else
	/* en: box(M_FILL) is 6,500 unprotected .plot calls; a byte fill plus four
	   1px edges paints the same pixels without the read-modify-write race. */
	fill_box_safe(35U, 37U, 125U, 108U, 3U, 2U);
	color(BLACK,DKGREY,SOLID);	/* fill_fast_rect's edge pass leaves BLACK/WHITE:
	                                   keep the state box(M_FILL) used to leave behind */
#endif
	Draw_Text(UI_ERROR_FILE, UI_LEN(UI_ERROR_FILE), 5, 8);	
}
//---------------------------------------------------------------------------------
#ifndef LANG_ZH	/* zh draws its own bottom bar in list_zh.c */
void Show_gamelist_BG(void)__banked
{
	color(BLACK,WHITE,SOLID);

	/* box(...,M_FILL) also strokes a border in the foreground colour (black), so the
	   top edge of this white area is box's y1 line (currently 128); the sides at
	   x=0/159 and the bottom at y=143 sit on the screen edge.
	   To erase it, draw UI_BLANK_LINE on row 15:
	       Draw_Text((UINT8*)UI_BLANK_LINE, 20, 0, 15);
	   Note that a "white line" does not work: color() changes the global BGP while
	   the pixels stay inked and turn black again when the palette is restored. */

	fill_fast_rect(0U, 130U, 159U, 130U, 3U);
	fill_fast_rect(0U, 131U, 159U, 131U, 3U);
	//color(BLACK,WHITE,SOLID);
	Draw_Text(UI_BTN_RETURN, UI_LEN(UI_BTN_RETURN), 1, 17);
	Draw_Text(UI_BTN_START, UI_LEN(UI_BTN_START), 11, 17);						
}
#endif	/* !LANG_ZH */