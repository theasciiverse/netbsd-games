#ifndef AV_WIN_SYS_TIMES_H
#define AV_WIN_SYS_TIMES_H
#include <time.h>
struct tms {
	clock_t tms_utime, tms_stime, tms_cutime, tms_cstime;
};
clock_t times(struct tms *);
#endif
