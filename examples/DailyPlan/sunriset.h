#include "sunriset.c"


// missing function
time_t timegm (const struct tm* tm) {
    int year  = tm->tm_year + 1900;
    int month = tm->tm_mon + 1; // 1–12
    int day   = tm->tm_mday;

    // move march to the beginning of the year (simplify calculation for leap years)
    if (month <= 2) {
        year --;
        month += 12;
    }

    // days from 1970-01-01
    int64_t days = 365LL * (year - 1970)
        + (year - 1969) / 4
        - (year - 1901) / 100
        + (year - 1601) / 400
        + (153 * (month - 3) + 2) / 5
        + day - 1;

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
