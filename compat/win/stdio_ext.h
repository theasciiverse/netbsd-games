/* Asciiverse, Windows: drop what stdin has buffered */
#ifndef AV_WIN_STDIO_EXT_H
#define AV_WIN_STDIO_EXT_H
#include <stdio.h>
#define __fpurge(fp) ((void)fflush(fp))
#endif
