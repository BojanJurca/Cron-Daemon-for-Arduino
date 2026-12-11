/*

  cronDaemon.cpp

  This file is part of Cron Daemon Arduino Library for ESP8266 and ESP32: https://github.com


  Dec 11, 2026, Bojan Jurca

*/


#include "cronDaemon.h"


// cronTab_t

void cronTab_t::lock () {
  #ifdef ESP32
      if (!__cronTabSemaphore__)
          __cronTabSemaphore__ = xSemaphoreCreateRecursiveMutex ();
      xSemaphoreTakeRecursive (__cronTabSemaphore__, portMAX_DELAY);
  #endif
}

void cronTab_t::unlock () {
  #ifdef ESP32
      if (__cronTabSemaphore__)
          xSemaphoreGiveRecursive (__cronTabSemaphore__);
  #endif
}

bool cronTab_t::insert (uint8_t second, uint8_t minute, uint8_t hour,
                        uint8_t day, uint8_t month, uint8_t day_of_week,
                        const char *cronCommand, bool readFromFile) {

    bool b = false;
    lock ();
      if (__cronTabSize__ < CRONTAB_MAX_ENTRIES - 1) {
          __cronTabEntry__ [__cronTabSize__] =
              {readFromFile, false, false, second, minute, hour, day, month, day_of_week, {}, 0};

          strncpy (__cronTabEntry__ [__cronTabSize__].cronCommand, cronCommand, CRON_COMMAND_MAX_LENGTH);
          __cronTabEntry__ [__cronTabSize__].cronCommand [CRON_COMMAND_MAX_LENGTH] = 0;
          __cronTabSize__++;
          b = true;
      }
    unlock ();

    if (!b)
        Serial.printf ("[cronDaemon.cpp,%u] cronTab is full\n", __LINE__);

    return b;
}

bool cronTab_t::insert (const char *cronTabLine, bool readFromFile) {
    if (!cronTabLine)
        return false;

    // skip leading whitespace
    while (*cronTabLine == ' ' || *cronTabLine == '\t')
        cronTabLine++;

    // silently ignore empty lines and comments
    if (!*cronTabLine || *cronTabLine == '#' || *cronTabLine == '\r' || *cronTabLine == '\n')
        return false;

    char second [3], minute [3], hour [3], day [3], month [3], day_of_week [3], cronCommand [CRON_COMMAND_MAX_LENGTH + 1];

    if (sscanf (cronTabLine, "%2s %2s %2s %2s %2s %2s %48s", second, minute, hour, day, month, day_of_week, cronCommand) != 7) {
        Serial.printf ("[cronDaemon.cpp,%u] invalid cronTabLine: %s\n", __LINE__, cronTabLine);
        return false;
    }

    int8_t se = strcmp (second, "*") ? atoi (second) : ANY;
    int8_t mi = strcmp (minute, "*") ? atoi (minute) : ANY;
    int8_t hr = strcmp (hour, "*") ? atoi (hour) : ANY;
    int8_t dm = strcmp (day, "*") ? atoi (day) : ANY;
    int8_t mn = strcmp (month, "*") ? atoi (month) : ANY;
    int8_t dw = strcmp (day_of_week, "*") ? atoi (day_of_week) : ANY;

    if ((!se && *second != '0') || se > 59) { Serial.printf ("[cronDaemon.cpp,%u] invalid second: %s\n", __LINE__, second); return false; }
    if ((!mi && *minute != '0') || mi > 59) { Serial.printf ("[cronDaemon.cpp,%u] invalid minute: %s\n", __LINE__, minute); return false; }
    if ((!hr && *hour != '0') || hr > 23)   { Serial.printf ("[cronDaemon.cpp,%u] invalid hour: %s\n", __LINE__, hour); return false; }
    if (!dm || dm > 31)                     { Serial.printf ("[cronDaemon.cpp,%u] invalid day: %s\n", __LINE__, day); return false; }
    if (!mn || mn > 12)                     { Serial.printf ("[cronDaemon.cpp,%u] invalid month: %s\n", __LINE__, month); return false; }
    if ((!dw && *day_of_week != '0') || dw > 7) {
        Serial.printf ("[cronDaemon.cpp,%u] invalid day of week: %s\n", __LINE__, day_of_week);
        return false;
    }

    if (!*cronCommand) {
        Serial.printf ("[cronDaemon.cpp,%u] missing cron command\n", __LINE__);
        return false;
    }

    return insert (se, mi, hr, dm, mn, dw, cronCommand, readFromFile);
}

int cronTab_t::remove (const char *cronCommand) {
    int cnt = 0;
    lock ();
      int i = 0;

      while (i < __cronTabSize__) {
          if (!strcmp (__cronTabEntry__ [i].cronCommand, cronCommand)) {
              for (int j = i; j < __cronTabSize__ - 1; j++)
                  __cronTabEntry__ [j] = __cronTabEntry__ [j + 1];

              __cronTabSize__--;
              cnt++;
          } else {
              i++;
          }
      }
    unlock ();

    if (!cnt)
        Serial.printf ("[cronDaemon.cpp,%u] remove: cronCommand not found: %s\n", __LINE__, cronCommand);

    return cnt;
}

cronTab_t cronTab;


// cronDaemon_t

cronDaemon_t::cronDaemon_t (void (*cronHandlerCallback) (const char *),
                            bool runCronDaemonInItsOwnTask)
    : __cronHandlerCallback__ (cronHandlerCallback) {

    if (runCronDaemonInItsOwnTask)
        __runCronDaemonTask__ ();
}

void cronDaemon_t::__runCronDaemonTask__ () {
  #ifdef ESP32
      #define tskNORMAL_PRIORITY (tskIDLE_PRIORITY + 1)
      if (pdPASS != xTaskCreate (
              [] (void *thisInstance) {
                  while (true) {
                      delay (100);
                      ((cronDaemon_t *) thisInstance)->nextRun ();
                  }
              },
              "cronDaemon", CRON_DAEMON_STACK_SIZE, this, tskNORMAL_PRIORITY, NULL))
          Serial.printf ("[cronDaemon.cpp,%u] could not start cronDaemon task\n", __LINE__);
  #else
      Serial.printf ("[cronDaemon.cpp,%u] cronDaemon can run in its own task only on ESP32\n", __LINE__);
  #endif
}

void cronDaemon_t::nextRun () {
    if (!__cronHandlerCallback__)
        return;

    // periodic triggers
    if (millis () - __lastMinuteCheck__ >= 60000) {
        __lastMinuteCheck__ = millis ();
        __cronHandlerCallback__ ("ONCE A MINUTE");
    }
    if (millis () - __lastHourCheck__ >= 3600000) {
        __lastHourCheck__ = millis ();
        __cronHandlerCallback__ ("ONCE AN HOUR");
    }
    if (millis () - __lastDayCheck__ >= 86400000) {
        __lastDayCheck__ = millis ();
        __cronHandlerCallback__ ("ONCE A DAY");
    }

    time_t now = time (NULL);
    if (now < 1600000000)
        return;

    if (__previousRun__) {
        for (time_t l = __previousRun__ + 1; l <= now; l++) {
            struct tm slt;
            localtime_r (&l, &slt);

            cronTab.lock ();

              for (int i = 0; i < cronTab.size (); i++) {
                  auto &e = cronTab [i];

                  if ((e.second == ANY || e.second == slt.tm_sec) &&
                      (e.minute == ANY || e.minute == slt.tm_min) &&
                      (e.hour == ANY || e.hour == slt.tm_hour) &&
                      (e.day == ANY || e.day == slt.tm_mday) &&
                      (e.month == ANY || e.month == slt.tm_mon + 1) &&
                      (e.day_of_week == ANY || e.day_of_week == slt.tm_wday || e.day_of_week == slt.tm_wday + 7)) {

                      if (!e.executed)
                          e.markForExecution = true;

                  } else {
                      e.executed = false;
                  }
              }

              int execCnt = 1;
              while (execCnt) {
                  execCnt = 0;
                  int i = 0;
                  while (i < cronTab.size ()) {
                      auto &e = cronTab [i];

                      if (e.markForExecution) {
                          e.executed = true;
                          e.lastExecuted = now;
                          e.markForExecution = false;

                          int prevSize = cronTab.size ();
                          __cronHandlerCallback__ (e.cronCommand);
                          execCnt++;
                          delay (10);

                          // if callback removed entries from cronTab, re-check current index
                          if (cronTab.size () < prevSize)
                              continue;
                      }
                      i++;
                  }
              }

            cronTab.unlock ();
        }
    }

    __previousRun__ = now;

    #ifdef ESP32
        static UBaseType_t lastHighWaterMark = CRON_DAEMON_STACK_SIZE;
        UBaseType_t highWaterMark = uxTaskGetStackHighWaterMark (NULL);
        if (lastHighWaterMark > highWaterMark) {
            Serial.printf ("[cronDaemon.cpp,%u] new stack high water mark reached: %u B not used\n", __LINE__, highWaterMark);
            lastHighWaterMark = highWaterMark;
        }
    #endif
}