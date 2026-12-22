/* Asciiverse, Windows: BSD's <err.h> (compat/compat.c) */
#ifndef AV_WIN_ERR_H
#define AV_WIN_ERR_H
#include <stdarg.h>
void err(int, const char *, ...) __attribute__((__noreturn__, __format__(__printf__, 2, 3)));
void errx(int, const char *, ...) __attribute__((__noreturn__, __format__(__printf__, 2, 3)));
void warn(const char *, ...) __attribute__((__format__(__printf__, 1, 2)));
void warnx(const char *, ...) __attribute__((__format__(__printf__, 1, 2)));
void verr(int, const char *, va_list) __attribute__((__noreturn__));
void verrx(int, const char *, va_list) __attribute__((__noreturn__));
void vwarn(const char *, va_list);
void vwarnx(const char *, va_list);
#endif
