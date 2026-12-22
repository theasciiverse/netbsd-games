/*
 * Asciiverse, Windows: termcap for the Windows console (ANSI sequences,
 * compat/win.c), with the capabilities the games ask for.
 */
#ifndef AV_WIN_TERMCAP_H
#define AV_WIN_TERMCAP_H
extern char PC, *BC, *UP;
extern short ospeed;
int tgetent(char *, const char *);
int tgetflag(const char *);
int tgetnum(const char *);
char *tgetstr(const char *, char **);
char *tgoto(const char *, int, int);
int tputs(const char *, int, int (*)(int));
#endif
