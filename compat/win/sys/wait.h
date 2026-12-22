/* Asciiverse, Windows: no child processes to wait for */
#ifndef AV_WIN_SYS_WAIT_H
#define AV_WIN_SYS_WAIT_H
#include <sys/types.h>
#define WIFEXITED(s) 1
#define WEXITSTATUS(s) ((s) & 0xff)
#define WIFSIGNALED(s) 0
#define WTERMSIG(s) 0
#define WNOHANG 1
#define wait(s) (-1)
#define waitpid(p, s, o) (-1)
#endif
