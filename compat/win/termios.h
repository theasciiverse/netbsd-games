/*
 * Asciiverse, Windows: termios over the console (compat/win.c). ICANON
 * and ECHO map to the console's line input and echo; with ICANON off,
 * reads from stdin go through av_read() (compat/win.c), which turns keys
 * into the bytes a Unix terminal sends (Enter as \n when ICRNL is set,
 * arrows as escape sequences).
 */
#ifndef AV_WIN_TERMIOS_H
#define AV_WIN_TERMIOS_H
typedef unsigned int tcflag_t;
typedef unsigned char cc_t;
typedef unsigned int speed_t;
#define NCCS 20
struct termios {
	tcflag_t c_iflag, c_oflag, c_cflag, c_lflag;
	cc_t c_cc[NCCS];
	speed_t c_ispeed, c_ospeed;
};
/* c_iflag */
#define IGNBRK 0x1
#define BRKINT 0x2
#define IGNPAR 0x4
#define PARMRK 0x8
#define INPCK 0x10
#define ISTRIP 0x20
#define INLCR 0x40
#define IGNCR 0x80
#define ICRNL 0x100
#define IXON 0x200
#define IXOFF 0x400
#define IXANY 0x800
/* c_oflag */
#define OPOST 0x1
#define ONLCR 0x2
#define OXTABS 0x4
#define XTABS OXTABS
#define TABDLY OXTABS
#define TAB3 OXTABS
/* c_cflag */
#define CSIZE 0x30
#define CS8 0x30
#define PARENB 0x100
#define CREAD 0x80
/* c_lflag */
#define ISIG 0x1
#define ICANON 0x2
#define ECHO 0x8
#define ECHOE 0x10
#define ECHOK 0x20
#define ECHONL 0x40
#define NOFLSH 0x80
#define IEXTEN 0x100
#define ECHOCTL 0x200
#define ECHOKE 0x400
#define TOSTOP 0x800
/* c_cc */
#define VEOF 0
#define VEOL 1
#define VERASE 2
#define VKILL 3
#define VINTR 4
#define VQUIT 5
#define VSUSP 6
#define VMIN 7
#define VTIME 8
#define VSTART 9
#define VSTOP 10
#define VWERASE 11
#define VREPRINT 12
#define VLNEXT 13
#define VDSUSP 14
#define _POSIX_VDISABLE 0
#define TCSANOW 0
#define TCSADRAIN 1
#define TCSAFLUSH 2
#define TCIFLUSH 0
#define TCOFLUSH 1
#define TCIOFLUSH 2
/* speeds are codes, in order, as on Linux (ospeed is a short) */
#define B0 0
#define B50 1
#define B75 2
#define B110 3
#define B134 4
#define B150 5
#define B200 6
#define B300 7
#define B600 8
#define B1200 9
#define B1800 10
#define B2400 11
#define B4800 12
#define B9600 13
#define B19200 14
#define B38400 15
int tcgetattr(int, struct termios *);
int tcsetattr(int, int, const struct termios *);
int tcflush(int, int);
speed_t cfgetospeed(const struct termios *);
speed_t cfgetispeed(const struct termios *);
#endif
