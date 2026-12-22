/* Asciiverse, Windows: writev() as one write() per buffer */
#ifndef AV_WIN_SYS_UIO_H
#define AV_WIN_SYS_UIO_H
#include <stddef.h>
#include <sys/types.h>
struct iovec {
	void *iov_base;
	size_t iov_len;
};
ssize_t writev(int, const struct iovec *, int);
#endif
