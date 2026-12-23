/*
**	File:	bare.c
**
**	The screen, the keyboard and the clock for CambZ on a bare
**	co-processor. Machine-generated: written by Claude Opus 5.6
**	(claude-opus-5-6), 23 December 2026.
**
**	There is no Panos here. The program calls the host's operating system
**	itself, across the Tube, by the table in BrandySource's "mosapi.h":
**	OSWRCH for the screen and OSBYTE for the keyboard. Files, memory and
**	the clock are the C library's.
**
**	These do what the Panos routines at the end of "czio.c" do, and look
**	the same: the upper and lower windows are VDU text windows, so the VDU
**	drivers scroll the lower one. In batch mode ("-b") every routine is
**	the default one, writing to standard output.
*/

#include	"infocom.h"

/*
**	"machine.h" has it as "int", for compilers without "void".
*/

#undef		Void
#define		Void	void

#include	<string.h>
#include	<time.h>
#include	"mosapi.h"

extern int		default_get_ch () ;
extern int		default_kbd_hit () ;

extern const mos_api	*mos ;		/* the C library sets it */

#define		SCREEN_MODE			0		/* no gaps between the lines */
#define		COLUMNS				80
#define		ROWS				32
#define		FKEYS				0xC0	/* the code of f0 */

#define		OSBYTE_CURSOR_KEYS	4
#define		OSBYTE_FLUSH		21
#define		OSBYTE_ACKNOWLEDGE	126		/* an escape condition */
#define		OSBYTE_BUFFER		128
#define		OSBYTE_INKEY		129
#define		OSBYTE_POSITION		134
#define		OSBYTE_FKEYS		225
#define		OSBYTE_ESCAPE_KEY	229

#define		ESCAPE				27

extern boolean	windowing_enabled ;
extern boolean	enable_screen ;
extern word		window_height ;
extern word		top_screen_line ;
extern int		screen_width ;
extern int		screen_height ;

static boolean	on_screen	= FALSE ;	/* not in batch mode */
static boolean	key_codes	= FALSE ;	/* cursor and function keys give codes */
static boolean	inverse		= FALSE ;
static boolean	in_upper	= FALSE ;	/* in the upper window */
static boolean	title_up	= FALSE ;	/* the title is on the screen */
static int		top			= -1 ;		/* the text window's first line, -1 if */
static int		bottom		= -1 ;		/* there is none, and its last */
static int		cursor_x	= -1 ;		/* the cursor on the screen, as far */
static int		cursor_y	= -1 ;		/* as known: -1 if not */

static int		old_cursor_keys ;		/* how they were, for the end */
static int		old_fkeys ;
static int		old_escape_key ;

/*
**	OSBYTE. X and Y come back in "x" and "y".
*/

static Void
osbyte ( int a,int *x,int *y )
{
	int		carry ;

	carry = 0 ;
	mos -> osbyte ( a,x,y,&carry ) ;
}

static int
osbyte_x ( int a,int x,int y )
{
	osbyte ( a,&x,&y ) ;
	return ( x & 0xFF ) ;
}

static Void
vdu ( int c )
{
	mos -> oswrch ( c & 0xFF ) ;
}

static Void
vdu_tab ( int x,int y )
{
	vdu ( 31 ) ;
	vdu ( x ) ;
	vdu ( y ) ;
}

static Void
vdu_window ( int left,int last,int right,int first )
{
	vdu ( 28 ) ;
	vdu ( left ) ;
	vdu ( last ) ;
	vdu ( right ) ;
	vdu ( first ) ;
}

static Void
colours ( boolean swapped )
{
	vdu ( 17 ) ;
	vdu ( swapped ? 0 : 1 ) ;
	vdu ( 17 ) ;
	vdu ( swapped ? 129 : 128 ) ;
}

/*
**	The first line of the lower window.
*/

static int
lower_top ()
{
	int		line ;

	line = (int)top_screen_line ;
	if ( windowing_enabled )
		line += (int)window_height ;
	if ( line > screen_height - 1 )
		line = screen_height - 1 ;
	return ( line ) ;
}

/*
**	Ask the VDU drivers where the cursor is. They count from the top
**	left-hand corner of the text window.
*/

static Void
find_cursor ()
{
	cursor_x = 0 ;
	cursor_y = 0 ;
	osbyte ( OSBYTE_POSITION,&cursor_x,&cursor_y ) ;
	if ( top > 0 )
		cursor_y += top ;
}

/*
**	Make lines "first" to "last" the text window. The cursor stays where
**	it is on the screen, or goes to the nearest line of the window.
*/

static Void
set_window ( int first,int last )
{
	if (( first == top ) && ( last == bottom ))
		return ;
	if ( top >= 0 )
		find_cursor () ;
	else
	{
		cursor_x = 0 ;
		cursor_y = last ;
	}
	if ( cursor_y < first )
		cursor_y = first ;
	if ( cursor_y > last )
		cursor_y = last ;
	vdu_window ( 0,last,COLUMNS - 1,first ) ;
	vdu_tab ( cursor_x,cursor_y - first ) ;
	top = first ;
	bottom = last ;
}

/*
**	Make the text window the upper or the lower window, as they are now.
*/

static Void
select_window ()
{
	int		line ;

	line = lower_top () ;
	if ( in_upper && ( line > 0 ))
		set_window ( 0,line - 1 ) ;
	else
		set_window ( line,screen_height - 1 ) ;
}

/*
**	Erase from column "left" of line "first" to the right of the screen
**	and line "last", as a text window of its own.
*/

static Void
erase ( int left,int first,int last )
{
	if ( inverse )
		colours ( FALSE ) ;
	vdu_window ( left,last,COLUMNS - 1,first ) ;
	vdu ( 12 ) ;
	vdu ( 26 ) ;
	top = -1 ;
	bottom = -1 ;
	cursor_x = -1 ;
	cursor_y = -1 ;
	if ( inverse )
		colours ( TRUE ) ;
}

/*
**	The screen's mode, and the cursor at the bottom of the lower window.
*/

static Void
begin_screen ()
{
	title_up = FALSE ;
	vdu ( 22 ) ;
	vdu ( SCREEN_MODE ) ;
	colours ( FALSE ) ;
	top = -1 ;
	bottom = -1 ;
	in_upper = FALSE ;
	select_window () ;
	vdu_tab ( 0,screen_height - 1 - top ) ;
}

/*
**	Wait for a key, as the host gives it. ESCAPE is an ordinary key while
**	CambZ runs, but an escape condition from before that is taken for the
**	key too.
*/

static int
wait_key ()
{
	int		x ;
	int		y ;

	for ( ;; )
	{
		x = 0xFF ;
		y = 0x7F ;
		osbyte ( OSBYTE_INKEY,&x,&y ) ;
		if (( y & 0xFF ) == ESCAPE )
		{
			osbyte_x ( OSBYTE_ACKNOWLEDGE,0,0 ) ;
			return ( ESCAPE ) ;
		}
		if (( y & 0xFF ) == 0 )
			return ( x & 0xFF ) ;
	}
}

/*
**	The game has loaded and is about to use the screen. The title stays,
**	with a line over the bottom of it, until SPACE or ESCAPE is pressed.
*/

#define		CONTINUE			"Press SPACE BAR to continue."

static Void
end_title ()
{
	char	*text ;
	int		key ;

	vdu_tab ( ( COLUMNS - (int)strlen ( CONTINUE )) / 2,ROWS - 1 ) ;
	for ( text = CONTINUE ; *text != '\0' ; text++ )
		vdu ( *text ) ;
	osbyte_x ( OSBYTE_FLUSH,0,0 ) ;		/* keys pressed while it loaded */
	do
		key = wait_key () ;
	while (( key != ' ' ) && ( key != ESCAPE )) ;
	begin_screen () ;
}

/*
**	Before anything uses the screen.
*/

static boolean
have_screen ()
{
	if ( on_screen && title_up )
		end_title () ;
	return ( on_screen ) ;
}

/*
**	Expand the "in_length" bytes at "in" to "out", and return how many
**	there are, at most "out_length". "tools/make-title.py" compresses them
**	with LZSS: a flag byte for each eight items, its bits from the lowest
**	saying whether each is a byte as it is (0) or a copy (1) of two bytes,
**	12 bits of distance back less 1 and 4 of length less 3.
*/

static int
expand ( unsigned char *in,int in_length,unsigned char *out,int out_length )
{
	int		i ;
	int		o ;
	int		flags ;
	int		from ;
	int		length ;

	i = 0 ;
	o = 0 ;
	flags = 1 ;
	while (( i < in_length ) && ( o < out_length ))
	{
		if ( flags == 1 )
		{
			flags = in[i++] | 0x100 ;	/* the 1 marks the end of the eight */
			continue ;
		}
		if ( flags & 1 )
		{
			if ( i + 1 >= in_length )
				break ;
			from = o - (( in[i] << 4 ) | ( in[i + 1] >> 4 )) - 1 ;
			length = ( in[i + 1] & 15 ) + 3 ;
			i += 2 ;
			if (( from < 0 ) || ( o + length > out_length ))
				break ;
			while ( length-- > 0 )
				out[o++] = out[from++] ;
		}
		else
			out[o++] = in[i++] ;
		flags >>= 1 ;
	}
	return ( o ) ;
}

/*
**	Draw the title in the file "filepath": two lengths, two bytes each,
**	lowest first, of the codes compressed and of the codes, and then the
**	codes for the VDU drivers. FALSE if there is no such file.
*/

#define		TITLE_MAX			32768	/* the largest title file */

#define		OSFILE_INFORMATION	5
#define		OSFILE_LOAD			0xFF
#define		OSFILE_IS_FILE		1

static boolean
load_title ( char *filepath )
{
	char			host_name[260] ;
	mos_file		block ;
	int				action ;
	unsigned char	*in ;
	unsigned char	*out ;
	int				in_length ;
	int				out_length ;
	int				i ;

	/*
	**	One OSFILE call loads it all, sooner than "fread" does.
	*/

	strcpy ( host_name,filepath ) ;
	strcat ( host_name,"\r" ) ;
	action = OSFILE_INFORMATION ;
	memset ( (char *)&block,0,sizeof ( block )) ;
	if (( mos -> osfile ( &action,host_name,&block ) != 0 ) || ( action != OSFILE_IS_FILE )
		|| ( block.start < 4 ) || ( block.start > TITLE_MAX ))
		return ( FALSE ) ;
	in_length = (int)block.start - 4 ;
	if (( in = (unsigned char *)malloc ( in_length + 4 )) == (unsigned char *)0 )
		return ( FALSE ) ;
	action = OSFILE_LOAD ;
	memset ( (char *)&block,0,sizeof ( block )) ;
	block.load = (unsigned int)in ;		/* "exec" is 0, to load it there */
	if ( mos -> osfile ( &action,host_name,&block ) != 0 )
	{
		free ( (char *)in ) ;
		return ( FALSE ) ;
	}
	out = (unsigned char *)0 ;
	out_length = 0 ;
	if ( in_length >= ( in[0] | ( in[1] << 8 )))
	{
		in_length = in[0] | ( in[1] << 8 ) ;
		out_length = in[2] | ( in[3] << 8 ) ;
		out = (unsigned char *)malloc ( (long)out_length ) ;
	}
	if ( out != (unsigned char *)0 )
	{
		out_length = expand ( in + 4,in_length,out,out_length ) ;
		for ( i = 0 ; i < out_length ; i++ )
			vdu ( out[i] ) ;
	}
	free ( (char *)in ) ;
	if ( out == (unsigned char *)0 )
		return ( FALSE ) ;
	free ( (char *)out ) ;
	return ( TRUE ) ;
}

/*
**	Draw the title in the directory that the file "beside" is in: the file
**	"title", or, if "own", the one with the name of "beside" in the
**	directory "_pic". Panos keeps a file "advent-pic" as "_pic.advent" too.
*/

static boolean
title_beside ( char *beside,boolean own )
{
	char	filepath[256] ;
	int		leaf ;
	int		i ;

	if (( beside == (char *)0 ) || ( strlen ( beside ) > 200 ))
		return ( FALSE ) ;
	leaf = 0 ;
	for ( i = 0 ; beside[i] != '\0' ; i++ )
		if (( beside[i] == '.' ) || ( beside[i] == ':' ))
			leaf = i + 1 ;
	strcpy ( filepath,beside ) ;
	if ( own )
	{
		strcpy ( &filepath[leaf],"_pic." ) ;
		strcat ( filepath,&beside[leaf] ) ;
	}
	else
		strcpy ( &filepath[leaf],"title" ) ;
	return ( load_title ( filepath ) ) ;
}

/*
**	Put the host as it was. The C library calls this however the program
**	ends.
*/

static Void
put_back ()
{
	if ( ! on_screen )
		return ;
	on_screen = FALSE ;
	osbyte_x ( OSBYTE_ESCAPE_KEY,old_escape_key,0 ) ;
	if ( key_codes )
	{
		osbyte_x ( OSBYTE_CURSOR_KEYS,old_cursor_keys,0 ) ;
		osbyte_x ( OSBYTE_FKEYS,old_fkeys,0 ) ;
	}
	key_codes = FALSE ;
	colours ( FALSE ) ;
	vdu ( 26 ) ;
	vdu_tab ( 0,screen_height - 1 ) ;
	vdu ( 13 ) ;
	vdu ( 10 ) ;
}

Void
bare_init_io ()
{
	extern boolean	batch ;
	extern boolean	own_keys ;
	extern char		*program_path ;
	extern char		*story_path ;

	if ( batch )
		return ;
	on_screen = TRUE ;
	own_keys = TRUE ;
	screen_width = COLUMNS ;
	screen_height = ROWS ;
	old_escape_key = osbyte_x ( OSBYTE_ESCAPE_KEY,1,0 ) ;
	atexit ( put_back ) ;

	/*
	**	The title stays up while the story loads.
	*/

	if ( title_beside ( story_path,TRUE ) || title_beside ( story_path,FALSE )
		|| title_beside ( program_path,FALSE ))
		title_up = TRUE ;
	else
		begin_screen () ;
}

Void
bare_exit_io ()
{
	if ( on_screen && title_up )
		begin_screen () ;
	put_back () ;
}

/*
**	Nothing is held back from the screen.
*/

Void
bare_flush ()
{
	fflush ( stdout ) ;
}

/*
**	Write "ch" in the upper window, as wide as the screen. In the last
**	column of the last line the VDU drivers would scroll the window at
**	once, so it is made a line deeper meanwhile. The cursor is left on the
**	character then.
*/

static Void
put_character ( int ch )
{
	if ( in_upper && ( cursor_x == COLUMNS - 1 ) && ( cursor_y == bottom )
		&& ( bottom < screen_height - 1 ))
	{
		vdu_window ( 0,bottom + 1,COLUMNS - 1,top ) ;
		vdu_tab ( cursor_x,cursor_y - top ) ;
		vdu ( ch ) ;
		vdu_window ( 0,bottom,COLUMNS - 1,top ) ;
		vdu_tab ( cursor_x,cursor_y - top ) ;
		return ;
	}
	vdu ( ch ) ;
	if (( cursor_x >= 0 ) && ( ++cursor_x >= COLUMNS ))
	{
		cursor_x = 0 ;
		if ( cursor_y < bottom )
			++cursor_y ;
	}
}

Void
bare_putchar ( int c )
{
	int		ch ;

	if ( ! on_screen )
	{
		default_putchar ( c ) ;
		return ;
	}
	have_screen () ;
	select_window () ;			/* the windows may have changed */
	ch = c & 0xFF ;
	if (( ch == 1 ) || ( ch == 2 ))
	{
		inverse = ( ch == 2 ) ;
		colours ( inverse ) ;
		return ;
	}

	/*
	**	Bold (3) and underlined (5) text are shown as normal.
	*/

	if ((( ch >= 3 ) && ( ch <= 5 )) || ( ! enable_screen ))
		return ;
	switch ( ch )
	{
		case '\n':
				vdu ( 13 ) ;
				vdu ( 10 ) ;
				if ( cursor_x >= 0 )
				{
					cursor_x = 0 ;
					if ( cursor_y < bottom )
						++cursor_y ;
				}
				break ;
		case '\b':
				vdu ( 127 ) ;
				cursor_x = -1 ;
				break ;
		case BELL:
				vdu ( 7 ) ;
				break ;
		case 0:
				put_character ( ' ' ) ;
				break ;
		default:
				if ( ch >= 128 )
					put_character ( '?' ) ;
				else if (( ch >= ' ' ) && ( ch < 127 ))
					put_character ( ch ) ;
				break ;
	}
}

Void
bare_goto_xy ( int x,int y )
{
	if ( ! have_screen () )
	{
		default_goto_xy ( x,y ) ;
		return ;
	}
	if ( x > screen_width - 1 )
		x = screen_width - 1 ;
	if ( x < 0 )
		x = 0 ;
	if ( y > screen_height - 1 )
		y = screen_height - 1 ;
	if ( y < 0 )
		y = 0 ;
	in_upper = ( y < lower_top () ) ;
	select_window () ;
	vdu_tab ( x,y - top ) ;
	cursor_x = x ;
	cursor_y = y ;
}

int
bare_get_x ()
{
	if ( ! have_screen () )
		return ( default_get_x () ) ;
	select_window () ;
	find_cursor () ;
	return ( cursor_x ) ;
}

int
bare_get_y ()
{
	if ( ! have_screen () )
		return ( default_get_y () ) ;
	select_window () ;
	find_cursor () ;
	return ( cursor_y ) ;
}

Void
bare_use_window ( int the_window )
{
	if ( ! have_screen () )
		return ;
	in_upper = ( the_window == 1 ) ;
	select_window () ;
}

Void
bare_erase_to_eoln ()
{
	int		x ;
	int		y ;

	if ( ! have_screen () )
		return ;
	x = bare_get_x () ;
	y = cursor_y ;
	erase ( x,y,y ) ;
	bare_goto_xy ( x,y ) ;
}

/*
**	Erase the lines from "first" to the one above "end", and leave the
**	cursor at the start of them.
*/

Void
bare_erase_window ( int first,int end )
{
	if (( ! have_screen () ) || ( end <= first ))
		return ;
	erase ( 0,first,end - 1 ) ;
	bare_goto_xy ( 0,first ) ;
}

/*
**	Make the cursor and function keys give codes.
*/

static Void
use_key_codes ()
{
	if ( key_codes )
		return ;
	old_cursor_keys = osbyte_x ( OSBYTE_CURSOR_KEYS,1,0 ) ;
	old_fkeys = osbyte_x ( OSBYTE_FKEYS,FKEYS,0 ) ;
	key_codes = TRUE ;
}

/*
**	Wait for a key, without echo: RETURN is '\r', DELETE '\b', the cursor
**	keys and f1 to f9 the Z-machine's codes 129 to 132 and 133 to 141, and
**	f0, for f10, 142. COPY and others above 127 are ignored.
*/

int
bare_get_ch ()
{
	int		key ;

	if ( ! have_screen () )
		return ( default_get_ch () ) ;
	use_key_codes () ;
	for ( ;; )
	{
		key = wait_key () ;
		switch ( key )
		{
			case 127:	return ( '\b' ) ;
			case 139:	return ( 129 ) ;	/* up */
			case 138:	return ( 130 ) ;	/* down */
			case 136:	return ( 131 ) ;	/* left */
			case 137:	return ( 132 ) ;	/* right */
			case FKEYS:	return ( 142 ) ;
		}
		if (( key > FKEYS ) && ( key <= FKEYS + 9 ))
			return ( key - FKEYS - 1 + 133 ) ;
		if ( key < 128 )
			return ( key ) ;
	}
}

/*
**	Whether a key waits to be read.
*/

int
bare_kbd_hit ()
{
	if ( ! on_screen )
		return ( default_kbd_hit () ) ;
	use_key_codes () ;
	return ( osbyte_x ( OSBYTE_BUFFER,0xFF,0xFF ) != 0 ) ;
}

/*
**	The time in centiseconds.
*/

long
bare_time ()
{
	return ( (long)clock () ) ;
}
