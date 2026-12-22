/*
 * Asciiverse, Windows: terminfo for the Windows console, which takes the
 * ANSI (VT100) sequences once virtual terminal processing is on
 * (compat/win.c turns it on in setupterm() and tgetent()). Only the
 * capabilities the games ask for; the rest are absent.
 */
#ifndef AV_WIN_TERM_H
#define AV_WIN_TERM_H
#define OK 0
#ifndef ERR
#define ERR (-1)
#endif
typedef struct av_term { int dummy; } TERMINAL;
extern TERMINAL *cur_term;
int setupterm(const char *, int, int *);
char *tigetstr(const char *);
int tigetnum(const char *);
int tigetflag(const char *);
char *tiparm(const char *, ...);
char *tparm(const char *, ...);
int putp(const char *);
int tputs(const char *, int, int (*)(int));
extern int av_lines, av_columns;
#define lines av_lines
#define columns av_columns
#define bell "\007"
#define clear_screen "\033[H\033[2J"
#define clr_eol "\033[K"
#define clr_eos "\033[J"
#define cursor_address "\033[%i%p1%d;%p2%dH"
#define cursor_home "\033[H"
#define cursor_left "\010"
#define cursor_right "\033[C"
#define cursor_up "\033[A"
#define cursor_down "\n"
#define delete_line "\033[M"
#define insert_line "\033[L"
#define enter_standout_mode "\033[7m"
#define exit_standout_mode "\033[m"
#define enter_bold_mode "\033[1m"
#define exit_attribute_mode "\033[m"
#define tab "\t"
#define over_strike 0
#define magic_cookie_glitch (-1)
#endif
