/*
 * Asciiverse: what the NetBSD games expect from NetBSD's headers, for
 * Linux (glibc and musl), macOS and MinGW. Included before every source
 * file with -include.
 */
#ifndef ASCIIVERSE_COMPAT_H
#define ASCIIVERSE_COMPAT_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
/*
 * musl's struct stat has a field named __unused: read the header before
 * __unused becomes a macro below (its include guard keeps it from being
 * read again).
 */
#include <sys/stat.h>

#define __RCSID(x)
#define __COPYRIGHT(x)
#define __KERNEL_RCSID(n, x)
#define __SCCSID(x)
#ifndef __dead
#define __dead __attribute__((__noreturn__))
#endif
#ifndef __printflike
#define __printflike(f, a) __attribute__((__format__(__printf__, f, a)))
#endif
#ifndef __unused
#define __unused __attribute__((__unused__))
#endif
#ifndef __arraycount
#define __arraycount(a) (sizeof(a) / sizeof((a)[0]))
#endif
#ifndef __UNCONST
#define __UNCONST(a) ((void *)(__UINTPTR_TYPE__)(const void *)(a))
#endif
#ifndef __CTASSERT
#define __CTASSERT(x) _Static_assert(x, #x)
#endif
#ifndef __unreachable
#define __unreachable() __builtin_unreachable()
#endif

/* NetBSD libc functions other systems lack (compat/compat.c) */
int reallocarr(void *, size_t, size_t);
#if !defined(__APPLE__) && !defined(__FreeBSD__)
const char *getprogname(void);
void setprogname(const char *);
#endif

/*
 * macOS's libncurses before the macOS 15 SDK (5.7) has no tiparm(), and
 * newer SDK headers declare it, so on macOS calls go to av_tiparm()
 * (compat/tiparm.c, linked into hack and larn), which hands its two
 * numbers to tparm() as longs: every caller passes a capability and two.
 */
#ifdef __APPLE__
#define tiparm(...) av_tiparm(__VA_ARGS__)
char *av_tiparm(const char *, ...);
#endif

#ifdef _WIN32
/*
 * Windows (MinGW): the POSIX pieces the games use, from compat/win.c and
 * the headers in compat/win/ (on the include path only there).
 */
#include <io.h>
#include <direct.h>
#include <limits.h>
#include <stdint.h>
#include <process.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef int uid_t;
typedef int gid_t;
#define getuid() 0
#define geteuid() 0
#define getgid() 0
#define getegid() 0
#define setuid(u) 0
#define setgid(g) 0
#define setegid(g) 0
#define seteuid(u) 0
#define setregid(r, e) 0
#define setresgid(r, e, s) 0
#define chown(p, u, g) 0
#define fchown(f, u, g) 0
#define fsync(f) _commit(f)
/* hard links: NTFS has them (hack locks with link()) */
#define link(a, b) av_link(a, b)
int av_link(const char *, const char *);
#define symlink(a, b) (-1)
#define mkdir(p, m) _mkdir(p)
#define lstat stat
#define srandom srand
#define random rand
#define index strchr
#define rindex strrchr
#ifndef SIGHUP
#define SIGHUP 1
#endif
#ifndef SIGQUIT
#define SIGQUIT 3
#endif
#ifndef SIGKILL
#define SIGKILL 9
#endif
#ifndef SIGPIPE
#define SIGPIPE 13
#endif
#ifndef SIGALRM
#define SIGALRM 14
#endif
#ifndef SIGTSTP
#define SIGTSTP 18
#endif
#ifndef SIGCHLD
#define SIGCHLD 20
#endif
#ifndef SIGTTIN
#define SIGTTIN 21
#endif
#ifndef SIGTTOU
#define SIGTTOU 22
#endif
#ifndef SIGWINCH
#define SIGWINCH 28
#endif
#ifndef SIGTRAP
#define SIGTRAP 5
#endif
#ifndef SIGIOT
#define SIGIOT 6
#endif
#ifndef SIGEMT
#define SIGEMT 7
#endif
#ifndef SIGBUS
#define SIGBUS 10
#endif
#ifndef SIGSYS
#define SIGSYS 12
#endif
#ifndef SIGURG
#define SIGURG 16
#endif
#ifndef SIGSTOP
#define SIGSTOP 17
#endif
#ifndef SIGCONT
#define SIGCONT 19
#endif
#ifndef SIGIO
#define SIGIO 23
#endif
#ifndef SIGXCPU
#define SIGXCPU 24
#endif
#ifndef SIGXFSZ
#define SIGXFSZ 25
#endif
#ifndef SIGVTALRM
#define SIGVTALRM 26
#endif
#ifndef SIGPROF
#define SIGPROF 27
#endif
#ifndef SIGUSR1
#define SIGUSR1 30
#endif
#ifndef SIGUSR2
#define SIGUSR2 31
#endif
/*
 * signal() for the signals Windows lacks: SIGALRM (alarm(), a timer
 * thread) is the only one that ever arrives; the rest are accepted and
 * ignored
 */
typedef void (*av_sighandler_t)(int);
av_sighandler_t av_signal(int, av_sighandler_t);
#define signal(s, h) av_signal(s, h)
typedef av_sighandler_t sig_t;
typedef unsigned long sigset_t;
struct sigaction {
	av_sighandler_t sa_handler;
	sigset_t sa_mask;
	int sa_flags;
};
#define SA_RESTART 0
#define SIG_BLOCK 0
#define SIG_UNBLOCK 1
#define SIG_SETMASK 2
#define sigemptyset(s) (*(s) = 0, 0)
#define sigfillset(s) (*(s) = ~0UL, 0)
#define sigaddset(s, n) (*(s) |= 1UL << (n), 0)
#define sigdelset(s, n) (*(s) &= ~(1UL << (n)), 0)
#define sigismember(s, n) ((*(s) >> (n)) & 1)
int sigaction(int, const struct sigaction *, struct sigaction *);
/* nothing arrives asynchronously, so there is nothing to block */
#define sigprocmask(h, s, o) ((o) != NULL ? (*(sigset_t *)(o) = 0) : 0, 0)
int kill(int, int);
unsigned int alarm(unsigned int);
ssize_t readlink(const char *, char *, size_t);
/*
 * stdin key by key (see compat/win.c): getchar() and read(0, ...) read
 * console keys when the console's line input is off
 */
#include <stdio.h>
int av_getchar(void);
ssize_t av_read(int, void *, size_t);
int av_pending(void);
#undef getchar
#define getchar() av_getchar()
#define read(f, b, n) av_read(f, b, n)
ssize_t getline(char **, size_t *, FILE *);
FILE *fmemopen(void *, size_t, const char *);
char *getlogin(void);
/* winsock.h declares one with an int length: ours needs no Winsock */
#define gethostname av_gethostname
int av_gethostname(char *, int);
/* warp keeps the name past "/dev/" */
#define ttyname(fd) "/dev/console"
char *strsignal(int);
#define realpath(p, r) _fullpath(r, p, PATH_MAX)
/* no fork(): rogue's shell escape does nothing */
#define fork() (-1)
/* execl(): run the program, wait, exit with its code */
int av_execl(const char *, const char *, ...);
#define execl av_execl
/* MSVCRT has functions of these names; the games' own are renamed */
#define itoa av_itoa
#define flushall av_flushall
#define eof av_eof
/* /dev/null and /dev/tty as NUL and CON, files in binary mode */
#include <fcntl.h>
int av_open(const char *, int, ...);
#define open av_open
#define creat(p, m) av_open(p, O_WRONLY | O_CREAT | O_TRUNC, m)
char *strsep(char **, const char *);
size_t strlcpy(char *, const char *, size_t);
size_t strlcat(char *, const char *, size_t);
#else
/* termios: BSD's OXTABS (expand tabs on output) is XTABS on Linux */
#include <termios.h>
#if !defined(OXTABS) && defined(XTABS)
#define OXTABS XTABS
#endif
#endif

#endif
