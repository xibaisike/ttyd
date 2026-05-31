#include "compat.h"

#ifdef _MSC_VER
#include <errno.h>
#include <windows.h>

int clock_gettime(int clock_id, struct timespec *tp) {
  if (clock_id != CLOCK_MONOTONIC || tp == NULL) {
    errno = EINVAL;
    return -1;
  }

  static LARGE_INTEGER freq = {0};
  LARGE_INTEGER counter;

  if (freq.QuadPart == 0 && !QueryPerformanceFrequency(&freq)) {
    errno = ENOTSUP;
    return -1;
  }
  if (!QueryPerformanceCounter(&counter)) {
    errno = ENOTSUP;
    return -1;
  }

  tp->tv_sec = (time_t)(counter.QuadPart / freq.QuadPart);
  tp->tv_nsec = (long)((counter.QuadPart % freq.QuadPart) * 1000000000LL / freq.QuadPart);
  return 0;
}

#endif /* _MSC_VER */
