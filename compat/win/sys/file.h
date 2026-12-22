/* Asciiverse, Windows: flock() always succeeds (one player per machine) */
#ifndef AV_WIN_SYS_FILE_H
#define AV_WIN_SYS_FILE_H
#include <fcntl.h>
#define LOCK_SH 1
#define LOCK_EX 2
#define LOCK_NB 4
#define LOCK_UN 8
#define flock(fd, op) 0
#endif
