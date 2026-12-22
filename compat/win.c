/*
 * Asciiverse, Windows only: the POSIX pieces the NetBSD games use that
 * MinGW lacks, declared in compat/compat.h and the headers in compat/win/.
 *
 * - Files and the data folder: binary file mode (the games write records
 *   with fwrite), and XDG_DATA_HOME set to %APPDATA% when unset, so each
 *   game's own data-folder code puts its files in %APPDATA%\bsdgames.
 * - Keys: with the console's line input off (curses, or a termios mode
 *   without ICANON), getchar() and read() on stdin read console key
 *   events and give the bytes a Unix terminal sends: Enter as \n (\r once
 *   a game clears ICRNL), arrows and the like as VT100 escape sequences.
 *   alarm() is a deadline checked while waiting there; its SIGALRM handler
 *   runs in the game's own thread, as on Unix.
 * - termios over the console's modes, TIOCGWINSZ from the console, and
 *   terminfo/termcap answering with ANSI sequences (the console takes them
 *   once virtual terminal processing is on).
 * - err(3), getpwuid() for the one user, writev(), times(), readlink() of
 *   /proc/self/exe, execl() as run-and-wait, strlcpy() and the like.
 */
#ifdef _WIN32
#include <windows.h>
#include <errno.h>
#include <fcntl.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "compat.h"
#include "win/err.h"
#include "win/pwd.h"
#include "win/sys/ioctl.h"
#include "win/sys/uio.h"
#include "win/sys/times.h"
#include "win/termios.h"
#include "win/poll.h"

#undef signal
#undef read
#undef getchar
#undef execl
#undef mkdir
#undef open
#undef link
#undef creat

/* ---- start-up ---- */

static void av_console_vt(void);
int av_pending(void);

/* VAR from FROM when unset, with forward slashes */
static void
av_env_from(const char *var, const char *from)
{
	const char *v = getenv(var), *f = getenv(from);
	char buf[MAX_PATH * 2];

	if ((v != NULL && *v != '\0') || f == NULL || *f == '\0')
		return;
	snprintf(buf, sizeof buf, "%s", f);
	for (char *p = buf; *p != '\0'; p++)
		if (*p == '\\')
			*p = '/';
	_putenv_s(var, buf);
}
static HANDLE av_in(void);

__attribute__((constructor)) static void
av_win_init(void)
{
	_set_fmode(_O_BINARY);
	/* what Unix sets and the games read */
	av_env_from("XDG_DATA_HOME", "APPDATA");
	av_env_from("HOME", "USERPROFILE");
	av_env_from("USER", "USERNAME");
	av_env_from("LOGNAME", "USERNAME");
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
}

/* ---- err(3) ---- */

void
vwarnx(const char *fmt, va_list ap)
{
	fprintf(stderr, "%s: ", getprogname());
	if (fmt != NULL)
		vfprintf(stderr, fmt, ap);
	fputc('\n', stderr);
}

void
vwarn(const char *fmt, va_list ap)
{
	int e = errno;

	fprintf(stderr, "%s: ", getprogname());
	if (fmt != NULL) {
		vfprintf(stderr, fmt, ap);
		fputs(": ", stderr);
	}
	fprintf(stderr, "%s\n", strerror(e));
}

void
verr(int status, const char *fmt, va_list ap)
{
	vwarn(fmt, ap);
	exit(status);
}

void
verrx(int status, const char *fmt, va_list ap)
{
	vwarnx(fmt, ap);
	exit(status);
}

void
warn(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vwarn(fmt, ap);
	va_end(ap);
}

void
warnx(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vwarnx(fmt, ap);
	va_end(ap);
}

void
err(int status, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	verr(status, fmt, ap);
}

void
errx(int status, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	verrx(status, fmt, ap);
}

/* ---- the one user ---- */

static struct passwd av_pw;
static int av_pw_done;

struct passwd *
getpwuid(uid_t uid)
{
	(void)uid;
	if (!av_pw.pw_name) {
		char *n = getenv("USERNAME"), *h = getenv("USERPROFILE");

		av_pw.pw_name = n != NULL && *n != '\0' ? n : "player";
		av_pw.pw_gecos = av_pw.pw_name;
		av_pw.pw_dir = h != NULL ? h : ".";
		av_pw.pw_shell = "cmd.exe";
		av_pw.pw_passwd = "";
	}
	return &av_pw;
}

struct passwd *
getpwnam(const char *name)
{
	struct passwd *pw = getpwuid(0);

	return name != NULL && strcmp(name, pw->pw_name) == 0 ? pw : NULL;
}

struct passwd *
getpwent(void)
{
	if (av_pw_done)
		return NULL;
	av_pw_done = 1;
	return getpwuid(0);
}

void
setpwent(void)
{
	av_pw_done = 0;
}

void
endpwent(void)
{
}

/* ---- strings, files, processes ---- */

int
av_link(const char *from, const char *to)
{
	if (CreateHardLinkA(to, from, NULL))
		return 0;
	errno = GetLastError() == ERROR_ALREADY_EXISTS ? EEXIST : EACCES;
	return -1;
}

/* open(): the Unix device names the games open, as Windows names them */
int
av_open(const char *path, int flags, ...)
{
	int mode = 0;

	if (flags & O_CREAT) {
		va_list ap;

		va_start(ap, flags);
		mode = va_arg(ap, int);
		va_end(ap);
	}
	if (strcmp(path, "/dev/null") == 0)
		path = "NUL";
	else if (strcmp(path, "/dev/tty") == 0)
		path = "CON";
	return _open(path, flags | _O_BINARY, mode ? (_S_IREAD | _S_IWRITE) : 0);
}

size_t
strlcpy(char *dst, const char *src, size_t size)
{
	size_t n = strlen(src);

	if (size != 0) {
		size_t c = n < size - 1 ? n : size - 1;

		memmove(dst, src, c);
		dst[c] = '\0';
	}
	return n;
}

size_t
strlcat(char *dst, const char *src, size_t size)
{
	size_t d = strnlen(dst, size);

	if (d == size)
		return size + strlen(src);
	return d + strlcpy(dst + d, src, size - d);
}

char *
strsep(char **sp, const char *delim)
{
	char *s = *sp, *e;

	if (s == NULL)
		return NULL;
	e = s + strcspn(s, delim);
	if (*e != '\0')
		*e++ = '\0';
	else
		e = NULL;
	*sp = e;
	return s;
}

ssize_t
getline(char **lp, size_t *cap, FILE *f)
{
	size_t n = 0;
	int c;

	if (*lp == NULL || *cap == 0) {
		*cap = 128;
		if ((*lp = realloc(*lp, *cap)) == NULL)
			return -1;
	}
	while ((c = getc(f)) != EOF) {
		if (n + 2 > *cap) {
			char *p = realloc(*lp, *cap * 2);

			if (p == NULL)
				return -1;
			*lp = p;
			*cap *= 2;
		}
		(*lp)[n++] = (char)c;
		if (c == '\n')
			break;
	}
	if (n == 0)
		return -1;
	(*lp)[n] = '\0';
	return (ssize_t)n;
}

/* fmemopen() for reading: the bytes in a temporary file that goes away */
FILE *
fmemopen(void *buf, size_t size, const char *mode)
{
	char dir[MAX_PATH], name[MAX_PATH];
	FILE *f;

	(void)mode;
	if (GetTempPathA(sizeof dir, dir) == 0 ||
	    GetTempFileNameA(dir, "av", 0, name) == 0)
		return NULL;
	if ((f = fopen(name, "w+bTD")) == NULL)
		return NULL;
	if (fwrite(buf, 1, size, f) != size) {
		fclose(f);
		return NULL;
	}
	rewind(f);
	return f;
}

int
av_gethostname(char *name, int len)
{
	DWORD n = (DWORD)len;

	if (!GetComputerNameA(name, &n))
		snprintf(name, len, "%s", "localhost");
	return 0;
}

/* poll() on stdin only, the one descriptor the games poll */
int
poll(struct pollfd *fds, unsigned long n, int timeout)
{
	ULONGLONG end = timeout < 0 ? 0 : GetTickCount64() + (ULONGLONG)timeout;
	int ready = 0;

	for (;;) {
		for (unsigned long i = 0; i < n; i++) {
			fds[i].revents = 0;
			if (fds[i].fd == 0 && (fds[i].events & POLLIN) &&
			    av_pending() > 0)
				fds[i].revents = POLLIN;
			if (fds[i].fd != 0 && (fds[i].events & POLLOUT))
				fds[i].revents = POLLOUT;
			if (fds[i].revents)
				ready++;
		}
		if (ready > 0 || timeout == 0)
			return ready;
		if (timeout > 0 && GetTickCount64() >= end)
			return 0;
		WaitForSingleObject(av_in(), timeout < 0 ? 50 :
		    (DWORD)(end - GetTickCount64() > 50 ? 50 :
		    end - GetTickCount64()));
	}
}

char *
strsignal(int sig)
{
	static char buf[32];

	snprintf(buf, sizeof buf, "Signal %d", sig);
	return buf;
}

char *
getlogin(void)
{
	return getpwuid(0)->pw_name;
}

ssize_t
writev(int fd, const struct iovec *iov, int n)
{
	ssize_t total = 0;

	for (int i = 0; i < n; i++) {
		int w = _write(fd, iov[i].iov_base, (unsigned)iov[i].iov_len);

		if (w < 0)
			return total > 0 ? total : -1;
		total += w;
	}
	return total;
}

clock_t
times(struct tms *t)
{
	if (t != NULL) {
		t->tms_utime = clock();
		t->tms_stime = t->tms_cutime = t->tms_cstime = 0;
	}
	return clock();
}

ssize_t
readlink(const char *path, char *buf, size_t size)
{
	char exe[MAX_PATH * 2];
	DWORD n;

	if (strcmp(path, "/proc/self/exe") != 0) {
		errno = EINVAL;
		return -1;
	}
	n = GetModuleFileNameA(NULL, exe, sizeof exe);
	if (n == 0 || n >= sizeof exe) {
		errno = ENOENT;
		return -1;
	}
	for (DWORD i = 0; i < n; i++)
		if (exe[i] == '\\')
			exe[i] = '/';
	if (n > size)
		n = (DWORD)size;
	memcpy(buf, exe, n);
	return n;
}

/*
 * execl(): Windows' replaces the process only in name: the parent exits
 * while the child goes on in the same console, and whoever started the
 * game sees it end. So the program runs, is waited for, and its exit
 * code becomes ours.
 */
int
av_execl(const char *path, const char *arg, ...)
{
	const char *argv[64];
	va_list ap;
	int n = 0;
	intptr_t rc;

	argv[n++] = arg;
	va_start(ap, arg);
	while (n < 63 && (argv[n] = va_arg(ap, const char *)) != NULL)
		n++;
	va_end(ap);
	argv[n] = NULL;
	fflush(NULL);
	rc = _spawnv(_P_WAIT, path, argv);
	if (rc == -1)
		return -1;
	exit((int)rc);
}

/* ---- signals and alarm() ---- */

#define AV_NSIG 32
static av_sighandler_t av_handlers[AV_NSIG];
static ULONGLONG av_alarm_at;	/* GetTickCount64() deadline, 0: none */

av_sighandler_t
av_signal(int sig, av_sighandler_t h)
{
	av_sighandler_t old;

	switch (sig) {
	case SIGINT: case SIGILL: case SIGFPE: case SIGSEGV: case SIGTERM:
	case SIGABRT:
		return signal(sig, h);
	}
	if (sig < 0 || sig >= AV_NSIG)
		return SIG_ERR;
	old = av_handlers[sig];
	av_handlers[sig] = h;
	return old != NULL ? old : SIG_DFL;
}

int
sigaction(int sig, const struct sigaction *sa, struct sigaction *old)
{
	av_sighandler_t prev = SIG_DFL;

	if (sa != NULL)
		prev = av_signal(sig, sa->sa_handler);
	else if (sig > 0 && sig < AV_NSIG && av_handlers[sig] != NULL)
		prev = av_handlers[sig];
	if (old != NULL) {
		old->sa_handler = prev == SIG_ERR ? SIG_DFL : prev;
		old->sa_mask = 0;
		old->sa_flags = 0;
	}
	if (sa != NULL && prev == SIG_ERR)
		return -1;
	return 0;
}

/*
 * kill(): for this process, the C signals are raised and ours go to
 * their handlers; for another, 0 and SIGINT ask whether it is still
 * there (warp and hack look for a game left running), and the signals
 * that end a process end it.
 */
int
kill(int pid, int sig)
{
	if (pid == 0 || pid == _getpid()) {
		switch (sig) {
		case 0:
			return 0;
		case SIGINT: case SIGTERM: case SIGABRT:
			return raise(sig);
		}
		if (sig > 0 && sig < AV_NSIG && av_handlers[sig] != NULL &&
		    av_handlers[sig] != SIG_IGN && av_handlers[sig] != SIG_DFL)
			av_handlers[sig](sig);
		return 0;
	}
	HANDLE h = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE,
	    (DWORD)pid);
	if (h == NULL)
		h = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)pid);
	if (h == NULL || WaitForSingleObject(h, 0) == WAIT_OBJECT_0) {
		if (h != NULL)
			CloseHandle(h);
		errno = ESRCH;
		return -1;
	}
	if (sig == SIGTERM || sig == SIGKILL || sig == SIGQUIT ||
	    sig == SIGHUP)
		TerminateProcess(h, 128 + sig);
	CloseHandle(h);
	return 0;
}

unsigned int
alarm(unsigned int secs)
{
	ULONGLONG now = GetTickCount64();
	unsigned int left = av_alarm_at > now ?
	    (unsigned int)((av_alarm_at - now + 999) / 1000) : 0;

	av_alarm_at = secs != 0 ? now + (ULONGLONG)secs * 1000 : 0;
	return left;
}

/* milliseconds to wait for input: until the alarm, else for ever */
static DWORD
av_wait_ms(void)
{
	ULONGLONG now;

	if (av_alarm_at == 0)
		return INFINITE;
	now = GetTickCount64();
	return av_alarm_at > now ? (DWORD)(av_alarm_at - now) : 0;
}

/* runs a due alarm's handler, as the signal would on Unix */
static void
av_alarm_check(void)
{
	av_sighandler_t h;

	if (av_alarm_at == 0 || GetTickCount64() < av_alarm_at)
		return;
	av_alarm_at = 0;
	h = av_handlers[SIGALRM];
	if (h != NULL && h != SIG_IGN && h != SIG_DFL)
		h(SIGALRM);
	else if (h == NULL || h == SIG_DFL)
		exit(128 + SIGALRM);
}

/* ---- termios over the console ---- */

static struct termios av_tio = {
	.c_iflag = ICRNL | IXON,
	.c_oflag = OPOST | ONLCR,
	.c_cflag = CS8 | CREAD,
	.c_lflag = ISIG | ICANON | ECHO | ECHOE | ECHOK | IEXTEN,
	.c_cc = { [VEOF] = 4, [VERASE] = 8, [VKILL] = 21, [VINTR] = 3,
	    [VQUIT] = 28, [VSUSP] = 26, [VMIN] = 1, [VTIME] = 0 },
	.c_ispeed = B38400, .c_ospeed = B38400,
};

static HANDLE
av_in(void)
{
	return GetStdHandle(STD_INPUT_HANDLE);
}

static int
av_is_console(HANDLE h)
{
	DWORD m;

	return h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &m);
}

static void
av_console_vt(void)
{
	HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD m;

	if (GetConsoleMode(out, &m))
		SetConsoleMode(out, m | ENABLE_PROCESSED_OUTPUT |
		    ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

int
tcgetattr(int fd, struct termios *t)
{
	(void)fd;
	*t = av_tio;
	return 0;
}

int
tcsetattr(int fd, int when, const struct termios *t)
{
	HANDLE in = av_in();
	DWORD m;

	(void)fd;
	(void)when;
	av_tio = *t;
	if (av_is_console(in) && GetConsoleMode(in, &m)) {
		m &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT |
		    ENABLE_PROCESSED_INPUT);
		if (t->c_lflag & ICANON)
			m |= ENABLE_LINE_INPUT;
		if ((t->c_lflag & (ICANON | ECHO)) == (ICANON | ECHO))
			m |= ENABLE_ECHO_INPUT;
		if (t->c_lflag & ISIG)
			m |= ENABLE_PROCESSED_INPUT;
		SetConsoleMode(in, m);
	}
	av_console_vt();
	return 0;
}

int
tcflush(int fd, int which)
{
	(void)fd;
	if (which != TCOFLUSH && av_is_console(av_in()))
		FlushConsoleInputBuffer(av_in());
	return 0;
}

speed_t
cfgetospeed(const struct termios *t)
{
	return t->c_ospeed;
}

speed_t
cfgetispeed(const struct termios *t)
{
	return t->c_ispeed;
}

int
ioctl(int fd, unsigned long req, ...)
{
	CONSOLE_SCREEN_BUFFER_INFO ci;
	struct winsize *ws;
	va_list ap;

	(void)fd;
	if (req == FIONREAD) {
		/* warp passes a long, hack and larn an int: both hold it */
		va_start(ap, req);
		long *count = va_arg(ap, long *);
		va_end(ap);
		*(int *)count = av_pending();
		return 0;
	}
	if (req != TIOCGWINSZ) {
		errno = EINVAL;
		return -1;
	}
	va_start(ap, req);
	ws = va_arg(ap, struct winsize *);
	va_end(ap);
	if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &ci)) {
		errno = ENOTTY;
		return -1;
	}
	ws->ws_row = ci.srWindow.Bottom - ci.srWindow.Top + 1;
	ws->ws_col = ci.srWindow.Right - ci.srWindow.Left + 1;
	ws->ws_xpixel = ws->ws_ypixel = 0;
	return 0;
}

/* ---- keys ---- */

static unsigned char av_q[64];
static int av_qhead, av_qlen;

static void
av_put(const char *s, int n)
{
	for (int i = 0; i < n && av_qlen < (int)sizeof av_q; i++)
		av_q[(av_qhead + av_qlen++) % sizeof av_q] = (unsigned char)s[i];
}

/* one key event into the bytes a Unix terminal would send */
static void
av_key(const KEY_EVENT_RECORD *k)
{
	static const struct { WORD vk; const char *seq; } keys[] = {
		{ VK_UP, "\033[A" }, { VK_DOWN, "\033[B" },
		{ VK_RIGHT, "\033[C" }, { VK_LEFT, "\033[D" },
		{ VK_HOME, "\033[H" }, { VK_END, "\033[F" },
		{ VK_INSERT, "\033[2~" }, { VK_DELETE, "\033[3~" },
		{ VK_PRIOR, "\033[5~" }, { VK_NEXT, "\033[6~" },
	};
	WCHAR c = k->uChar.UnicodeChar;
	char u[8];
	int n;

	if (!k->bKeyDown)
		return;
	for (int r = 0; r < (k->wRepeatCount ? k->wRepeatCount : 1); r++) {
		if (c == 0) {
			for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++)
				if (keys[i].vk == k->wVirtualKeyCode)
					av_put(keys[i].seq, (int)strlen(keys[i].seq));
			continue;
		}
		if (c == '\r') {
			av_put((av_tio.c_iflag & ICRNL) ? "\n" : "\r", 1);
			continue;
		}
		n = WideCharToMultiByte(CP_UTF8, 0, &c, 1, u, sizeof u, NULL,
		    NULL);
		if (n > 0)
			av_put(u, n);
	}
}

/*
 * Waits for key bytes, running a due alarm. Returns false at the end of
 * input (no console).
 */
static int
av_fill(void)
{
	HANDLE in = av_in();

	while (av_qlen == 0) {
		INPUT_RECORD rec[16];
		DWORD n, w;

		av_alarm_check();
		w = WaitForSingleObject(in, av_wait_ms());
		if (w == WAIT_TIMEOUT)
			continue;
		if (w != WAIT_OBJECT_0 || !ReadConsoleInputW(in, rec, 16, &n))
			return 0;
		for (DWORD i = 0; i < n; i++)
			if (rec[i].EventType == KEY_EVENT)
				av_key(&rec[i].Event.KeyEvent);
	}
	return 1;
}

/* key-by-key reading: a console whose line input is off */
static int
av_raw_console(int fd)
{
	HANDLE in = av_in();
	DWORD m;

	return fd == 0 && av_is_console(in) && GetConsoleMode(in, &m) &&
	    !(m & ENABLE_LINE_INPUT);
}

int
av_getchar(void)
{
	unsigned char c;

	if (!av_raw_console(0))
		return getchar();
	if (!av_fill())
		return EOF;
	c = av_q[av_qhead];
	av_qhead = (av_qhead + 1) % sizeof av_q;
	av_qlen--;
	return c;
}

ssize_t
av_read(int fd, void *buf, size_t n)
{
	unsigned char *b = buf;
	size_t got = 0;

	if (!av_raw_console(fd))
		return _read(fd, buf, (unsigned)n);
	if (n == 0)
		return 0;
	if (!av_fill())
		return 0;
	while (got < n && av_qlen > 0) {
		b[got++] = av_q[av_qhead];
		av_qhead = (av_qhead + 1) % sizeof av_q;
		av_qlen--;
	}
	return (ssize_t)got;
}

/* bytes waiting to be read without blocking (FIONREAD, poll) */
int
av_pending(void)
{
	HANDLE in = av_in();
	INPUT_RECORD rec[16];
	DWORD n;

	while (av_qlen == 0 && av_is_console(in) &&
	    WaitForSingleObject(in, 0) == WAIT_OBJECT_0 &&
	    ReadConsoleInputW(in, rec, 16, &n) && n > 0)
		for (DWORD i = 0; i < n; i++)
			if (rec[i].EventType == KEY_EVENT)
				av_key(&rec[i].Event.KeyEvent);
	return av_qlen;
}

/* ---- terminfo and termcap: ANSI ---- */

#include "win/term.h"
#include "win/termcap.h"

static TERMINAL av_terminal;
TERMINAL *cur_term;
int av_lines = 24, av_columns = 80;
/* termcap's globals (none of the games defines them) */
char PC;
char *BC;
char *UP;
short ospeed;

static void
av_size(void)
{
	struct winsize ws;

	if (ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0 && ws.ws_col > 0) {
		av_lines = ws.ws_row;
		av_columns = ws.ws_col;
	}
}

int
setupterm(const char *term, int fd, int *errret)
{
	(void)term;
	(void)fd;
	cur_term = &av_terminal;
	av_console_vt();
	av_size();
	if (errret != NULL)
		*errret = 1;
	return OK;
}

static const struct { const char *ti, *tc, *s; } av_strs[] = {
	{ "bel", "bl", "\007" },
	{ "clear", "cl", "\033[H\033[2J" },
	{ "el", "ce", "\033[K" },
	{ "ed", "cd", "\033[J" },
	{ "cup", "cm", "\033[%i%p1%d;%p2%dH" },
	{ "home", "ho", "\033[H" },
	{ "cub1", "le", "\010" },
	{ "cuf1", "nd", "\033[C" },
	{ "cuu1", "up", "\033[A" },
	{ "cud1", "do", "\n" },
	{ "nel", "nw", "\r\n" },
	{ "dl1", "dl", "\033[M" },
	{ "il1", "al", "\033[L" },
	{ "smso", "so", "\033[7m" },
	{ "rmso", "se", "\033[m" },
	{ "smul", "us", "\033[4m" },
	{ "rmul", "ue", "\033[m" },
	{ "bold", "md", "\033[1m" },
	{ "dim", "mh", "\033[2m" },
	{ "rev", "mr", "\033[7m" },
	{ "sgr0", "me", "\033[m" },
	{ "flash", "vb", "\007" },
	{ "civis", "vi", "\033[?25l" },
	{ "cnorm", "ve", "\033[?25h" },
	{ "kcuu1", "ku", "\033[A" },
	{ "kcud1", "kd", "\033[B" },
	{ "kcuf1", "kr", "\033[C" },
	{ "kcub1", "kl", "\033[D" },
	{ "khome", "kh", "\033[H" },
	{ "ht", "ta", "\t" },
	{ "cr", "cr", "\r" },
};

char *
tigetstr(const char *cap)
{
	for (size_t i = 0; i < sizeof av_strs / sizeof av_strs[0]; i++)
		if (strcmp(cap, av_strs[i].ti) == 0)
			return (char *)av_strs[i].s;
	return NULL;
}

int
tigetnum(const char *cap)
{
	av_size();
	if (strcmp(cap, "lines") == 0)
		return av_lines;
	if (strcmp(cap, "cols") == 0)
		return av_columns;
	return -1;
}

int
tigetflag(const char *cap)
{
	return strcmp(cap, "am") == 0 || strcmp(cap, "xenl") == 0;
}

/* the terminfo parameter language, as far as the strings above need it */
static char *
av_vtparm(const char *cap, va_list ap)
{
	static char out[256];
	long p[9] = { 0 }, stack[16];
	int sp = 0;
	size_t o = 0;

	if (cap == NULL)
		return NULL;
	for (int i = 0; i < 9; i++)
		p[i] = va_arg(ap, long);
	for (const char *c = cap; *c != '\0' && o < sizeof out - 12; c++) {
		if (*c != '%') {
			out[o++] = *c;
			continue;
		}
		switch (*++c) {
		case '%':
			out[o++] = '%';
			break;
		case 'i':
			p[0]++;
			p[1]++;
			break;
		case 'p':
			if (c[1] >= '1' && c[1] <= '9' && sp < 16)
				stack[sp++] = p[*++c - '1'];
			break;
		case 'd':
			o += snprintf(out + o, sizeof out - o, "%ld",
			    sp > 0 ? stack[--sp] : 0L);
			break;
		case 'c':
			out[o++] = (char)(sp > 0 ? stack[--sp] : 0);
			break;
		case '\0':
			c--;
			break;
		}
	}
	out[o] = '\0';
	return out;
}

char *
tiparm(const char *cap, ...)
{
	va_list ap;
	char *r;

	va_start(ap, cap);
	r = av_vtparm(cap, ap);
	va_end(ap);
	return r;
}

char *
tparm(const char *cap, ...)
{
	va_list ap;
	char *r;

	va_start(ap, cap);
	r = av_vtparm(cap, ap);
	va_end(ap);
	return r;
}

/* output, without padding ($<n>) */
int
tputs(const char *s, int affcnt, int (*put)(int))
{
	(void)affcnt;
	if (s == NULL)
		return ERR;
	for (; *s != '\0'; s++) {
		if (s[0] == '$' && s[1] == '<') {
			const char *e = strchr(s, '>');

			if (e != NULL) {
				s = e;
				continue;
			}
		}
		put((unsigned char)*s);
	}
	return OK;
}

static int
av_putchar(int c)
{
	return putchar(c);
}

int
putp(const char *s)
{
	return tputs(s, 1, av_putchar);
}

int
tgetent(char *bp, const char *name)
{
	(void)bp;
	(void)name;
	setupterm(NULL, 1, NULL);
	return 1;
}

int
tgetflag(const char *id)
{
	return strcmp(id, "am") == 0 || strcmp(id, "xn") == 0 ||
	    strcmp(id, "bs") == 0;
}

int
tgetnum(const char *id)
{
	av_size();
	if (strcmp(id, "li") == 0)
		return av_lines;
	if (strcmp(id, "co") == 0)
		return av_columns;
	return -1;
}

/* termcap's cm takes the line first and %i, unlike terminfo's %p */
#define AV_TC_CM "\033[%i%d;%dH"

char *
tgetstr(const char *id, char **area)
{
	const char *s = NULL;

	if (strcmp(id, "cm") == 0)
		s = AV_TC_CM;
	else if (strcmp(id, "pc") == 0)
		return NULL;
	else
		for (size_t i = 0; i < sizeof av_strs / sizeof av_strs[0]; i++)
			if (strcmp(id, av_strs[i].tc) == 0)
				s = av_strs[i].s;
	if (s == NULL)
		return NULL;
	if (area != NULL && *area != NULL) {
		char *r = *area;

		strcpy(r, s);
		*area += strlen(s) + 1;
		return r;
	}
	return strdup(s);
}

char *
tgoto(const char *cm, int col, int line)
{
	static char out[32];

	if (cm == NULL || strcmp(cm, AV_TC_CM) != 0)
		return "OOPS";
	snprintf(out, sizeof out, "\033[%d;%dH", line + 1, col + 1);
	return out;
}

#endif /* _WIN32 */
