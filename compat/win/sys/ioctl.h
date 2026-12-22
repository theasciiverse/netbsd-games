/*
 * Asciiverse, Windows: ioctl() for the console's size (TIOCGWINSZ) and the
 * key bytes waiting on stdin (FIONREAD, an int or long count)
 */
#ifndef AV_WIN_SYS_IOCTL_H
#define AV_WIN_SYS_IOCTL_H
struct winsize {
	unsigned short ws_row, ws_col, ws_xpixel, ws_ypixel;
};
#define TIOCGWINSZ 0x5413
/* ours, not Winsock's: compat/win.c answers it for the console */
#undef FIONREAD
#define FIONREAD 0x541B
int ioctl(int, unsigned long, ...);
#endif
