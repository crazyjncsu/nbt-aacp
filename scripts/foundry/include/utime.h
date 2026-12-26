#pragma once
#include <time.h>
/* In the original NBT's libc; the toolchain has the function without its header. */
struct utimbuf {
    time_t actime;
    time_t modtime;
};
#ifdef __cplusplus
extern "C" {
#endif
int utime(const char *, const struct utimbuf *);
#ifdef __cplusplus
}
#endif
