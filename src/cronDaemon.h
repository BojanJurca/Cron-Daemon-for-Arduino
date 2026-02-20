/*

  cronDaemon.h

  This file is part of Cron Daemon Arduino Library for ESP8266 and ESP32: https://github.com/BojanJurca/Cron-Daemon-for-Arduino


  March 12, 2026, Bojan Jurca

*/


#pragma once
#ifndef __CRON_DAEMON__
    #define __CRON_DAEMON__

    #ifdef ESP32
        #include <WiFi.h>
    #endif
    #ifdef ESP8266
        #include <ESP8266WiFi.h>
    #endif


    // TUNING PARAMETERS

    #define CRON_DAEMON_STACK_SIZE (8 * 1024)           // a good first estimate how to set this parameter would be to always leave at least 1 KB of cronDaemon stack unused 
    #define CRONTAB_MAX_ENTRIES 32                      // this defines the size of cron table - increase this number if you going to handle more cron events
    #define CRON_COMMAND_MAX_LENGTH 48                  // the number of characters in the longest cron command
    #define ANY 255                                     // byte value that corresponds to * in cron table entries (should be >= 60 so it can be distinguished from seconds, minutes, ...)
    #define ETC_CRONTAB_MAX_SIZE (1 * 1024)             // 1 KB will usually do

    class cronTab_t {

        private:
            struct cronTabEntry_t {
                bool readFromFile;
                bool markForExecution;
                bool executed;
                uint8_t second;
                uint8_t minute;
                uint8_t hour;
                uint8_t day;
                uint8_t month;
                uint8_t day_of_week;
                char cronCommand [CRON_COMMAND_MAX_LENGTH + 1];
                time_t lastExecuted;
            } __cronTabEntry__ [CRONTAB_MAX_ENTRIES];

            int __cronTabSize__ = 0;

            #ifdef ESP32
                SemaphoreHandle_t __cronTabSemaphore__ = xSemaphoreCreateRecursiveMutex ();
            #endif

        public:
            void lock ();
            void unlock ();

            bool insert (uint8_t second, uint8_t minute, uint8_t hour,
                         uint8_t day, uint8_t month, uint8_t day_of_week,
                         const char *cronCommand, bool readFromFile = false);

            bool insert (const char *cronTabLine, bool readFromFile = false);

            int remove (const char *cronCommand);

            inline int size () { return __cronTabSize__; }

            inline cronTabEntry_t &operator [] (int i) { return __cronTabEntry__ [i]; }
    };

    extern cronTab_t cronTab;


    class cronDaemon_t {

        private:
            void (*__cronHandlerCallback__) (const char *cronCommand) = NULL;
            bool __runDaemonInItsOwnTask__ = false;

            time_t __previousRun__ = 0;

            unsigned long __lastMinuteCheck__ = 0;
            unsigned long __lastHourCheck__ = 0;
            unsigned long __lastDayCheck__ = 0;

            void __runCronDaemonTask__ ();

        public:
            cronDaemon_t (void (*cronHandlerCallback) (const char *cronCommand),
                          bool runCronDaemonInItsOwnTask = true);

            #ifdef __THREAD_SAFE_FS__

                // cronDaemon with /etc/crontab file
                cronDaemon_t (threadSafeFS::FS& fileSystem,
                              void (*cronHandlerCallback) (const char *cronCommand),
                              bool runCronDaemonInItsOwnTask = true
                             ) : __cronHandlerCallback__ (cronHandlerCallback) {

                    // create /etc/crontb file if it doesn't exist
                    if (!fileSystem.isFile ("/etc/crontab")) {
                        if (!fileSystem.isDirectory ("/etc"))
                            fileSystem.mkdir ("/etc");
                        Serial.printf ("[cronDaemon] creating default /etc/crontab\n");
                        bool created = false;
                        threadSafeFS::File f = fileSystem.open ("/etc/crontab", "w");
                        if (f) {
                            created = fprintf (f, "# scheduled tasks (in local time) - reboot for changes to take effect\r\n"
                                                  "#\r\n"
                                                  "# .------------------- second (0 - 59 or *)\r\n"
                                                  "# |  .---------------- minute (0 - 59 or *)\r\n"
                                                  "# |  |  .------------- hour (0 - 23 or *)\r\n"
                                                  "# |  |  |  .---------- day of month (1 - 31 or *)\r\n"
                                                  "# |  |  |  |  .------- month (1 - 12 or *)\r\n"
                                                  "# |  |  |  |  |  .---- day of week (0 - 7 or *; Sunday=0 and also 7)\r\n"
                                                  "# |  |  |  |  |  |\r\n"
                                                  "# *  *  *  *  *  * cronCommand to be executed\r\n"
                                                  "# * 15  *  *  *  * exampleThatRunsQuaterPastEachHour\r\n") > 0;
                                f.close ();
                        }
                        if (!created)
                            Serial.printf ("[cronDaemon] default /etc/crontab could not be created\n");
                    }

                    // read /etc/crontab file
                    char buffer [ETC_CRONTAB_MAX_SIZE] = "\n";
                    if (fileSystem.readConfiguration (buffer + 1, sizeof (buffer) - 3, "/etc/crontab")) {
                        strcat (buffer, "\n");
                        char *p, *q;
                        p = buffer + 1;
                        while (*p) {
                            if ((q = strstr (p, "\n"))) {
                                *q = 0;
                                if (*p) 
                                    cronTab.insert (p, true);
                                p = q + 1;
                            }
                        }
                    } else {
                        Serial.printf ("[cronDaemon] error reading /etc/crontab\n");
                    }

                    // run cronDaemon task
                    if (runCronDaemonInItsOwnTask)
                        __runCronDaemonTask__ ();
                }
            #endif

            void nextRun ();
    };

#endif
