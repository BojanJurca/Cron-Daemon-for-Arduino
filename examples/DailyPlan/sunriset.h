/*
 *   Interface to sunriset.c - handles local time
 */

#include "sunriset.c"


// missing function
time_t timegm (const struct tm* tm) {
    int year  = tm->tm_year + 1900;
    int month = tm->tm_mon + 1; // 1–12
    int day   = tm->tm_mday;

    year -= month <= 2;
    const int era = (year >= 0 ? year : year - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(year - era * 400);            // [0, 399]
    const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1; // [0, 365]
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;              // [0, 146096]
    int64_t days = static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;

    return (time_t) (  days * 86400LL
                     + tm->tm_hour * 3600LL
                     + tm->tm_min  * 60LL
                     + tm->tm_sec
                    );
}


int Sun_Rise_Set (int localYear, int localMonth, int localDay,        // input: local date od interest (not UTC !)
                  double longitude, double latitude,                  // input: longitude and latitude of interest
                  struct tm *localRise_tm, struct tm *localSet_tm) {  // output: calculated Sun rise and Sun set local times

  // calculate rise_d and set_d as number of hours from midnight
  double rise_d, set_d;
  int retVal = sun_rise_set (localYear, localMonth, localDay, longitude, latitude, &rise_d, &set_d);

  // calculate local midnight
  struct tm localMidnight_tm = {};
  localMidnight_tm.tm_year = localYear - 1900;
  localMidnight_tm.tm_mon  = localMonth - 1;
  localMidnight_tm.tm_mday = localDay;
  time_t gmtMidnight_t = timegm (&localMidnight_tm); // local midnight in GMTs

  // add sunRise and sunSet to the midnight
  time_t gmtRise_t = gmtMidnight_t + rise_d * 3600; // Sun rise in GMT
  time_t gmtSet_t = gmtMidnight_t + set_d * 3600;   // Sun set in GMT

  // convert GMT time_t into local time tm
  localtime_r (&gmtRise_t, localRise_tm);
  localtime_r (&gmtSet_t, localSet_tm);

  return retVal;
}
