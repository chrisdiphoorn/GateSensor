#include <Semaphore.h>                            // Required for Multi CPU xTasks
#include <SNMP_Agent.h>

// SNMPv2-MIB
// Setup SNMP (udp 161)
// snmpwalk -r:192.168.20.49 -v:2c -os:.1.3.6.1.2.1.1.1 -op:.1.3.6.1.2.1.1.9 -c:"public" -t:10

SNMPAgent snmp = SNMPAgent("public", "private");

const char* oidSysDescr = ".1.3.6.1.2.1.1.1.0";            // OctetString SysDescr
const char* oidSysObjectID = ".1.3.6.1.2.1.1.2.0";         // OctetString SysObjectID
const char* oidSysUptime = ".1.3.6.1.2.1.1.3.0";           // TimeTicks sysUptime (hundredths of seconds) Management interface restart
const char* oidSysContact = ".1.3.6.1.2.1.1.4.0";          // OctetString SysContact
const char* oidSysName = ".1.3.6.1.2.1.1.5.0";             // OctetString SysName
const char* oidSysLocation = ".1.3.6.1.2.1.1.6.0";         // OctetString SysLocation
const char* oidSysServices = ".1.3.6.1.2.1.1.7.0";         // Integer sysServices
const char* oidSysCPU = ".1.3.6.1.2.1.25.3.3.1.2";         // hrProcessorLoad
const char* oidhrSystemUptime = ".1.3.6.1.2.1.25.1.1.0";   // Time since last system reboot
const char* oidhrSystemDate = ".1.3.6.1.2.1.25.1.2.0";     // An alternative to sysUpTime that usually persists if the SNMP daemon restarts.
const char* oiddocsDevDateTime = ".1.3.6.1.2.1.69.1.1.2";  //'1970-1-1,0:0:0.0' DateAndTime - Provides the current date/time, including timezone, according to the device, or time since boot if not set.

// Using a sneaky location just to get SNMP values working..
const char* oidGateLastTimeToOpen = ".1.3.6.1.2.1.11.1";
const char* oidGateMinTimeToOpen = ".1.3.6.1.2.1.11.2";
const char* oidGateMaxTimeToOpen = ".1.3.6.1.2.1.11.3";
const char* oidGateLastTimeToClose = ".1.3.6.1.2.1.11.4";
const char* oidGateMinTimeToClose = ".1.3.6.1.2.1.11.5";
const char* oidGateMaxTimeToClose = ".1.3.6.1.2.1.11.6";
const char* oidtemperature = ".1.3.6.1.2.1.11.7";
const char* oidhumidity = ".1.3.6.1.2.1.11.8";
const char* oidpressure = ".1.3.6.1.2.1.11.9";

const char* oidFreeHeap = ".1.3.6.1.4.1.9999.1.1";
const char* oidFreeBlock = ".1.3.6.1.4.1.9999.1.2";

// HOST-RESOURCES.MIB
// host	1.3.6.1.2.1.25
// hrSystem hrSystem	1.3.6.1.2.1.25.1
// hrSystemUptime hrSystemUptime	1.3.6.1.2.1.25.1.1
// hrSystemDate hrSystemDate	1.3.6.1.2.1.25.1.2
// hrSystemInitialLoadDevice hrSystemInitialLoadDevice	1.3.6.1.2.1.25.1.3
// hrSystemInitialLoadParameters hrSystemInitialLoadParameters	1.3.6.1.2.1.25.1.4
// hrSystemNumUsers hrSystemNumUsers	1.3.6.1.2.1.25.1.5
// hrSystemProcesses hrSystemProcesses	1.3.6.1.2.1.25.1.6
// hrSystemMaxProcesses hrSystemMaxProcesses	1.3.6.1.2.1.25.1.7

// hrProcessorTable	1.3.6.1.2.1.25.3.3
// hrProcessorEntry hrProcessorEntry	1.3.6.1.2.1.25.3.3.1
// hrProcessorFrwID hrProcessorFrwID	1.3.6.1.2.1.25.3.3.1.1
// hrProcessorLoad hrProcessorLoad	1.3.6.1.2.1.25.3.3.1.2

// 1 Min Load .1.3.6.1.4.1.2021.10.1.3.1
// 5 Minute Load: .1.3.6.1.4.1.2021.10.1.3.2
// 15 Minute Load: .1.3.6.1.4.1.2021.10.1.3.3
// Percentage of User CPU: .1.3.6.1.4.1.2021.11.9.0


std::string sysDescr = "ESP32 GateSensor By C.Diphoorn (2026)";
std::string sysObjectID = "";  // OID for additional specific device information

char sysNameValue[255];
char* sysName = sysNameValue;
char sysContactValue[255];
char* sysContact = sysContactValue;
char sysLocationValue[255];
char* sysLocation = sysLocationValue;

static const unsigned long SNMP_UPDATE_INTERVAL = 5000;  // SNMP Updatetime in ms = 5 Seconds
static unsigned long lastSNMPUpdateTime = 0;

const std::string getSNMPSystemDate() {

  time_t epochTime = time(NULL);
  struct tm timeinfo;
  localtime_r(&epochTime, &timeinfo);

  char snmpDate[8];
  uint16_t year = timeinfo.tm_year + 1900;

  snmpDate[0] = (year >> 8) & 0xFF;   // Year MSB
  snmpDate[1] = year & 0xFF;          // Year LSB
  snmpDate[2] = timeinfo.tm_mon + 1;  // Month (1-12)
  snmpDate[3] = timeinfo.tm_mday;     // Day (1-31)
  snmpDate[4] = timeinfo.tm_hour;     // Hour (0-23)
  snmpDate[5] = timeinfo.tm_min;      // Minutes (0-59)
  snmpDate[6] = timeinfo.tm_sec;      // Seconds (0-60)
  snmpDate[7] = 0x00;                 // Deci-seconds (0)

  return std::string(snmpDate, 8);
};

int getSNMPUptime() {
  // millis() returns milliseconds; divide by 10 to get 1/100ths of a second
  // This will roll over after ~497 days, which is standard for 32-bit SNMP TimeTicks
  return (int)(millis() / 10);
};

// Function to return the Date and Time as a String EG: Sun 22 Feb 2026 08:37:00
char* snmpDateTime() {
  time_t epochTime = time(NULL);
  struct tm timeinfo;

  localtime_r(&epochTime, &timeinfo);

  static char timeValue[32];
  strftime(timeValue, sizeof(timeValue), "%a %d %b %Y %H:%M:%S", &timeinfo);

  return timeValue;
}

