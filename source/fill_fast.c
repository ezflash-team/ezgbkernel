/* ============================================================================
   fill_fast.c  -  fast rectangle fill (**English build only**, bank 1)
   ----------------------------------------------------------------------------
   Why en only: the zh build handles fills in ui_zh.c / ui_zh_fast.s, which already
   have byte-level writes plus the whole 12px glyph fast path.

   The library's box(...,M_FILL) draws four border lines plus one .line per row,
   each pixel going through .plot: mode dispatch, y_table lookup, bit lookup and a
   read-modify-write of both planes. A 160x144 clear is 23,000 calls (about 0.7s
   on hardware), the most visible stall in the English build.

   This module writes both plane bytes per tile directly:
            byte address = 0x8100 + (y/8)*0x140 + (y%8)*2 + tile*16
            plane0 at that byte, plane1 at +1, tiles 16 bytes apart
   (identical to GBDK's drawing.s y_table / .plot, checked against the shipped ROM)

   The 8-pixel-aligned middle is written a byte at a time; edges shorter than 8
   pixels use plot_point so the colour index is exact (**no VRAM read-modify-write**
   - the zh build tried masked RMW and got stripes on hardware).

   Each write waits for STAT to leave mode 2/3 (like the library's WAIT_STAT), with
   interrupts disabled across the wait+write pair: the library only checks the mode,
   so an ISR in between pushed the write into mode 3 and the byte was dropped
   (a missing pixel row in the middle of a clear).
   The wait runs with interrupts on and the mode is re-checked under DI, so the
   interrupt-off window stays ~10 cycles instead of a whole STAT wait (GBDK's APA
   mode needs the LYC=72 STAT interrupt to swap tile sets).

   bg: 0 = white, 1 = light grey, 2 = dark grey, 3 = black.
   ========================================================================== */

#include <gb/gb.h>
#include <gb/drawing.h>

#pragma bank 1

#define FILL_STAT	(*(volatile UINT8 *)0xFF41)

/* plot_point() with the same protection as the byte path below. The library
   routine spins on STAT and then does a read-modify-write with interrupts
   enabled; in mode 3 that read returns 0xFF and the OR writes eight solid
   pixels - the one-tile streak described in the upstream docs
   (docs/drawing-timing.md). Here the spin runs with interrupts on and only the
   ~20-cycle access is critical, so the LYC=72 tile swap is not delayed.
   plot_point's own STAT check then passes immediately, which is what makes the
   pair atomic. */
static void ff_plot(UINT8 x, UINT8 y)
{
	for (;;)
	{
		while (FILL_STAT & 0x02U) ;		/* mode 2/3: wait for HBlank/VBlank */
		disable_interrupts();
		if ((FILL_STAT & 0x02U) == 0U)
		{
			plot_point(x, y);
			enable_interrupts();
			return;
		}
		enable_interrupts();			/* mode changed in the gap: wait again */
	}
}

void fill_fast_rect(UINT8 x0, UINT8 y0, UINT8 x1, UINT8 y1, UINT8 bg) __banked
{
	UINT8  p0, p1;
	UINT8  a, b, y, t, x, n;
	UINT8 *q;
	UINT16 base;

	if (x0 > x1 || y0 > y1) return;

	bg &= 0x03U;
	switch (bg)
	{
		case 0U:  p0 = 0x00U; p1 = 0x00U; break;	/* white */
		case 1U:  p0 = 0xFFU; p1 = 0x00U; break;	/* light grey */
		case 2U:  p0 = 0x00U; p1 = 0xFFU; break;	/* dark grey */
		default:  p0 = 0xFFU; p1 = 0xFFU; break;	/* black */
	}

	ff_plot(x0, y0);		/* fallback .gmode trigger; the fill covers this pixel */

	a = (UINT8)((x0 + 7U) & 0xF8U);		/* left edge of the first whole tile */
	b = (UINT8)((x1 + 1U) & 0xF8U);		/* right edge of the whole-tile area (exclusive) */

	if ((a < b) && (a <= x1))
	{
		n = (UINT8)((b - a) >> 3);		/* number of whole tiles */
		for (y = y0; y <= y1; y++)
		{
			base = (UINT16)(0x8100U
					+ ((UINT16)(y >> 3) * 0x0140U)
					+ ((UINT16)(y & 0x07U) << 1));
			q = (UINT8 *)(UINT16)(base + ((UINT16)a << 1));
			/* while, not for: a retry must not advance t either. With `for` the
			   `continue` below ran the loop's t++ while q stayed put, so every
			   retry shifted the rest of the row one tile to the left and left the
			   LAST tile (x=152..159) holding the previous screen's pixels - a
			   one-tile vertical stripe of old content, the same class of artifact
			   as the stock ApplyPixel race described in the upstream docs. */
			t = 0U;
			while (t < n)
			{
				while (FILL_STAT & 0x02U) ;	/* mode 2/3: VRAM not writable */
				disable_interrupts();
				if (FILL_STAT & 0x02U)
				{
					enable_interrupts();
					continue;		/* mode changed in the gap: wait again */
				}
				q[0] = p0;
				q[1] = p1;
				enable_interrupts();
				q += 16;
				t++;
			}
		}
	}

	/* edges: plot_point writes the foreground index, so set fg to the target colour */
	if ((x0 < a) || (b <= x1))
	{
		color(bg, WHITE, SOLID);
		for (y = y0; y <= y1; y++)
		{
			for (x = x0; x < a && x <= x1; x++)
				ff_plot(x, y);
			for (x = (b > x0) ? b : x0; x <= x1; x++)
				ff_plot(x, y);
		}
		color(BLACK, WHITE, SOLID);
	}
}

/* box(x1,y1,x2,y2,M_FILL) with the border in fg, but without the per-pixel
   .plot path. The library fills by calling ApplyPixel once per pixel: ~6,500
   read-modify-writes for a dialog, each preceded by a STAT spin and none of
   them protected - the upstream docs (docs/drawing-timing.md) describe exactly
   this as the source of one-tile-wide streaks, because a read in mode 3
   returns 0xFF and an OR writes that back as eight solid pixels.
   Here the interior is a byte fill; only the two 1px columns stay on
   plot_point, because a masked column write is what produced white bands on
   hardware the last time it was tried (see zh_box_track's note). */
void fill_box(UINT8 x1, UINT8 y1, UINT8 x2, UINT8 y2, UINT8 fg, UINT8 bg) __banked
{
	if (x1 > x2 || y1 > y2) return;

	if ((x2 > (UINT8)(x1 + 1U)) && (y2 > (UINT8)(y1 + 1U)))
		fill_fast_rect((UINT8)(x1 + 1U), (UINT8)(y1 + 1U),
		               (UINT8)(x2 - 1U), (UINT8)(y2 - 1U), bg);

	fill_fast_rect(x1, y1, x2, y1, fg);		/* top edge */
	fill_fast_rect(x1, y2, x2, y2, fg);		/* bottom edge */
	fill_fast_rect(x1, y1, x1, y2, fg);		/* left edge */
	fill_fast_rect(x2, y1, x2, y2, fg);		/* right edge */
}

/* Dialog fill with the LCD off.
   A dialog spans y=37..108, i.e. it crosses the LYC=72 tile-set swap. With the
   LCD on, every tile write has a short DI window; over ~900 tiles one of them can
   still delay the swap by a line, and that line renders the other VRAM tile set
   (the previous page's text) - the white bar that only appears when the Reading
   dialog is reopened over an existing list. With the LCD off there is no STAT
   interrupt at all, so the fill cannot race with the swap. */
void fill_box_safe(UINT8 x1, UINT8 y1, UINT8 x2, UINT8 y2, UINT8 fg, UINT8 bg) __banked
{
	/* trigger .gmode on a pixel that fill_box will cover, not at (0,0) */
	plot_point((UINT8)(x1 + 1U), (UINT8)(y1 + 1U));
	display_off();
	fill_box(x1, y1, x2, y2, fg, bg);
	DISPLAY_ON;
}

/* Full-screen clear for page switches only.
   fill_fast_rect() has to wait for HBlank/VBlank before every 2-byte tile
   write. The wait+write pair is atomic, but HBlank can still end between the
   re-check and the write; over a 20x144-tile clear one such tile leaves the
   previous screen's text visible ("SA", a dash) on the next page. With the LCD
   off there is no mode 2/3 at all, so the whole clear is a plain byte fill.
   plot_point() first makes sure .gmode has run (and its pixel is cleared). */
void fill_clear_screen(void) __banked
{
	plot_point(0U, 0U);			/* ensure .gmode, interrupts enabled */
	display_off();
	fill_fast_rect(0U, 0U, 159U, 143U, 0U);
	DISPLAY_ON;
}
