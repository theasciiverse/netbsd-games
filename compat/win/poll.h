/* Asciiverse, Windows: poll() on stdin (compat/win.c) */
#ifndef AV_WIN_POLL_H
#define AV_WIN_POLL_H
struct pollfd {
	int fd;
	short events, revents;
};
#define POLLIN 0x1
#define POLLPRI 0x2
#define POLLOUT 0x4
#define POLLERR 0x8
#define POLLHUP 0x10
#define POLLNVAL 0x20
#define POLLRDNORM POLLIN
typedef unsigned long nfds_t;
int poll(struct pollfd *, unsigned long, int);
#endif
