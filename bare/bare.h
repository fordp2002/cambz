/*
**	File:	bare.h
**
**	CambZ on a bare co-processor: a BBC Micro's Second Processor without
**	Panos or any other operating system of its own. Machine-generated:
**	written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
**
**	The compiler includes this before each of CambZ's files. "HOST" keeps
**	Panos out and leaves the files to the standard C library, as in the
**	build for testing. The names below are those that "machine.h" gives
**	a default for if they are not defined already. "bare.c" has the
**	routines.
*/

#ifndef	__BARE__

#define		__BARE__

#define		HOST

#define		PLATFORM		"a bare co-processor"

#define		TIME_FUNCTION	bare_time ()
#define		ONE_SECOND		10L		/* a tenth of one, in centiseconds */
#define		INIT_IO			bare_init_io
#define		EXIT_IO			bare_exit_io
#define		FLUSH_IO		bare_flush
#define		PUT_CHAR		bare_putchar
#define		GOTO_XY			bare_goto_xy
#define		GET_X			bare_get_x
#define		GET_Y			bare_get_y
#define		USE_WINDOW		bare_use_window
#define		GET_CH			bare_get_ch
#define		KBD_HIT			bare_kbd_hit
#define		ERASE_TO_EOLN	bare_erase_to_eoln
#define		ERASE_WINDOW	bare_erase_window

extern long	bare_time () ;
extern int	bare_get_x () ;
extern int	bare_get_y () ;
extern int	bare_get_ch () ;
extern int	bare_kbd_hit () ;

/*
**	"samegame.aux" is kept as "sameg-t": seven characters, for DFS, and
**	not the name of the game.
*/

#define		AUX_LETTERS		5
#define		AUX_TYPE		"-t"

/*
**	The C library has a variable of this name too.
*/

#define		stack_base		cz_stack_base

#endif	/* __BARE__ */
