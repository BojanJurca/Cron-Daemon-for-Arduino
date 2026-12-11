/*
 * Calculate daily plan and insert Sun rise and Sun set times into crontab so some actions can be executed then.
 *
 * This example uses Paul Schlyter's sunriset.c library (https://stjarnhimlen.se/comp/sunriset.c) to calculate
 * Sun rise and Sun set times. A thiny wrapper (sunriset.h) is added arround sunriset.c that converts the times
 * calculated into time_t format.
 */


#ifdef ESP32
  #include <WiFi.h>
#endif
#ifdef ESP8266
  #include <ESP8266WiFi.h>
#endif

#include "sunriset.h"
#include <cronDaemon.h>


// 1️⃣ Write your own cronHandlerCallback function that would handle cron events
void cronHandlerCallback (const char *cronCommand) {
    #define cronCommandIs(X) (!strcmp(cronCommand,X))  


    // 2️⃣ Capture 2 events that require calculation of daily plan
    if (cronCommandIs ("FirstTimeGotTime") || cronCommandIs ("Midnight")) {

                                            // calculate daily plan

                                            // get current local date
                                            time_t gmtNow = time (NULL);
                                            struct tm localToday;
                                            localtime_r (&gmtNow, &localToday);

                                            // 3️⃣ Delete existing daily plan (if it already exists in cronTab)
                                            cronTab.remove ("SunRise");
                                            cronTab.remove ("SunSet");

                                            // calculate Sun rise and Sun set (in local time) for current local date
                                            struct tm localSunRise, localSunSet;
                                            #define longitude +14.5041552
                                            #define latitude +46.0491938
                                            if (Sun_Rise_Set (localToday.tm_year + 1900, localToday.tm_mon + 1, localToday.tm_mday, longitude, latitude, &localSunRise, &localSunSet) == 0) {
                                              // if the result is +1 -> polar day, if it is -1 -> polar night

                                              // 4️⃣ Insert new daily plan into cronTab
                                              cronTab.insert ((uint8_t) localSunRise.tm_sec, (uint8_t) localSunRise.tm_min, (uint8_t) localSunRise.tm_hour, (uint8_t) localSunRise.tm_mday, (uint8_t) localSunRise.tm_mon + 1, ANY, "SunRise");
                                              cronTab.insert ((uint8_t) localSunSet.tm_sec, (uint8_t) localSunSet.tm_min, (uint8_t) localSunSet.tm_hour, (uint8_t) localSunSet.tm_mday, (uint8_t) localSunSet.tm_mon + 1, ANY, "SunSet");

                                              char buffer [64]; 
                                              strftime (buffer, sizeof (buffer), "%Y-%m-%d", &localToday);
                                              Serial.printf ("Daily plan for %s:\n", buffer);
                                              strftime (buffer, sizeof (buffer), "%H:%M:%S", &localSunRise);
                                              Serial.printf ("   Sun rise: %s\n", buffer);
                                              strftime (buffer, sizeof (buffer), "%H:%M:%S", &localSunSet);
                                              Serial.printf ("   Sun set: %s\n", buffer);
                                            }
                                          }


    // 5️⃣ Process calculated events at approriate time
    else if (cronCommandIs ("SunRise"))   {
                                            Serial.printf ("[%s] %s: do what needs to be done \n", __func__, cronCommand);
                                          }
    else if (cronCommandIs ("SunSet"))    {
                                            Serial.printf ("[%s] %s: do what needs to be done \n", __func__, cronCommand);
                                          }

    // ...
}


// Create cronDaemon instance with cronHandlerCallback function and (for this example) without its own task
cronDaemon_t cronDaemon (cronHandlerCallback, false);

void setup () {
  #ifdef ESP32
    Serial.begin (115200);
  #endif
  #ifdef ESP8266
    Serial.begin (74880);
  #endif


  WiFi.begin ("YOUR SSID", "YOUR PASSWORD");


  // Set (up to) 3 NTP servers
  #ifdef ESP32
    configTime (0, 0, "pool.ntp.org", "time.google.com", "time.windows.com");
  #endif
  #ifdef ESP8266
    configTime ("pool.ntp.org", "time.google.com", "time.windows.com");
  #endif

  // Set the timezone
  #ifdef ESP32
    configTzTime ("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "google.com", "windows.com"); // or select another (POSIX) time zones: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
  #endif
  #ifdef ESP8266
    configTime ("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "google.com", "windows.com"); // or select another (POSIX) time zones: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
  #endif

  
  // Insert crontab commands into crontab table
  //
  //               .------------------- second (0 - 59 or *)
  //               |  .---------------- minute (0 - 59 or *)
  //               |  |  .------------- hour (0 - 23 or *)
  //               |  |  |  .---------- day of month (1 - 31 or *)
  //               |  |  |  |  .------- month (1 - 12 or *)
  //               |  |  |  |  |  .---- day of week (0 - 7 or *; Sunday=0 and also 7)
  //               |  |  |  |  |  |
  cronTab.insert ("*  *  *  *  *  * FirstTimeGotTime");
  cronTab.insert ("0  0  0  *  *  * Midnight");


  // ...
}

void loop () {

  // Periodically call nextRun (only if cronDaemon doesn't run in its own task)
  cronDaemon.nextRun ();


  // ...
}
