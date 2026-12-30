// compat_time addresses following compatibility issue:
// topic: high-resolution timestamps
// issue: <sys/time.h> is not available on Windows systems
// solution: provide a compatible version for Windows systems

#include "compat_time.h"

#ifdef _WIN32

#include <stdbool.h>
#include <stddef.h>

#if defined(_MSC_VER) || defined(_MSC_EXTENSIONS)
#define DELTA_EPOCH_IN_MICROSECS 11644473600000000Ui64
#else
#define DELTA_EPOCH_IN_MICROSECS 11644473600000000ULL
#endif

int gettimeofday(struct timeval *tv, void *tz)
{
    if (tz) {
        return -1; // we don't support TZ
    }

    FILETIME ft;
    unsigned __int64 t64;
    GetSystemTimeAsFileTime(&ft);
    t64 = (((unsigned __int64)ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    t64 /= 10; // convert to microseconds
    t64 -= DELTA_EPOCH_IN_MICROSECS; // convert file time to unix epoch
    tv->tv_sec = (long)(t64 / 1000000UL);
    tv->tv_usec = (long)(t64 % 1000000UL);

    return 0;
}

#endif // _WIN32

#ifdef ESP_PLATFORM
time_t rtl433_timegm(struct tm *tm) {
  int year = tm->tm_year + 1900;
  unsigned month = tm->tm_mon + 1;
  unsigned day = tm->tm_mday;

  // Normalize out-of-range months if the caller didn't (e.g., month == 12 or < 0)
  if (tm->tm_mon < 0 || tm->tm_mon > 11) {
    year += tm->tm_mon / 12;
    int m = tm->tm_mon % 12;
    if (m < 0) {
      m += 12;
      year--;
    }
    month = (unsigned)(m + 1);
  }

  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = (unsigned)(year - era * 400);                      // [0, 399]
  const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1; // [0, 365]
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;             // [0, 146096]
  long long days = (long long)era * 146097LL + (long long)doe - 719468LL; // days since 1970-01-01

  return (time_t)(days * 86400LL +
                  (long long)tm->tm_hour * 3600LL +
                  (long long)tm->tm_min * 60LL +
                  (long long)tm->tm_sec);
}
#endif

int timeval_subtract(struct timeval *result, struct timeval const *x, struct timeval const *y)
{
    // Copy one input
    struct timeval yy = *y;

    // Perform the carry for the later subtraction by updating y
    if (x->tv_usec < yy.tv_usec) {
        int nsec = (yy.tv_usec - x->tv_usec) / 1000000 + 1;
        yy.tv_usec -= 1000000 * nsec;
        yy.tv_sec += nsec;
    }
    if (x->tv_usec - yy.tv_usec > 1000000) {
        int nsec = (x->tv_usec - yy.tv_usec) / 1000000;
        yy.tv_usec += 1000000 * nsec;
        yy.tv_sec -= nsec;
    }

    // Compute the time difference, tv_usec is certainly positive
    result->tv_sec  = x->tv_sec - yy.tv_sec;
    result->tv_usec = x->tv_usec - yy.tv_usec;

    // Return 1 if result is negative
    return x->tv_sec < yy.tv_sec;
}
