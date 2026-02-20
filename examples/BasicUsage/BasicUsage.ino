#ifdef ESP32
  #include <WiFi.h>
#endif
#ifdef ESP8266
  #include <ESP8266WiFi.h>
#endif

#include <cronDaemon.h>


// 1️⃣ Write your own cronHandlerCallback function that would handle cron events
void cronHandlerCallback (const char *cronCommand) {
    #define cronCommandIs(X) (!strcmp(cronCommand,X))  

    if (cronCommandIs ("FirstTimeGotTime"))         {
                                                      time_t now = time (NULL); 
                                                      struct tm timeinfo; 
                                                      localtime_r (&now, &timeinfo);
                                                      char buffer [64]; 
                                                      strftime (buffer, sizeof (buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
                                                      Serial.printf ("[%s] %s: %s: do what needs to be done \n", __func__, cronCommand, buffer);
                                                    }
    else if (cronCommandIs ("QuaterPastEachHour"))  {
                                                      Serial.printf ("[%s] %s: do what needs to be done \n", __func__, cronCommand);
                                                    }
    else if (cronCommandIs ("EveryHalfMinute"))     {
                                                      Serial.printf ("[%s] %s: do what needs to be done \n", __func__, cronCommand);
                                                    }
    // ...
}


// 2️⃣ Create cronDaemon instance with cronHandlerCallback function and (for this example) without its own task
cronDaemon_t cronDaemon (cronHandlerCallback, false);


void setup () {
  #ifdef ESP32
    Serial.begin (115200);
  #endif
  #ifdef ESP8266
    Serial.begin (74880);
  #endif


  WiFi.begin ("YOUR SSID", "YOUR PASSWORD");


  // 3️⃣ Set (up to) 3 NTP servers
  #ifdef ESP32
    configTime (0, 0, "pool.ntp.org", "time.google.com", "time.windows.com");
  #endif
  #ifdef ESP8266
    configTime ("pool.ntp.org", "time.google.com", "time.windows.com");
  #endif


  // 4️⃣ Set the timezone
  setenv ("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); // or select another (POSIX) time zones: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
  tzset ();


  // 5️⃣ Inserts crontab commands into crontab table
  //
  //               .------------------- second (0 - 59 or *)
  //               |  .---------------- minute (0 - 59 or *)
  //               |  |  .------------- hour (0 - 23 or *)
  //               |  |  |  .---------- day of month (1 - 31 or *)
  //               |  |  |  |  .------- month (1 - 12 or *)
  //               |  |  |  |  |  .---- day of week (0 - 7 or *; Sunday=0 and also 7)
  //               |  |  |  |  |  |
  cronTab.insert ("*  *  *  *  *  * FirstTimeGotTime");
  cronTab.insert ("0 15  *  *  *  * QuaterPastEachHour");
  // or use different function prototype
  cronTab.insert (30, ANY, ANY, ANY, ANY, ANY, "EveryHalfMinute");


  // ...
}

void loop () {


  // 6️⃣ Periodically call nextRun (only if cronDaemon doesn't run in its own task)
  cronDaemon.nextRun ();


  // ...
}
