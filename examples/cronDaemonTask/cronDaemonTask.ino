/*
 * Cron Daemon running in its own taks (ESP32 only)
 */


#include <WiFi.h>
#include <cronDaemon.h>


// 1️⃣ Write your own cronHandlerCallback function that would handle cron events
void cronHandlerCallback (const char *cronCommand) {
    #define cronCommandIs(X) (!strcmp(cronCommand,X))  

    if (cronCommandIs ("Every15minutes")) {
                                            Serial.printf ("[%s] %s: do what needs to be done \n", __func__, cronCommand);
                                          }


    // ...
}


cronDaemon_t *cronDaemon;

void setup () {
  Serial.begin (115200);

  WiFi.begin ("YOUR SSID", "YOUR PASSWORD");


  // Set (up to) 3 NTP servers
  configTime (0, 0, "pool.ntp.org", "time.google.com", "time.windows.com");

  // Set the timezone
  setenv ("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); // or select another (POSIX) time zones: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
  tzset ();


  // 2️⃣ Start cronDaemon with cronHandlerCallback function in its own task
  cronDaemon = new (std::nothrow) cronDaemon_t (cronHandlerCallback);
  if (!cronDaemon)
    Serial.printf ("[cronDaemon] did not start\n");


  // Insert crontab commands into crontab table
  //
  //               .------------------- second (0 - 59 or *)
  //               |  .---------------- minute (0 - 59 or *)
  //               |  |  .------------- hour (0 - 23 or *)
  //               |  |  |  .---------- day of month (1 - 31 or *)
  //               |  |  |  |  .------- month (1 - 12 or *)
  //               |  |  |  |  |  .---- day of week (0 - 7 or *; Sunday=0 and also 7)
  //               |  |  |  |  |  |
  cronTab.insert ("0  0  *  *  *  * Every15minutes");
  cronTab.insert ("0 15  *  *  *  * Every15minutes");
  cronTab.insert ("0 30  *  *  *  * Every15minutes");
  cronTab.insert ("0 45  *  *  *  * Every15minutes");


  // ...
}

void loop () {

}
