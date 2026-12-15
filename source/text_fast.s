; ============================================================================
;  text_fast.s - EN build only: protected 8x8 glyph writes (bank 1)
;  ----------------------------------------------------------------------------
;  Draw_Text used to call GBDK's wrtchr() inside disable_interrupts(). That
;  closed the WAIT_STAT/write race for one glyph, but held interrupts off for
;  eight separate STAT waits. GBDK's graphics mode uses an LYC=72 STAT
;  interrupt to swap the upper/lower tile sets; delaying it pushed the swap
;  past the start of the next scanline and left short white bars beside text.
;
;  This routine writes the same eight rows itself, but each row has only a
;  ~20-cycle DI window:
;      wait for STAT mode 0/1 with interrupts ON
;      DI, re-check STAT, write the two plane bytes, EI
;  The LYC swap is therefore delayed by at most one or two instructions.
;
;  Addressing is copied from drawing.s (.wrtchr / y_table):
;      byte address = 0x8100 + 0x140*(y/8) + 2*(y%8) + 16*x
;      plane0 at that byte, plane1 at +1; each of the 8 glyph rows is 2 bytes
;      apart. The glyph bytes are copied to WRAM by Draw_Text before this
;      banked call, so no ROM pointer crosses a bank switch.
;
;  Colours come from the library's own .fg_colour/.bg_colour so color() keeps
;  working without a shadow copy. The byte math is identical to drawing.s:
;      bg bit set  -> 0xFF,  fg bit clear -> ~glyph, otherwise glyph / 0.
; ============================================================================

	.module	text_fast
	.area	_CODE_1

	.globl	_en_fast_wrtchr
	.globl	b_en_fast_wrtchr
b_en_fast_wrtchr	= 1
	.globl	_en_ft_x, _en_ft_y, _en_ft_glyph
	.globl	.fg_colour, .bg_colour

rSTAT		= 0xFF41

; ----------------------------------------------------------------------------
_en_fast_wrtchr::
	; BC = x * 16
	LD	A,(_en_ft_x)
	LD	L,A
	LD	H,#0x00
	ADD	HL,HL
	ADD	HL,HL
	ADD	HL,HL
	ADD	HL,HL
	LD	B,H
	LD	C,L

	; HL = y_table[y] (18 rows, same values as GBDK's drawing.s)
	LD	A,(_en_ft_y)
	LD	L,A
	LD	H,#0x00
	ADD	HL,HL
	LD	DE,#en_ytab
	ADD	HL,DE
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	ADD	HL,BC				; HL = VRAM plane0 byte of tile (x,y)

	LD	DE,#_en_ft_glyph
	LD	B,#0x08			; eight glyph rows

ft_loop:
	PUSH	DE				; save glyph pointer (D/E become plane bytes)
	LD	A,(DE)
	LD	L,A				; L = one row of the 8x8 font glyph

	; plane 0 (bit 0 of fg/bg)
	LD	A,L
	LD	D,A
	LD	A,(.bg_colour)
	AND	#0x01
	JR	Z,ft_p0bg
	LD	D,#0xFF
ft_p0bg:
	LD	A,(.fg_colour)
	AND	#0x01
	JR	NZ,ft_p0done
	LD	A,D
	XOR	L
	LD	D,A
ft_p0done:

	; plane 1 (bit 1 of fg/bg)
	LD	A,L
	LD	E,A
	LD	A,(.bg_colour)
	AND	#0x02
	JR	Z,ft_p1bg
	LD	E,#0xFF
ft_p1bg:
	LD	A,(.fg_colour)
	AND	#0x02
	JR	NZ,ft_p1done
	LD	A,E
	XOR	L
	LD	E,A
ft_p1done:

	; wait with interrupts on, then make the re-check + write atomic
ft_wait:
	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,ft_wait
	DI
	LDH	A,(rSTAT)
	AND	#0x02
	JR	Z,ft_write
	EI
	JR	ft_wait
ft_write:
	LD	(HL),D
	INC	HL
	LD	(HL),E
	INC	HL
	EI

	POP	DE
	DEC	B
	JR	NZ,ft_loop
	RET

en_ytab:
	.word	0x8100,0x8102,0x8104,0x8106,0x8108,0x810A,0x810C,0x810E
	.word	0x8240,0x8242,0x8244,0x8246,0x8248,0x824A,0x824C,0x824E
	.word	0x8380,0x8382,0x8384,0x8386,0x8388,0x838A,0x838C,0x838E
	.word	0x84C0,0x84C2,0x84C4,0x84C6,0x84C8,0x84CA,0x84CC,0x84CE
	.word	0x8600,0x8602,0x8604,0x8606,0x8608,0x860A,0x860C,0x860E
	.word	0x8740,0x8742,0x8744,0x8746,0x8748,0x874A,0x874C,0x874E
	.word	0x8880,0x8882,0x8884,0x8886,0x8888,0x888A,0x888C,0x888E
	.word	0x89C0,0x89C2,0x89C4,0x89C6,0x89C8,0x89CA,0x89CC,0x89CE
	.word	0x8B00,0x8B02,0x8B04,0x8B06,0x8B08,0x8B0A,0x8B0C,0x8B0E
	.word	0x8C40,0x8C42,0x8C44,0x8C46,0x8C48,0x8C4A,0x8C4C,0x8C4E
	.word	0x8D80,0x8D82,0x8D84,0x8D86,0x8D88,0x8D8A,0x8D8C,0x8D8E
	.word	0x8EC0,0x8EC2,0x8EC4,0x8EC6,0x8EC8,0x8ECA,0x8ECC,0x8ECE
	.word	0x9000,0x9002,0x9004,0x9006,0x9008,0x900A,0x900C,0x900E
	.word	0x9140,0x9142,0x9144,0x9146,0x9148,0x914A,0x914C,0x914E
	.word	0x9280,0x9282,0x9284,0x9286,0x9288,0x928A,0x928C,0x928E
	.word	0x93C0,0x93C2,0x93C4,0x93C6,0x93C8,0x93CA,0x93CC,0x93CE
	.word	0x9500,0x9502,0x9504,0x9506,0x9508,0x950A,0x950C,0x950E
	.word	0x9640,0x9642,0x9644,0x9646,0x9648,0x964A,0x964C,0x964E
