// GateSensor
// Version 1.4.6 By Chris Diphoorn April 2026
//
// 1.0.0 Using interrupts to detect hall switch changes
// 1.0.1 Converted Strings varioable to Chars
// 1.1.0 Moved SNMP off to CPU 0
// 1.1.0 Using Async Events to push data to client browser
// 1.2.0 Added gatedisplay2
// 1.2.1 Added gatedisplay3, gatedisplay4
// 1.2.2 Added gatedisplay as array instead of individual variables
// 1.2.3 Added Smart Switch and request debug information. Added to admin preferences as well.
// 1.2.4 Added Box Alarm.
//       Now using AES encryption and Base64 for Device token information.
//       Added XUID token used in a bearer authorisation.
// 1.2.5 Streamlined main loop of activities, so things dont look like they are bogged down when resonses are need to be made quickly to devices.
// 1.2.6 Fixed reregister conversation
// 1.3.1 Re Implemented Pingms (Added 2 public values to the mnain library) - Reverted changes as they did not solve any problems.
// 1.3.2 Moved RequestQueue to a deque faster than vector
// 1.3.4 Migrated MDNS to its own non blocking queue, Migrated PING to its own non blocking queue
// 1.4.4 Mutexes updated and Tested to ensure the ESP32 does not crash due to HEAP violations when Multi CPU processes access same memory space.
// 1.4.5 Cleaned up chardisplayhostX and migrated code to use array ensead of explicit definitions
// 1.4.6 Using faster mDNS query that is targeting the hostname rather than returning a list of hostnames.
// 1.4.7 Upgraded to support ESP32S3 Dev as more memory available.
// 1.4.8 Fixed up Javascript issues on / and /admin pages
// 1.4.9 Cleaned up Code Comments
// 1.5.0 Updated Async TCP to 3.5.0, ESP Async WebServer to 3.12.0

// ESP32 DevKitC-1 Module - Dual-core Xtensa LX7 at 240 MHz
// Arduino IDE 2.x Settings for ESP32
// https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#overview
//
// USB CDC On Boot: Disabled
// ESP32 Dev Module (ESP32 DevKit-C)
// Flash Size: 8MB (16Mb)
// Partition Scheme: 4M Flash (3M APP/9.9M FATFS) or "Huge APP"
// PSRAM: disabled
// Events run on CORE 0
// Arduino runs on CORE 1
// Partition Scheme: 4Mb Flash
// Upload Speed: 921600 , 512000
// COMxx: ""

// ESP32S3 DevKit Module - Dual-core Xtensa LX7 at 240 MHz
// Arduino IDE 2.x Settings for ESP32-S3
// https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#overview
//
// USB CDC On Boot: Enabled (for debugging via USB)
// ESP32S3 Dev Module (ESP32 S3-WROOM-1 N16R8)
// Flash Size: 16MB (128Mb)
// Partition Scheme: 16M Flash (3M APP/9.9M FATFS) or "Huge APP"
// PSRAM: OPI PSRAM (for modules with 8MB PSRAM)
// Events run on CORE 0
// Arduino runs on CORE 1
// Partition Scheme: 16mb Flash
// Upload Speed: 921600 
// COMxx: ESP32 Family Device, Ozobot DRVkit


/*
    ESP32 Gate Sensor v x.x.x
    Connects to WIFI - Can specify Fixed IP if desired.
    SetupWifi and MDNS using Hostname 
    Uses MDNS query to look for other sensors.
    Creates WEB server on Port 80
    Has a Web slider button which can be selected to switch the gate open or closed.
    Has password protected admin web portal so long-term settings can be made and system can also be rebooted manually.
    Uses Web requests to create actions to open and close gate
    Connects to gatedisplay to update the status.
    Has 3 Hall Switches. Gate OPEN, gate Closed, Box Open
    Has a relay connected to activate the gate switch to make gate open or close.
    Records timings EG: MaxOpen, Max Close, Min Open, Min Close, to see if gate has actually closed or opened in a specific time, and not stopped for some reason?
    Creates Log file to output actions and timings so you can see some history in web portal.
*/

/* mDNS Network Setup 
Problem: Packets broadcast flawlessly from the ESP32 AP, but drop when traversing the STA network link.
Solution: Log into your network router's administration page and disable IGMP Snooping,  or explicitly enable Multicast Forwarding / Multicast Relay.
*/

#define configGENERATE_RUN_TIME_STATS        1
#define configUSE_STATS_FORMATTING_FUNCTIONS 1

// Import required libraries
#include <Arduino.h>                              // Required if you are using the String class (to use .c_str()
#include <stdlib.h>
#include <esp_system.h>                           // Required for esp_random() in ESP-IDF
#include "esp_random.h"

#include <Semaphore.h>                            // Required for Multi CPU xTasks
#include <ctype.h>

#include <AsyncTCP.h>                             // Use TCP Async Requests
#include "AsyncUDP.h"                             // Use for NTP, PingPong
#include <ESPAsyncWebServer.h>                    // Fast non blocking Async Webserver

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>                              // Use UDP its faster than TCP
#include <ESPmDNS.h>                              // Use mDNS so the device can advertise itself on the network
#include <NetworkClient.h>
//#include <WiFiClientSecure.h>                   // REQUIRED FOR HTTPS Unsupported in this device

#include <ESP32Ping.h>                            // Required for Pinging the Gateway Router (has Ping.pingMs)
#include <DNSServer.h>

#include "time.h"
#include <NTPClient.h>
#include <ESP32Time.h>
#include <Timezone.h>

#include "Base64.h"                               // We need to create and read Base64 Strings
#include <vector>                                 // Used to generate uniquie web sessions
#include <algorithm>                              // 
#include <map>                                    //
#include <unordered_map>
#include <string>
#include <string_view>

#include "crypt.h"                                // AES128 encryption / decryption routines for tokens

#include "bitmap.h"                               // Serve Bitmaps from Memory
#include "favicon.h"                              // FavIcon Image Data -(Served from Memory)
#include "html.h"                                 // CSS, HTML and Javascript for the Web Portal
#include "admin.h"                                // CSS, HTML and Javascript for the Web Admin Portal
#include "timezones.h"                            // A List of all the TimeZones

#include <EEPROM.h>
#include <Preferences.h>                          // So we can save and read from Non Volitile Ram
#include "esp_chip_info.h"                        // Access to ESP CPU Info
#include "esp_flash.h"                            // Access to ESP FLASH Info

#include <esp_system.h>
#include "esp_sntp.h"                             // Essential for sntp_get_sync_status()

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

#include <Ticker.h>
Ticker scheduler;                                 // A Scheduler to perfom some actions at a set time of the day.

#include <mutexguard.h>                           // FreeRTOSRAIILock using SemaphoreHandle_t to ensure that memory is not corrupted if Async or Multi GPU funcftions are called

Adafruit_BME280 bme;                              // Configure an I2C Temp Sensor
#define BME_PIN1 21
#define BME_PIN2 22

#define MAX_SESSIONS 10                           // Max Unique User Web Connections to this device
#define MAX_DEVICES 20                            // Max Unique Devices to talk to
#define TOKEN_SIZE 11                             // 10 chars + null terminator
#define IP_CHAR 40                                // IPv6 = ffff:ffff:ffff:ffff:ffff:ffff:255.255.255.255 8 groups of 4 hex digits (32 hex digits + 3 periods + 6 colons) = 39 characters.

struct mDNSJob {
    char hostname[27];
};

// The Device Register is device that is capable of communicating with this device
struct DeviceRegister {                           
  
  bool active = false;                                // If not active, then this device slot can be used!

  char token[TOKEN_SIZE];
  char ip[IP_CHAR];
  
  char hostname[27];
  char hostnamelocal[33];
  char type[16];                                      // display, gateway, camera, led
  int8_t dBm = 0;

  bool monitored = false;                             // Only Worry about monitored devices
  bool failed = false;                                // Failed Devices are then searched for in the network  
  bool dead = false;                                  // Cant Find it on the network again.
  bool unstable = false;                              // Deemed network connection is bad
  //uint8_t pingsSent = 0;                              // Ping Pong
  uint8_t pingsFailures = 0;                          // Number of Failures in last Ping

  unsigned long lastRecoveryAttempt = 0;              // Timestamp of last mDNS search
  unsigned long nextRecoveryAllowed = 0;              // Timestamp for mDNS
  bool isRegistering = false;                         // Prevents duplicate triggers during jitter/delay
  bool mDNSTaskRunning = false;                       // mDNS is currently running or not.

  float packetLossPercent = 0;
  float lastLatency = 0;                              // Keeps Track of the Last latency value.
  float avgLatency = 0;
  float latencyHistory[5];                            // Fixed array for 5 checks
  int historyIdx = 0;                                 // History Position 
  int failCount = 0;                                  // How many Pings Failed - (NumPings is max)
  unsigned long lastRegistrationTime = 0;             // Stores the millis() timestamp of its last success
  unsigned long registeringSince = 0;                 // Keep track of device Registration Failures
};
std::vector<DeviceRegister*> active_devices;

struct TransparentStringHash {
    using is_transparent = void; // Enables heterogeneous lookup capability

    // Hash overrides for different string types
    size_t operator()(std::string_view sv) const { return std::hash<std::string_view>{}(sv); }
    size_t operator()(const std::string& s) const { return std::hash<std::string>{}(s); }
    size_t operator()(const char* s) const { return std::hash<std::string_view>{}(s); }
};


// Shadow Index: Maps a hostname string directly to its index slot inside active_devices
//std::unordered_map<std::string, size_t> device_index_map;
//std::unordered_map<std::string, DeviceRegister*> device_lookup_map;
std::unordered_map<std::string, DeviceRegister*, TransparentStringHash, std::equal_to<>> device_lookup_map;   // Now Using 'TransparentStringHash'
std::unordered_map<std::string, DeviceRegister*, TransparentStringHash, std::equal_to<>> ip_lookup_map;       // Now Using 'TransparentStringHash'

// The RequestQueue is to provide the ability only run one request transaction every loop cycle (slows things down a little and allows async requests to be processeed intime)
struct RequestQueue {
  char ip[IP_CHAR];                                   // IP to send the action request to
  char hostname[27];                                  // Device Hostname
  char request[20];                                   // Name of the Action to send.
  char message[32];
  uint16_t clientPort;
  unsigned int position;                              // Queue Position Number
};
std::deque<RequestQueue> request_queue;
const size_t MAX_QUEUE_SIZE = 40;                     // Set your maximum allowed limit

unsigned long lastHourlySync = 0;
unsigned long nextSyncInterval = 3600000;             // Start with exactly 1 hour

volatile int8_t masterDBM = 0;

// Keep Track of the memory 
uint32_t totalHeapBytes = 0;
uint32_t maxBlockBytes = 0;

#include "snmp.h"

// TCP Async Settings, Stack Size can be increased if there is enough free heap, to enable it to do a bit more concurrently
#define CONFIG_ASYNC_TCP_MAX_ACK_TIME 5000        // (keep default)
#define CONFIG_ASYNC_TCP_PRIORITY 10              // (keep default)
#define CONFIG_ASYNC_TCP_QUEUE_SIZE 64            // (keep default)
#define CONFIG_ASYNC_TCP_RUNNING_CORE 0           // force async_tcp task to be on a core (default is any core -1) (Arduino IDE sets Default Core as 1)
#define CONFIG_ASYNC_TCP_STACK_SIZE 4096          // reduce the stack size (default is 4096 Bytes for ESP32)

const size_t LOW_HEAP_REBOOT_THRESHOLD = 18000; // bytes — tune based on observed transient costs

bool resetNVS = false;                            // Set this true if a new parameter needs to be set. (Boot, then chanage back to false)
                                                  // Set this to false after the device has been initalized. Set to true to force the default settings to be saved to NVS memory (and will reboot).

bool enableBME280 = true;                         // Set False if you dont want to have the BME280 running?
const bool enableSNMP = true;                     // Enable or Disable SNMP - turn it off if you do not need to use this function.

char ssid[32] = "The Avengers";                   //  The Default Wifi SSDI
char ssidpsk[64] = "0053AD92FC";                  //  the Default Wifi PSK

char deviceHostName[27] = "GateSensor";           // EG: GateSensor | The name of this sensor [must be able to have a null char at the end of it '\0']
#define WEB_PORT 80                               // Port 80 Default for http (https is currently NOT supported)

char NTPServer[32] = "au.pool.ntp.org";           // NTP Server closest to your country or global use "pool.ntp.org"
char timezoneName[48] = "Australia/Brisbane";     // the IANA zone name, e.g. "Australia/Brisbane"
char myTimeZone[64] = "AEST-10";                  // the derived POSIX rule, applied via configTzTime()

bool syncSuccess = false;                         // If False then the NTP Server has not synced

// Default Names assigned if the device is Reset.
char defaultHostDisplay[8][27] = {
    "",             // Index 0
    "GateDisplay1", // Index 1
    "GateDisplay2", // Index 2
    "", // Index 3
    "", // Index 4
    "", // Index 5
    "", // Index 6
    "", // Index 7
};

char defaultHostCamera[27] = "";        // The name of the camera sensor (we will find its IP Address via mDNS)
char defaultHostLED[27] = "";        // The name of the camera sensor (we will find its IP Address via mDNS)

char defaultUserName[32] = "admin";               // Username for the admin access (Set to blank after NVS has been updated)
char defaultUserPassword[32] = "admin";           // Password for the admin access (Set to blank after NVS has been updated)

bool useDHCP = true;
bool enableIPv6 = false;                          // This function has not been tested.

// Default Static IP address Details
// If useDHCP is false then you must set and use these network details.
// If useDHCP is true then these values will be overriden after a sucessfull Wifi Connection
IPAddress local_IP(192, 168, 0, 10);

// Default Gateway IP address - otherwise DHCP will handle this.
IPAddress gateway_IP(192, 168, 0, 1);

// Default Subnet Mask - otherwise DHCP will handle this.
IPAddress subnet_IP(255, 255, 255, 0);

// Default Primary and Secondary DNS servers (Optional - DHCP should handle this)
IPAddress primaryDNS(1, 1, 1, 1);    //Google DNS
IPAddress secondaryDNS(8, 8, 8, 8);  //Google DNS

// Unused at this point in time for ths current version.
// Australia Eastern Time Zone (Sydney, Melbourne, Brisbane - No Daylight Savings, so use same entry)
// TimeChangeRule aEDT = {"AEDT", First, Sun, Oct, 2, 660};    // UTC + 11 hours
// TimeChangeRule aEST = {"AEST", First, Sun, Apr, 3, 600};      // UTC + 10 hours
// Timezone ausET(aEST, aEST);
// const char* time_zone = "AEST-10";

// Manually Set the IP addresses for any Display Devices
IPAddress display_IPs[9] = {
    IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0),
    IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0)
};

IPAddress camera_IP(0, 0, 0, 0);                // Manually Set the Cameras IP. If not Set it will be checked later using MDNS query
IPAddress led_IP(0, 0, 0, 0);                   // Manually Set the LED IP.  If not Set it will be checked later using MDNS query

// 2.4 GHz Operational thresholds
const int32_t RSSI_BEST    = -30;
const int32_t RSSI_MID     = -75;     // Small packets hold stability longer than large ones
const int32_t RSSI_WORST   = -90;

// Ping ranges tailored for small payloads (low airtime requirement)
const int32_t PING_BEST    = 10;              // Fast, lightweight local frame transmission
const int32_t PING_MID     = 30;              // Moderate contention/retransmissions
const int32_t PING_WORST   = 200;             // Maximum delay under heavy packet loss before drop (System will reboot if this is detected in ping)

int numPings = 3;                             // Default - Raise a little more for a more reliable response. Set to 0 to Disable Pinging.
bool monitorGateway = true;                   // If Enabled will Ping the gateway and keep track of average latency. Used for Debugging Netwoking / Wifi issues.

bool useSmartSwitch = true;                   // Smart Switch tries to detect if gate is opening or closing and EG: If Moving:  1 Switch Stops, and 1 Switch Starts in opposite Direction.
//#define ENABLE_2GATES                       // If the Gate has 2 motorrised gates then you will need to undefine this, and setup their pins.

const uint8_t MAX_FAILED_ATTEMPTS = 2;        // IP Address are blocked after these attempts

// ********************************************************************************************************************************************************************************************
// * Dont modify anything from here onwards
// ********************************************************************************************************************************************************************************************

const char versionID[10] = "1.5.0";                   // The Version may be used to update and preference values in later versions from one version to a newer version.
char savedVersionID[10] = {0};

#define XDUID "cc71e533-87d8-4dbf-b0de-3a36d12bb833"  // This identifier is used to ensure that all devices are allowed to communicate. Must be the same number for all devices on the network.

char lastBootResult[32] = {0};
char wifiHostName[33] = {0};                          // gatesensor.local

char charhostdisplay[9][27] = {0};                    // GateDisplay1
char charhostdisplaylocal[9][33] = {0};               // GateDisplay1.local

char charhostcamera[27] = {0};                        // GateCamera
char charhostcameralocal[33] = {0};                   // GateCamera.local
char deviceHostNameLower[27] = {0};                   // gatesensor | Passed on to Devices during registration. Informing them of the registras hostname.
char charhostled[27] = {0};                           // gateLED
char charhostledlocal[33] = {0};                      // gateLED.local

char actionGateOpen[21] = {0};
char actionGateOpenOption[21] = {0};
char actionGateOpenHost[33] = {0};

char actionGateClosed[21] = {0};
char actionGateClosedOption[21] = {0};
char actionGateClosedHost[33] = {0};

char actionGateOpenFull[21] = {0};
char actionGateOpenFullOption[21] = {0};
char actionGateOpenFullHost[33] = {0};

char actionGateStopped[21] = {0};
char actionGateStoppedOption[21] = {0};
char actionGateStoppedHost[33] = {0};

IPAddress local_IPv6;

unsigned long lastGlobalPing = 0;
const unsigned long PING_INTERVAL = 600000;     // 10 minutes (10 * 60 * 1000)

volatile bool isAsyncClientBusy = false;        // Ensures that Queued tasks dont hammer the Async send Requests

// Setup NTP using UDP Wifi
WiFiUDP ntpUDP;

int8_t dBm = 0;                                 // The devices current Wifi connection condition

// Used for Outputing Extra debugging messages
bool debugSystem          = true;               // Logs Messages like Relays, Time, Schedule ...
bool debugRequests        = true;               // Adds extra info into the log messages about the request
bool debugSentRequests    = true;              // Adds extra info about sent Messages
bool debugRequestParams   = true;              // Used to Show the parameters and values returned in requests 
bool debugTokens          = false;             // Adds extra info about Tokens
bool debugMDNS            = true;              // Adds extra info about mDNS Searches
bool debugQueue           = true;              // Show Queue Debug Messages for Adding and running queues
bool debugMemory          = true;               // Show Queue Debug Messages for Adding and running queues
bool debugLED             = true;               // Show Queue Debug Messages for Adding and running queues

bool debugPing            = true;               // Adds extra info about Pings and Pongs
bool enablePing           = false;              // Enables Network checking for devices. Records latency and wifi connectivity - (Is true if NumPings > 0)

bool enableFirewall       = false;              // Set False if you dont want to have the device block Addreses 
bool enableThrash         = true;               // Set False if you dont want to have the device block fast messages from ip Addresses

#include "limiter.h"                            // Firewall, ThreadSafeRateLimiter Maybe try the Asyc Limiter?

const unsigned long timeoutMDNS = 3000;         // Define timeout time in milliseconds (example: 2000ms = 2s)
const size_t resultsMDNS = 20;                  // Maximum number of devices that can be pickedup in a mDNS search query.
bool enabledMDNS = false;                       // If False , then the workerqueue wont run. Is turned on with enableMDNS();

const bool display24HourTime = false;

// Used for Wifi Reconnections
unsigned long previousWiFiMillis = 0;
unsigned long WiFiInterval = 30000;             // If Disconnected Check Wifi Status every 30 Secs and reconnect.

// Used for Memory Heap Evaluation
unsigned long previousMemoryMillis = 0;
unsigned long MemoryInterval = 120000;          // Log memory Fragmenmtation every 2 mins

int8_t gatewaydBm = 0;
bool gatewayAlive = false;

//***************************************************************************************************
//* Hall Switches for Gate Open, Closed, BoxLid Open                                                *
//***************************************************************************************************
const int openGateSwitchPin = 2;                  // GPIO pin for the Open reed switch for Gate 1
const int closedGateSwitchPin = 4;                // GPIO pin for the Closed reed switch for Gate 1
#ifdef ENABLE_2GATES
const int openGate2SwitchPin = 0;                 // GPIO pin for the Open reed switch for Gate 2
const int closedGate2SwitchPin = 0;               // GPIO pin for the Closed reed switch for Gate 2
#endif

const int closedBoxSwitchPin = 5;                 // GPIO pin for the Closed reed switch for

const int gateRelaySwitchPin = 12;                // GPIO pin for the Normally Open Relay
const int gateRelayDuration = 800;                // Time in MS in between presses

const unsigned long gatePauseDuration = 4000;     // Milliseconds to wait until gate is physically stopped before changing direction.

const unsigned long BUTTON_PRESS_COOLDOWN_MS = 2000;
static unsigned long lastButtonPressTime = 0;

bool gateStopped = false;                         // Has the Gate Stopped? (This is a guess really)

// The volatile keyword instructs the compiler not to optimize or cache the variable's value, ensuring that the most recent value is always read from or written to main memory.
volatile bool openGateStateChanged = true;
volatile bool closedGateStateChanged = true;

#ifdef ENABLE_2GATES
volatile bool openGate2StateChanged = true;
volatile bool closedGate2StateChanged = true;
#endif

bool openGateLastState = LOW;     // Initialize with a default state
bool closedGateLastState = LOW;   // Initialize with a default state
bool closedBoxLastState = LOW;    // Initialize with a default state

#ifdef ENABLE_2GATES
bool openGate2LastState = LOW;    // Initialize with a default state
bool closedGate2LastState = LOW;  // Initialize with a default state
#endif

volatile bool closedBoxStateChanged = true;

// Special Debounce variables Recording Sensor accuracy.
const int bounceLogSize = 20;
volatile uint32_t openNumBounces = 0;
volatile uint32_t closedNumBounces = 0;
volatile uint32_t open2NumBounces = 0;
volatile uint32_t closed2NumBounces = 0;
volatile uint32_t boxNumBounces = 0;

uint32_t bounceOpenHistory[bounceLogSize];
uint32_t bounceCloseHistory[bounceLogSize];
uint32_t bounceOpen2History[bounceLogSize];
uint32_t bounceClose2History[bounceLogSize];
uint32_t bounceBoxHistory[bounceLogSize];

int historyOpenIndex = 0;
int historyClosedIndex = 0;
int historyBoxIndex = 0;

// Debouce the Hall Sensors Timers
uint32_t openLastDebounceTime = 0;
uint32_t closedLastDebounceTime = 0;
uint32_t closedBoxLastDebounce = 0;

// Milliseconds to Debounce the change this offer more accuracy.
const long debounceDelay = 50;

// These counters measure how long the gate takes to open close in milliseconds (maybe not as accurate as using microseconds)
uint32_t openingTime = 0;
uint32_t closingTime = 0;
uint32_t maxTimeToClose = 0;
uint32_t maxTimeToOpen = 0;
uint32_t minTimeToClose = 0;
uint32_t minTimeToOpen = 0;
uint32_t lastTimeToClose = 0;
uint32_t lastTimeToOpen = 0;
uint32_t calcTime = 0;

// Aditional MS Time added after each Sensor has detected a change to ensure gate has actually opened or closed. IE if have detec ted im closed, really is closed after this time
uint32_t extraOpeningTime = 300;
uint32_t extraClosingTime = 300;

// These counters set a Level for an Alert Message
unsigned long maxTimeToOpenAlarm = 120000;        // 2 mins - If gate is not detected Open after this time, then an alarm can be raised
unsigned long maxTimeToCloseAlarm = 120000;       // 2 mins - If gate is not decteced Closed after this time, then an alarm can be raised
bool checkAlert = false;                          // If this is true then the timings will be checked!

unsigned long maxBoxOpenAlarm = 240000;           //(4 mins) If delivery box lid is not closed after this time, then an alarm can be raised
bool checkBoxAlert = true;

static unsigned long boxOpenTime = 0;
static unsigned long maxBoxOpenTime = 0;

bool wasOpening = false;                          // Use after gate is stopped to determine what the next button press will do
bool wasClosing = false;                          // Use after gate is stopped to determine what the next button press will do

char charTimeToClose[10];
char charTimeToCloseMax[10];
char charTimeToCloseMin[10];
char charTimeToOpen[10];
char charTimeToOpenMax[10];
char charTimeToOpenMin[10];

char charTemperature[10];
char charPressure[10];
char charHumidity[10];

char* snmpTimeToClose = charTimeToClose;
char* snmpTimeToCloseMax = charTimeToCloseMax;
char* snmpTimeToCloseMin = charTimeToCloseMin;
char* snmpTimeToOpen = charTimeToOpen;
char* snmpTimeToOpenMax = charTimeToOpenMax;
char* snmpTimeToOpenMin = charTimeToOpenMin;
char* snmptemperature = charTemperature;
char* snmppressure = charPressure;
char* snmphumidity = charHumidity;

// Keep the last open of closed time
static char lastTimeClosed[10];
static char lastTimeOpened[10];
static char lastBoxClosed[10];
static char lastBoxOpened[10];


//***************************************************************************************************
//* BM280 Temperature, Humitidy, Pressure                                                           *
//***************************************************************************************************
const float tempOffset = -1.5;  // Only change this if your readings are consistently too high
volatile float temperature = 0;
volatile float humidity = 0;
volatile float pressure = 0;

hw_timer_t* tempTimer = NULL;
volatile bool tempTimerFlag = false;
void ARDUINO_ISR_ATTR onTimer() {
  tempTimerFlag = true;
}

WiFiUDP udp;

static SemaphoreHandle_t logMutex = NULL;     // Create a mutex lock handle for logging stability = Core Default
static QueueHandle_t espRequestQueue = NULL;
unsigned int nextQueueSlot = 0;                   // Queue ID Counter
static portMUX_TYPE queueSlotMux = portMUX_INITIALIZER_UNLOCKED;

static SemaphoreHandle_t devicesMutex = NULL;
static SemaphoreHandle_t sessionsMutex = NULL;
static SemaphoreHandle_t snmpMutex;                // Create a Mutex to look after the SNMP Task to a Core 0
static QueueHandle_t mDNSRecoveryQueue = NULL;

const size_t MAX_MDNS_QUEUE_SIZE = 20; // Maximum number of pending device recoveries allowed

// Function prototype for the single background worker
void permanentmDNSRecoveryWorker(void *pvParameters);
void backgroundQueueWorker(void* parameter);

float graphTemp[120];
float graphHumid[120];
float graphPressure[120];
int graphIndex = 0;

uint32_t sysUptime = 0;
int sysServices = 65;                                      // Physical and Application
uint64_t uptimeMillis();                                   // uptime function.

char testHTTPstatus[16] = {0};
char testHTTPsensor[16] = {0};

bool autoCloseTriggered = false;
static const unsigned long AUTOCLOSE_DELAY = 6000;
static unsigned long lastAutoCloseTime = 0;

IPAddress block_IP(0, 0, 0, 0);

/*
#define TOTAL_SAMPLES 48
#define INTERVAL_MS (30 * 60 * 1000) // 30 minutes in milliseconds
struct MemoryMetrics {
  uint32_t freeHeap;
  uint32_t largestBlock;
};// Circular Buffer State
  
MemoryMetrics dailyMemoryLog[TOTAL_SAMPLES];

int bufferMemoryHead = 0;   // Always points to the next write location
bool bufferMemoryFull = false; // Tracks if we have a complete 24-hour dataset yet
unsigned long lastLogMemoryTime = 0;

void logMemoryMetrics() {
  multi_heap_info_t info;
  heap_caps_get_info(&info, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); 

  dailyMemoryLog[bufferMemoryHead].freeHeap = info.total_free_bytes;
  dailyMemoryLog[bufferMemoryHead].largestBlock = info.largest_free_block;

  bufferMemoryHead++;// Wrap around to the start if we reach the end of the array
  if (bufferMemoryHead >= TOTAL_SAMPLES) {
    bufferMemoryHead = 0;
    bufferMemoryFull = true; // The buffer has now filled at least once
  }
}
*/

const char* getAsyncErrorDescription(int8_t error) {
  switch (error) {
    case 0: return "OK: No Error";
    case -1: return "ERR_MEM: Out of Memory";
    case -2: return "ERR_BUF: Buffer Error";
    case -3: return "ERR_TIMEOUT: Timeout";
    case -4: return "ERR_RTE: Routing Problem";
    case -5: return "ERR_INPROGRESS: Operation in progress";
    case -11: return "ERR_CONN: Not Connected";
    case -13: return "ERR_ABRT: Connection Aborted";
    case -14: return "ERR_RST: Connection Reset";
    case -15: return "ERR_CLSD: Connection Closed";
    case -55: return "ERR_DNS: Host not found / DNS Failure";
    default: return "Unknown Error";
  }
}

// Function to be executed by the interrupt
void IRAM_ATTR onOpenGateSwitchChange() {
  // Set the flag immediately when the state changes
  openGateStateChanged = true;
  openNumBounces++;
}

// Function to be executed by the interrupt
void IRAM_ATTR onClosedGateSwitchChange() {
  // Set the flag immediately when the state changes
  closedGateStateChanged = true;
  closedNumBounces++;
}

#ifdef ENABLE_2GATES
// Function to be executed by the interrupt
void IRAM_ATTR onOpenGate2SwitchChange() {
  // Set the flag immediately when the state changes
  openGate2StateChanged = true;
  open2NumBounces++;
}

// Function to be executed by the interrupt
void IRAM_ATTR onClosedGate2SwitchChange() {
  // Set the flag immediately when the state changes
  closedGate2StateChanged = true;
  closed2NumBounces++;
}
#endif

// Function to be executed by the interrupt
void IRAM_ATTR onClosedBoxSwitchChange() {
  // Set the flag immediately when the state changes
  closedBoxStateChanged = true;
  boxNumBounces++;
}

// Store the Log Messages
#define LOG_MSG_MAX_LEN 256  // Max characters per log message
#define LOG_BUFFER_SIZE 100  // Number of log messages to store   (256 * 100 Bytes)

// Structure to manage the circular buffer
typedef struct {
  char logs[LOG_BUFFER_SIZE][LOG_MSG_MAX_LEN];
  int head;       // Index for writing the next log
  int tail;       // Index for reading the oldest log (not used for simple overwrite)
  int sentpos;    // Index for the last send logs
  int sentcount;  // Index for the last logs unsent.
  int count;      // Current number of logs in the buffer
} CircularLogBuffer;

CircularLogBuffer logBuffer;

char theGateStatus[10] = {0};
char theGate2Status[10] = {0};
char theBoxStatus[10] = "Closed";

char charGateOpen[10] = "OPEN";
volatile bool gateOpen = true;
volatile bool gateClosed = false;
volatile bool gateFullyOpen = false;

volatile bool boxOpen = true;
uint32_t boxDuration = 0;

Preferences preferences;

unsigned long eventLastTime = 0;
unsigned long eventTimerDelay = 2000;  // Send data every 2 seconds
unsigned long sendLogsLastTime = 0;
unsigned long sendLogsTimerDelay = 4000;  // Send data every 2 seconds

// Define Character Sanatize Values. To ensure that no illegal chars can be used.
const char* allowedCharsNumber = "0123456789.";
const char* allowedCharsIP = "0123456789.:abcdefABCDEF/%";
const char* allowedCharsText = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_ .-";
const char* allowedCharsDomain = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-";
const char* allowedChars_Password = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789@#$%^&*()-_+={}[]|\;:,./?\"";

//struct RequestContext {
//  char* ip;
//  char* host;
//  char* url;
//};

#define REQUEST_POOL_SIZE 4

struct RequestContext {
  char ip[IP_CHAR];
  char host[33];
  char url[20];
  char token[20];
  char encryptedB64[64];
  bool inUse;
  char requestBuffer[512];  // <-- replaces shared asyncBuffer
  char logBuffer[256];        // <-- replaces shared asyncLogBuffer
};

static RequestContext requestPool[REQUEST_POOL_SIZE];

RequestContext* acquireRequestContext();
void releaseRequestContext(RequestContext* ctx);


// Finds the Next requestPool thats not inuse and returns it as a Pointer
RequestContext* acquireRequestContext() {
  for (int i = 0; i < REQUEST_POOL_SIZE; i++) {
    if (!requestPool[i].inUse) {
      requestPool[i].inUse = true;
      return &requestPool[i];
    }
  }
  return nullptr; // pool exhausted
}

// Set the RequestPool to Not Inuse
void releaseRequestContext(RequestContext* ctx) {
  if (ctx && ctx->inUse) {
    ctx->inUse = false;
  }
}

// Describe how the wifi scan will work.
wifi_scan_config_t scan_config = {
  .ssid = NULL,
  .bssid = NULL,
  .channel = 0,  // Scan all channels
  .show_hidden = false,
  .scan_type = WIFI_SCAN_TYPE_ACTIVE,
};

void safeCleanupRequest(AsyncClient* client, RequestContext* ctx);

/*
// This Function worked perfectly, but did want to use large Strings which causes memory fragmentation..
String readAllLogs() {
  String loglines = "";
  
  // Calculate and reserve memory upfront to prevent heap fragmentation.
  // Assumes average log size around 80 characters plus 7 bytes for <p></p>.
  // Adjust the math multiplier if your logs are consistently longer or shorter.
  loglines.reserve(logBuffer.count * (LOG_MSG_MAX_LEN + 8));

  // Local copies of pointers ensure the loop math never shifts mid-run
  int currentCount = logBuffer.count;
  int currentHead = logBuffer.head;

  // Build the HTML string cleanly from the fixed local pointers
  for (int i = 0; i < currentCount; i++) {
    int index = (currentHead - currentCount + i + LOG_BUFFER_SIZE) % LOG_BUFFER_SIZE;
    
    loglines += "<p>";
    loglines += logBuffer.logs[index]; // Appends the raw C-string instantly
    loglines += "</p>\n";
  }

  return loglines;
}
*/

/*
// This Function worked perfectly, but did want to use large Strings which causes memory fragmentation.
String readSendLogs() {
  String loglines = "";

  // Take a safe local snapshot of the volatile pointers instantly.
  // This guarantees that even if a new log arrives mid-loop, your math won't break.
  int currentSentCount = logBuffer.sentcount;
  int currentSentPos   = logBuffer.sentpos;

  if (currentSentCount > 0) {
    // Prevent heap fragmentation by reserving a single memory block upfront.
    loglines.reserve(currentSentCount * (LOG_MSG_MAX_LEN + 8));

    // Loop through the logs using your safe snapshot variables
    for (int i = 0; i < currentSentCount; i++) {
      int index = (currentSentPos + i) % LOG_BUFFER_SIZE;
      
      loglines += "<p>";
      loglines += logBuffer.logs[index]; // Appends the raw C-string directly
      loglines += "</p>\n";
    }
  }
  
  return loglines;
}
*/

String processor(const String& var) {

  if (var == "WIFIHOSTNAME") {
    return String(wifiHostName);
  } else if (var == "HOSTNAME") {
    return String(deviceHostName);
  } else if (var == "VERSION") {
    return String(ESP.getChipModel()) +" Version: " + String(versionID);
  } else if (var == "DEVICE") {
    return String(ESP.getChipModel());
  }
  return String();
}

const unsigned long ONE_MINS = 60000;  // 1 minutes in ms

// Define Display Devices and Web User Session Tokens
// User Web Sessions time out after 5 mins unsing this token
// Device Connections timout using these tokens. Devices need to re-register every 1 hour.

const unsigned long THIRTY_SECS = (ONE_MINS / 2);  // 30 secs in ms
const unsigned long TWO_MINS = (ONE_MINS * 2);     // 2 minutes in ms
const unsigned long FIVE_MINS = (ONE_MINS * 5);  // 5 minutes in ms
const unsigned long ONE_HOUR = 3600000;  // 1 hour in ms

struct Session {
  char token[TOKEN_SIZE];
  uint16_t port = 0;
  char ip[IP_CHAR];
  char clientID[16];
  unsigned long createdAt = 0;
  bool adminSession = false;
  int logMessagePointer = 0;
  bool isActive = false;
};
Session session_pool[MAX_SESSIONS];
static unsigned long lastSessionCleanup = 0;

bool addSession(const struct Session& newSession);   //  Prototype 

// Process admin webserver variable values pass back to the HTML reply
String adminprocessor(const String& var) {

  if (var == "VERSION") {
    return String(ESP.getChipModel()) +" Version: " + String(versionID);
    //return String(versionID);
  
  } else if (var == "WIFIHOSTNAME") {
    return String(wifiHostName);
  
  } else if (var == "HOSTNAME") {
    return String(deviceHostName);
  
  } else if (var == "ADMINUSERNAME") {
    return String(defaultUserName);
  
  } else if (var == "ADMINPASSWORD") {
    //return String(defaultUserPassword);
    return String("");
  
  } else if (var == "IP") {
    return String(local_IP.toString().c_str());
  
  } else if (var == "GATEWAY") {
    return String(gateway_IP.toString().c_str());
  
  } else if (var == "SUBNET") {
    return String(subnet_IP.toString().c_str());
  
  } else if (var == "DNS1") {
    return String(primaryDNS.toString().c_str());
  
  } else if (var == "DNS2") {
    return String(secondaryDNS.toString().c_str());
  
  } else if (var == "SSID") {
    return String(ssid);
  
  } else if (var == "WIFIPASSWORD") {
    return String(ssidpsk);
  
  } else if (var == "GATEDISPLAY1") {
    return String(charhostdisplay[1]);
  
  } else if (var == "GATEDISPLAY2") {
    return String(charhostdisplay[2]);
  
  } else if (var == "GATEDISPLAY3") {
    return String(charhostdisplay[3]);
  
  } else if (var == "GATEDISPLAY4") {
    return String(charhostdisplay[4]);
  
  } else if (var == "GATEDISPLAY5") {
    return String(charhostdisplay[5]);
  
  } else if (var == "GATEDISPLAY6") {
    return String(charhostdisplay[6]);
  
  } else if (var == "GATEDISPLAY7") {
    return String(charhostdisplay[7]);
  
  } else if (var == "GATEDISPLAY8") {
    return String(charhostdisplay[8]);
  
  } else if (var == "GATECAMERA") {
    return String(charhostcamera);

  } else if (var == "GATELED") {
    return String(charhostled);
  
  } else if (var == "NUMPINGS") {
    return String(numPings);
  
  } else if (var == "NTPSERVER") {
    return String(NTPServer);

  } else if (var == "CURRENTTIMEZONE") {
    return String(timezoneName);
    
  } else if (var == "ALARMOPEN") {
    return String(maxTimeToOpenAlarm);
  
  } else if (var == "ALARMCLOSE") {
    return String(maxTimeToOpenAlarm);
  
  } else if (var == "ALARMBOXOPEN") {
    return String(maxBoxOpenAlarm);
  
  } else if (var == "DEBUGREQUESTS") {
    if (debugRequests) {
      return String("checked");
    }
    return String("");

  } else if (var == "DEBUGSENT") {
    if (debugSentRequests) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "DEBUGREQUESTPARAMS") {
    if (debugRequestParams) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "DEBUGMEMORY") {
    if (debugMemory) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "DEBUGSYSTEM") {
    if (debugSystem) {
      return String("checked");
    }
    return String("");

  } else if (var == "DEBUGLED") {
    if (debugLED) {
      return String("checked");
    }
    return String("");

  } else if (var == "DEBUGQUEUE") {
    if (debugQueue) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "DEBUGMDNS") {
    if (debugMDNS) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "DEBUGTOKENS") {
    if (debugTokens) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "DEBUGPING") {
    if (debugPing) {
      return String("checked");
    }
    return String("");
      
  } else if (var == "DEBUGGATEWAY") {
    if (monitorGateway) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "SMARTSWITCH") {
    if (useSmartSwitch) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "FIREWALL") {
    if (enableFirewall) {
      return String("checked");
    }
    return String("");
  
  } else if (var == "LIMITER") {
    if (enableThrash) {
      return String("checked");
    }
    return String("");
  }

  return String();

}


/**
 * Validates the "auth" header for token using C-style strings (char*).
 * 
 * @param request The AsyncWebServerRequest object.
 * @return true if the token is NOT valid, false if the token is good.
 */
 bool isBadSessionToken(AsyncWebServerRequest* request) { 
    if (request == nullptr) return true;

    const AsyncWebHeader* authHeader = request->getHeader("auth");
    if (authHeader == nullptr || request->client() == nullptr) return true;

    const String& headerValRef = authHeader->value();
    const char* incomingToken = headerValRef.c_str();

    if (incomingToken[0] == '\0' || strlen(incomingToken) >= 24) return true;

    bool sessionFound = false;
    int sessions = 0;

    {
        FreeRTOSRAIILock lock(sessionsMutex, pdMS_TO_TICKS(10));
        if (!lock.isLocked()) {
          //if (debugTokens) logMessage("--- | addSession: failed to acquire lock, session not added");
          return false;
        }
        if (lock.isLocked()) {
            
            // Scan the small 16-slot pool (Incredibly fast O(1-16) microsecond pass)
            for (int i = 0; i < MAX_SESSIONS; i++) {
                if (session_pool[i].isActive) {
                    sessions++;
                    if (strcmp(session_pool[i].token, incomingToken) == 0) {
                        sessionFound = true;
                    }
                }
            }
        } else {
            return true; // Lock timeout safety path
        }
    }
    
    if (sessionFound) {
        if (debugTokens) {
            char localSessionLog[128] = { 0 };
            snprintf(localSessionLog, sizeof(localSessionLog), "<-- | TOKEN %s Found in %d active sessions", incomingToken, sessions);
            logMessage(localSessionLog);
        }
        return false; // Token is valid
    }

    return true; 
}

bool addSession(const struct Session& newSession) {

    if (newSession.token[0] == '\0') return false;

    FreeRTOSRAIILock lock(sessionsMutex, portMAX_DELAY);
    if (!lock.isLocked()) return false;

    // Check for duplicate tokens
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (session_pool[i].isActive && strcmp(session_pool[i].token, newSession.token) == 0) {
            return false; // Token already exists! Reject the duplicate.
        }
    }

    // ALLOCATE INTO FIRST AVAILABLE IMMORTAL SLOT
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (!session_pool[i].isActive) {
            
            // Perform an inline flat-stack assignment copy
            session_pool[i] = newSession;
            session_pool[i].isActive = true; // Engage the slot lock flag

            return true; // Successfully added with ZERO heap usage!
        }
    }

    return false; // System session pool is full
}

void removeSession(const char* tokenToDestroy) {
    
    if (tokenToDestroy == nullptr || tokenToDestroy[0] == '\0') return;

    FreeRTOSRAIILock lock(sessionsMutex, portMAX_DELAY);
    if (!lock.isLocked()) return;

    // FAST FLAT POOL SCAN: Find and recycle the matching slot
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (session_pool[i].isActive && strcmp(session_pool[i].token, tokenToDestroy) == 0) {
            
            // Recycle the pool slot by resetting its tracking flags
            session_pool[i].isActive = false;
            memset(session_pool[i].token, 0, sizeof(session_pool[i].token));
            memset(session_pool[i].ip, 0, sizeof(session_pool[i].ip));
            break; // Exit early since tokens are guaranteed unique
        }
    }
    // Mutex automatically releases here safely as the 'lock' object goes out of scope!
}


void recordFailedAttempt(IPAddress ip) {
    if (ip == local_IP || !enableFirewall) return;

    std::string ipKey = ip.toString().c_str();

    if (firewall.incrementFailure(ipKey) >= MAX_FAILED_ATTEMPTS) {
        firewall.blockAddress(ip);

        char localBlockLog[96];
        snprintf(localBlockLog, sizeof(localBlockLog), "--- | FIREWALL Blocked %s after %d failed attempts", ipKey.c_str(), MAX_FAILED_ATTEMPTS);
        logMessage(localBlockLog);
    }
}
/**
 * Validates the "auth" header using an AES128 Encrypted token
 * 
 * @param request The AsyncWebServerRequest object.
 * @return true if the token is valid and its ip address match, false otherwise.
 */
bool isValidDeviceToken(AsyncWebServerRequest* request) {

  if (request == nullptr) return false;

  const AsyncWebHeader* authHeader = request->getHeader("auth");
  if (authHeader == nullptr) return false;

  if (request->client() == nullptr) return false;

  char tokenValue[64] = {0};
  strlcpy(tokenValue, authHeader->value().c_str(), sizeof(tokenValue));

  size_t tokenLen = strlen(tokenValue);
  if (tokenLen == 0 || tokenLen > 256) {
    return false;
  }

  IPAddress ip = request->client()->remoteIP();
  char localIPBuffer[IP_CHAR];
  getIP(ip, localIPBuffer, sizeof(localIPBuffer));

  bool deviceFound = false;
  char localResultBuffer[64] = {0};

  int len = base64AndDecrypt(tokenValue, localResultBuffer);

  if (len > 0) {
    localResultBuffer[sizeof(localResultBuffer) - 1] = '\0';

    if (devicesMutex != NULL) {
      FreeRTOSRAIILock lock(devicesMutex, pdMS_TO_TICKS(20));
      if (lock.isLocked()) {

        auto it = ip_lookup_map.find(std::string_view(localIPBuffer));   // <-- updated
        if (it != ip_lookup_map.end() && it->second != nullptr) {
          if (strcmp(it->second->token, localResultBuffer) == 0) {
            deviceFound = true;
          }
        }

      } else {
        logMessage("SYSTEM: Mutual exclusion lock timeout while checking device token.");
      }
    }
  }

  if (debugTokens) {
    char localLogMSG[128];
    snprintf(localLogMSG, sizeof(localLogMSG), "<-- | TOKEN %s Received From %s", localResultBuffer, localIPBuffer);   // <-- updated
    logMessage(localLogMSG);
  }

  return deviceFound;
}


/**
 * Validates the "Authorization" header for a XDUID Bearer token
 * 
 * @param request The AsyncWebServerRequest object.
 * @return true if the token is valid, false otherwise.
 */
 bool isValidXDUIDToken(AsyncWebServerRequest* request) {
  
  const AsyncWebHeader* authHeader = request->getHeader("Authorization");
  if (authHeader == nullptr) return false;
  if (request->client() == nullptr) return false;

  const char* bearerPrefix = "Bearer ";
  size_t bearerLen = strlen(bearerPrefix);

  char token[64] = {0};

  if (authHeader->value().startsWith(bearerPrefix)) {
      strlcpy(token, authHeader->value().c_str() + bearerLen, sizeof(token));
  } else {
    return false;
  }

  if (strcmp(token, XDUID) == 0) {
    if (debugTokens) {
      char tokenLog[64];
      snprintf(tokenLog, sizeof(tokenLog), "<-- | XDUID Recieved %s Authorized Device Token", token);
      logMessage(tokenLog);
    }
    return true;  // Token matches perfectly
  }

  return false;  
}

AsyncWebServer server(WEB_PORT);        // Start the Web Server

AsyncEventSource events("/events");     // Send(Push) the status of the values back to the clients browser
AsyncEventSource logevents("/logs");    // Send(Push) the logs back to the clients browser

/**
 * Sanatize the Characters in the str variable
 * @param str pointer to the char array variable
 * @param allowed pointer variable containing the characters allowed to be used. if the character is not allowe dhtne 
 * @return overwrite the str with the characters allowed to be used.
 */
void sanitizeText(char* str, const char* allowed) {
  if (str == NULL || allowed == NULL) return;

  int writeIndex = 0;
  for (int readIndex = 0; str[readIndex] != '\0'; readIndex++) {
    // strchr returns a pointer if the char is found in 'allowed'
    if (strchr(allowed, str[readIndex]) != NULL) {
      str[writeIndex++] = str[readIndex];  // (writeIndex is incremented automatically after this line)
    }
  }
  str[writeIndex] = '\0';  // Add new null terminator
}

void getWifiIP() {

  local_IP = WiFi.localIP();
  //IPv6 254.128.0.0 = FE80::

  gateway_IP = WiFi.gatewayIP();
  subnet_IP = WiFi.subnetMask();

  if (WiFi.dnsIP(0)) {
    primaryDNS = WiFi.dnsIP(0);
  }
  if (WiFi.dnsIP(1)) {
    secondaryDNS = WiFi.dnsIP(1);
  }
  if (WiFi.linkLocalIPv6()) {
    local_IPv6 = WiFi.linkLocalIPv6();
  }
  if (WiFi.RSSI()) {
    dBm = WiFi.RSSI();
  }
}


void savetoNVRAM() {

  savePreferenceChar("version", versionID);

  savePreferenceChar("ssid", ssid);
  savePreferenceChar("password", ssidpsk);

  sanitizeText(deviceHostName, allowedCharsText);
  savePreferenceChar("hostname", deviceHostName);

  savePreferenceChar("wifihostname", wifiHostName);

  savePreferenceBool("dhcp", useDHCP);
  savePreferenceBool("ipv6", enableIPv6);

  savePreferenceIPv4("ip", local_IP);
  savePreferenceIPv4("gateway", gateway_IP);
  savePreferenceIPv4("subnet", subnet_IP);
  savePreferenceIPv4("dns1", primaryDNS);
  savePreferenceIPv4("dns2", secondaryDNS);

  savePreferenceChar("adminusername", defaultUserName);
  savePreferenceChar("adminpassword", defaultUserPassword);

  savePreferenceInt("numpings", numPings);

  savePreferenceBool("smartswitch", useSmartSwitch);
  savePreferenceBool("limiter", enableThrash);
  savePreferenceBool("firewall", enableFirewall);
  savePreferenceBool("debugrequests", debugRequests);
  savePreferenceBool("debugrequestparams", debugRequestParams);
  savePreferenceBool("debugtokens", debugTokens);
  savePreferenceBool("debugmemory", debugMemory);
  savePreferenceBool("debugsystem", debugSystem);
  savePreferenceBool("debugled", debugLED);
  savePreferenceBool("debugmdns", debugMDNS);
  savePreferenceBool("debugqueue", debugQueue);
  savePreferenceBool("debugsent", debugSentRequests);
  savePreferenceBool("debuggateway", monitorGateway);

  sanitizeText(NTPServer, allowedCharsDomain);
  savePreferenceChar("ntpserver", NTPServer);
  savePreferenceChar("timezone", timezoneName);
  
  sanitizeText(charhostdisplay[1], allowedCharsText);
  sanitizeText(charhostdisplay[2], allowedCharsText);
  sanitizeText(charhostdisplay[3], allowedCharsText);
  sanitizeText(charhostdisplay[4], allowedCharsText);
  sanitizeText(charhostdisplay[5], allowedCharsText);
  sanitizeText(charhostdisplay[6], allowedCharsText);
  sanitizeText(charhostdisplay[7], allowedCharsText);
  sanitizeText(charhostdisplay[8], allowedCharsText);

  sanitizeText(charhostcamera, allowedCharsText);
  sanitizeText(charhostled, allowedCharsText);

  savePreferenceChar("gatedisplay1", charhostdisplay[1]);
  savePreferenceChar("gatedisplay2", charhostdisplay[2]);
  savePreferenceChar("gatedisplay3", charhostdisplay[3]);
  savePreferenceChar("gatedisplay4", charhostdisplay[4]);
  savePreferenceChar("gatedisplay5", charhostdisplay[5]);
  savePreferenceChar("gatedisplay6", charhostdisplay[6]);
  savePreferenceChar("gatedisplay7", charhostdisplay[7]);
  savePreferenceChar("gatedisplay8", charhostdisplay[8]);
  savePreferenceChar("gatecamera", charhostcamera);
  savePreferenceChar("gateled", charhostled);

  savePreferenceLong("alarmopen", maxTimeToOpenAlarm);
  savePreferenceLong("alarmclose", maxTimeToCloseAlarm);
  savePreferenceLong("alarmboxopen", maxBoxOpenAlarm);

  savePreferenceLong("maxtimetoopen", maxTimeToOpen);
  savePreferenceLong("maxtimetoclose", maxTimeToClose);
  savePreferenceLong("mintimetoopen", minTimeToOpen);
  savePreferenceLong("mintimetoclose", minTimeToClose);
}

void savePreferenceChar(const char* key, const char* value) {
  preferences.putString(key, value);  // Save the string
}
void savePreferenceBool(const char* key, bool value) {
  preferences.putBool(key, value);  // Save the boll
}
void savePreferenceLong(const char* key, int32_t value) {
  preferences.putLong(key, value);  // Save the long
}
void savePreferenceFloar(const char* key, float value) {
  preferences.putFloat(key, value);  // Save the long
}
void savePreferenceInt(const char* key, int value) {
  preferences.putInt(key, value);  // Save the long
}
void savePreferenceIPv4(const char* key, IPAddress value) {
  static char ipChar[17];
  snprintf(ipChar, sizeof(ipChar), "%d.%d.%d.%d", value[0], value[1], value[2], value[3]);
  preferences.putString(key, String(ipChar));  // Save the IP as string
}

// Define the function pointer signature (Functions must be void/void)
typedef void (*DelegateFunction)(); //used to create callbacks or event handlers

// Define the Event Structure
struct Event {
  int hour;
  int minute;
  DelegateFunction action;  // The placeholder for your function
  const char* name;         // Label for debugging
};

// The Schedule Array
// Map times to the specific functions defined above
Event schedule[] = {
  { 4, 30, updateNTP, "Update Time from NTP Server" },
  { 0, 01, clearOpenClosedTimes, "Clear LastTimes" },
  { 5, 0, printDeviceTable, "Device & Network" },
  { 1, 0, printMemoryStats, "Memory" },
  { 13, 0, printMemoryStats, "Memory" },
};

// Calculate array size automatically
const int scheduleCount = sizeof(schedule) / sizeof(schedule[0]);

/**
 * Runs snmpMutex as xSemaphore Mutex that updates SNMP with its new values
 * 
 * @param null
 * @return null
 */
void snmpLoop(void* pvParameters) {
  for (;;) {
    // The networking stack is also on Core 0, so snmp.loop()
    // Take mutex before SNMP processing to ensure data integrity
    if (xSemaphoreTake(snmpMutex, (TickType_t)10) == pdTRUE) {
      snmp.loop();
      xSemaphoreGive(snmpMutex);
    }
    
    // Minor delay to let the Watchdog and IDLE task breathe
    vTaskDelay(5 / portTICK_PERIOD_MS);  // Yield for WiFi stack
  }
}

/*restrict Keyword: Optimizes register usage on the ESP32 Xtensa or RISC-V cores by promising the compiler the buffers are independent.
  No Dynamic Allocation: Avoids using malloc or Heap allocations, which prevents heap fragmentation—a common reason ESP32 devices crash after running for a few days.
*/
void toLowerCaseNew(const char* __restrict src, char* __restrict dest, size_t dest_size) {
    // Clean fail-safe exit conditions
    if (dest == nullptr || dest_size == 0) return;
    
    if (src == nullptr) {
        dest[0] = '\0'; 
        return;
    }

    // Pointer-based copying (Highly efficient for ESP32 assembly)
    const char* end = dest + (dest_size - 1);
    while (*src != '\0' && dest < end) {
        *dest = static_cast<char>(tolower(static_cast<unsigned char>(*src)));
        src++;
        dest++;
    }

    // Guaranteed null-termination
    *dest = '\0';
}

uint32_t getPingIntervalMinutesWhole() {
    // Integer division discards decimals automatically
    return PING_INTERVAL / 60000; 
}

float getPingIntervalSeconds() {
    // Converts milliseconds (e.g., 300) to seconds (e.g., 0.3)
    return (float)PING_INTERVAL / 1000.0f;
}

float getSmartAverageLatency(const DeviceRegister *device) {
    float sum = 0.0f;
    float maxLatency = 0.0f;
    int validCount = 0;

    // Loop through the fixed history array of 5 elements
    for (int i = 0; i < 5; i++) {
        float val = device->latencyHistory[i];
        
        // Only count slots that have been populated with real data (uninitialized slots are 0)
        if (val > 0.0f) {
            sum += val;
            validCount++;
            
            // Keep track of the worst single spike in this window
            if (val > maxLatency) {
                maxLatency = val;
            }
        }
    }

    // If we have no data yet, return a safe baseline
    if (validCount == 0) {
        return device->lastLatency; 
    }

    // If we have multiple data points, drop the single worst spike to prevent false positives
    if (validCount > 2) {
        sum -= maxLatency;
        validCount--;
    }

    return sum / validCount;
}

/**
 * Updates the Mdns QUEUE with a new device that now needs to be rediscovered as its Previous PING has failed.
 * Either the device has now gone offline, or its IP address could have changed (due to a DHCP lease expiry)
 * 
 * @param pointer to a DeviceRegister 
 * @return null
 */

void triggerNonBlockingRecovery(DeviceRegister *device) {
    
    if (device == nullptr || devicesMutex == nullptr) return;

    unsigned long now = millis();
    bool addedTask = false;
    mDNSJob job; // Flat struct allocation on the stack (0 heap fragmentation)

    // Enforce lock safely using RAII
    FreeRTOSRAIILock lock(devicesMutex, pdMS_TO_TICKS(10));
    if (!lock.isLocked()) return; // Abort if the mutex is heavily congested

    // Core-safety and Throttling validation checks
    if (device->mDNSTaskRunning) return;

    if (device->lastRecoveryAttempt > 0 && (now - device->lastRecoveryAttempt < PING_INTERVAL)) {
        return; // Exit early. The throttling window hasn't expired yet
    }

    // Update state flag under lock protection
    device->mDNSTaskRunning = true;
    device->nextRecoveryAllowed = now;

    // Populate flat stack struct for FreeRTOS queue copying
    strlcpy(job.hostname, device->hostname, sizeof(job.hostname));

    // Send data copy by value to background worker task (0 timeout means instantaneous drop-in)
    if (xQueueSend(mDNSRecoveryQueue, &job, 0) == pdTRUE) {
        addedTask = true; 
    } else {
        // Queue full -> Roll back flag state so system can retry on next evaluation sweep
        device->mDNSTaskRunning = false; 
    }

    // Mutex automatically frees right here!
    
    // Thread-isolated logging outside critical section
    if (debugMDNS && addedTask) {
        char localMsgBuffer[64] = {0};
        snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | MDNS Added %s to its Queue", job.hostname);
        logMessage(localMsgBuffer);
    }
}


// Safe, unified cleanup routine to prevent double-frees and heap memory leaks
void safeCleanupRequest(AsyncClient* client, RequestContext* ctx) {
    size_t heapBefore = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    // Capture which request this was, for logging, before ctx gets released
    char debugUrl[20] = {0};
    if (ctx != nullptr) {
      strlcpy(debugUrl, ctx->url, sizeof(debugUrl));
    }

    if (client != nullptr) {
        client->onConnect(nullptr, nullptr);
        client->onError(nullptr, nullptr);
        client->onDisconnect(nullptr, nullptr);
        client->onData(nullptr, nullptr);
        client->free();
    }

    if (ctx != nullptr) {
        releaseRequestContext(ctx);
    }

    isAsyncClientBusy = false;
    
    if(debugMemory) {
      size_t heapAfter = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      char leakLog[100];
      snprintf(leakLog, sizeof(leakLog), "SYS | MEMORY [Async %s] Free: %u -> %u (delta %ld)", debugUrl, (unsigned)heapBefore, (unsigned)heapAfter, (long)heapAfter - (long)heapBefore);
      logMessage(leakLog);
    }
}


// Need to ensure that each request has its own values as these are Async Requests
// Using a new struct variable to contain all the device details as we can only pass one variable using the AsyncClient Request.
// Freeing up the memory allocated data when the Async Requests now running or complete
//
void sendHTTPrequest(const char* aurl, IPAddress& adeviceIP, char* ahost) {

  if (WiFi.status() != WL_CONNECTED) return;
  if (adeviceIP == IPAddress(0, 0, 0, 0)) return;
  if (ahost[0] == '\0') return;

  char localIPBuffer[IP_CHAR];
  getIP(adeviceIP, localIPBuffer, sizeof(localIPBuffer));

  RequestContext* ctx = acquireRequestContext();     // get the next RequestContext that is not inuse.
  if (!ctx) {
      isAsyncClientBusy = false;
      return;
  }

  strlcpy(ctx->ip, localIPBuffer, sizeof(ctx->ip));
  strlcpy(ctx->host, ahost, sizeof(ctx->host));
  strlcpy(ctx->url, aurl, sizeof(ctx->url));

  upperCase(ctx->url);
  lowerCase(ctx->host);

  char localRegBuffer[64] = {0};
  snprintf(localRegBuffer, sizeof(localRegBuffer), "--> | Sending %s to %s %s", ctx->url, ctx->host, ctx->ip);
  logMessage(localRegBuffer);

  AsyncClient* client = new AsyncClient();

  client->onError([](void* arg, AsyncClient* c, int8_t error) {
      RequestContext* context = (RequestContext*)arg;

      if (context != nullptr) {
          snprintf(context->logBuffer, sizeof(context->logBuffer), "--> | FAILED Send Request to %s %s Reason #%d %s", context->ip, context->host, error, getAsyncErrorDescription(error));
          logMessage(context->logBuffer);

          addToQueue(context->ip, context->host, "ping");
      }

      safeCleanupRequest(c, context);
  }, ctx);

  client->onDisconnect([](void* arg, AsyncClient* c) {
      RequestContext* context = (RequestContext*)arg;
      safeCleanupRequest(c, context);
  }, ctx);

  if (strcasecmp(ctx->url, "BoxAlarmOpen") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /alarm?alarm=boxopen HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /alarm?alarm=boxopen", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }
            
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "GateAlarmOpen") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;
      
      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /alarm?alarm=gateopen HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /alarm?alarm=gateopen", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }
            
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "GateAlarmClosed") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;
      
      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /alarm?alarm=gateopen HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /alarm?alarm=gateclosed", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }
         
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "HelpAlarm") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /alarm?alarm=help HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /alarm?alarm=help", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }
   
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "Opening") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?is=OPEN&Status=Opening&action=%s&lastopened=%s&temp=%.1f&humid=%.1f&press=%.1f HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->url, lastTimeOpened, temperature, humidity, pressure, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?is=OPEN&Status=Opening&lastopened=%s&temp=%.1f&humid=%.1f&press=%.1f", ctx->ip, ctx->host, ctx->url, lastTimeOpened, temperature, humidity, pressure);
        logMessage(ctx->logBuffer);
      }
      
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "Closed") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?is=CLOSED&Status=Closed&lastclose=%lu&maxclose=%lu&minclose=%lu&lastclosed=%s&temp=%.1f&humid=%.1f&press=%.1f&action=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", lastTimeToClose, maxTimeToClose, minTimeToClose, lastTimeClosed, temperature, humidity, pressure, ctx->url, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?is=CLOSED&Status=Closed&lastclose=%lu&maxclose=%lu&minclose=%lu&lastclosed=%s&temp=%.1f&humid=%.1f&press=%.1f", ctx->ip, ctx->host, ctx->url, lastTimeToClose, maxTimeToClose, minTimeToClose, lastTimeClosed, temperature, humidity, pressure);
        logMessage(ctx->logBuffer);
      }

      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "Open") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?is=OPEN&Status=Open&lastopen=%lu&maxopen=%lu&minopen=%lu&lastopened=%s&temp=%.1f&humid=%.1f&press=%.1f&action=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", lastTimeToOpen, maxTimeToOpen, minTimeToOpen, lastTimeOpened, temperature, humidity, pressure, ctx->url, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?is=OPEN&Status=Open&lastclose=%lu&maxclose=%lu&minclose=%lu&lastclosed=%s&temp=%.1f&humid=%.1f&press=%.1f", ctx->ip, ctx->host, ctx->url, lastTimeToClose, maxTimeToClose, minTimeToClose, lastTimeClosed, temperature, humidity, pressure);
        logMessage(ctx->logBuffer);
      }
    
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "Closing") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?is=OPEN&Status=Closing&action=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->url, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?is=OPEN&Status=Closing", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }
      
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "Stopped") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?is=OPEN&Status=Stopped&action=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->url, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?is=OPEN&Status=Stopped", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }

      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "LidOpen") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?lid=OPEN&action=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->url, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?lid=OPEN", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }
      
      client->write(ctx->requestBuffer);

    }, ctx);

  } else if (strcasecmp(ctx->url, "LidClosed") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?lid=CLOSED&action=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", ctx->url, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?lid=CLOSED", ctx->ip, ctx->host, ctx->url);
        logMessage(ctx->logBuffer);
      }
      client->write(ctx->requestBuffer);
    }, ctx);

  } else if (strcasecmp(ctx->url, "status") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /update?is=%s&Status=%s&lastclose=%lu&maxclose=%lu&minclose=%lu&lastclosed=%s&lastopen=%lu&maxopen=%lu&minopen=%lu&lastopened=%s&lastboxopened=%s&lastboxclosed=%s&temp=%.1f&humid=%.1f&press=%.1f&action=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", charGateOpen, theGateStatus, lastTimeToClose, maxTimeToClose, minTimeToClose, lastTimeClosed, lastTimeToOpen, maxTimeToOpen, minTimeToOpen, lastTimeOpened, lastBoxOpened, lastBoxClosed, temperature, humidity, pressure, ctx->url, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /update?is=%s&Status=%s&lastclose=%lu&maxclose=%lu&minclose=%lu&lastclosed=%s&lastopen=%lu&maxopen=%lu&minopen=%lu&lastopened=%s&lastboxopened=%s&lastboxclosed=%s&temp=%.1f&humid=%.1f&press=%.1f", ctx->ip, ctx->host, ctx->url, charGateOpen, theGateStatus, lastTimeToClose, maxTimeToClose, minTimeToClose, lastTimeClosed, lastTimeToOpen, maxTimeToOpen, minTimeToOpen, lastTimeOpened, lastBoxOpened, lastBoxClosed, temperature, humidity, pressure);
        logMessage(ctx->logBuffer);
      }
      client->write(ctx->requestBuffer);
    }, ctx);

  } else if (strcasecmp(ctx->url, "reregister") == 0) {

    client->onConnect([](void* arg, AsyncClient* client) {
      RequestContext* ctx = (RequestContext*)arg;
      if (ctx == nullptr) return;

      snprintf(ctx->requestBuffer, sizeof(ctx->requestBuffer), "GET /reregister?hostname=%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nUser-Agent: ESP32\r\nConnection: close\r\n\r\n", deviceHostNameLower, ctx->ip, XDUID);

      if (debugSentRequests == true) {
        snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | %-16s | %-15s | %s | GET /reregister?hostname=%s", ctx->ip, ctx->host, ctx->url, deviceHostNameLower);
        logMessage(ctx->logBuffer);
      }
      
      client->write(ctx->requestBuffer);

    }, ctx);

  }

  if (!client->connect(ctx->ip, WEB_PORT)) {

    if (debugSentRequests == true) {
      snprintf(ctx->logBuffer, sizeof(ctx->logBuffer), "--> | FAILED Send Request connecting to %s %s on port %d", ctx->ip, ctx->host, WEB_PORT);
      logMessage(ctx->logBuffer);
    }

    addToQueue(ctx->ip, ctx->host, "ping");

    releaseRequestContext(ctx);
    client->free();
    isAsyncClientBusy = false;

  }

}


// Turn all chars into uppercase characters
void upperCase(char* str) {
  if (str == NULL) return;  // Always check for NULL

  for (int i = 0; str[i] != '\0'; i++) {
    str[i] = toupper((unsigned char)str[i]);
  }
}

void lowerCase(char* str) {
    if (str == NULL) return; // Always check for NULL
    
  for (int i = 0; str[i] != '\0'; i++) {
      str[i] = tolower((unsigned char)str[i]);
  }
}

void triggerStartupCheck() {
  if(enablePing == false) return;

  if (devicesMutex != NULL) {

    if (xSemaphoreTake(devicesMutex, 0) == pdTRUE) {
      for (auto *device : active_devices) {
        if (device->monitored) {

            IPAddress target;
            if (target.fromString(device->ip)) {
              
              if (strcasecmp(device->ip, "0.0.0.0") != 0 && strcasecmp(device->ip, "::") != 0) {
                 addToQueue(device->ip, device->hostname, "ping" );
              }

            } 

        } // Monitored
      } //For

    }
    xSemaphoreGive(devicesMutex);
  }//DevicesMutex

}

/**
 * Every 30 seconds check if web sessions have expired.
 * Remove from a vector the session that has expired.
 * @param null
 * @return null
 */
 void terminateLongSessions() {
    unsigned long now = millis();
    if (now - lastSessionCleanup <= THIRTY_SECS) return;
    lastSessionCleanup = now;

    const unsigned long timeout = FIVE_MINS;
    int expiredCount = 0;

    FreeRTOSRAIILock lock(sessionsMutex, portMAX_DELAY);
    if (!lock.isLocked()) return;

    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (session_pool[i].isActive && (now - session_pool[i].createdAt > timeout)) {
            // ZERO ALLOCATION DELETION: Flip the atomic tracking flag to free the slot
            session_pool[i].isActive = false;
            memset(session_pool[i].token, 0, sizeof(session_pool[i].token));
            memset(session_pool[i].ip, 0, sizeof(session_pool[i].ip));
            expiredCount++;
        }
    }

    if (expiredCount > 0 && debugTokens) {
        char localCleanupLog[128] = { 0 };
        snprintf(localCleanupLog, sizeof(localCleanupLog), "--- | TOKEN Removed %d Expired Web Tokens", expiredCount);
        logMessage(localCleanupLog);
    }
}

/* For 2.4 GHz Wi-Fi, background interference (from microwaves, Bluetooth, and competing networks) causes latency to spike exponentially rather than linearly as the signal degrades. This version uses a piecewise linear approach to simulate that sharp performance drop-off when the signal drops below -70 dBm. */
// Helper function to map indoor Wi-Fi RSSI to an optimal local timeout window
uint32_t getLocalTimeoutByRSSI(int32_t rssi) {

    // Cap extreme values
    if (rssi >= RSSI_BEST) {
        return PING_BEST;
    }
    if (rssi <= RSSI_WORST) {
        return PING_WORST;
    }

    // Healthy Range (-30 dBm to -75 dBm)
    if (rssi > RSSI_MID) {
        int32_t rssi_range = RSSI_BEST - RSSI_MID;
        int32_t ping_range = PING_MID - PING_BEST;
        return PING_BEST + ((RSSI_BEST - rssi) * ping_range) / rssi_range;
    }

    // Degraded Range (-75 dBm to -90 dBm)
    int32_t rssi_range = RSSI_MID - RSSI_WORST;
    int32_t ping_range = PING_WORST - PING_MID;
    return PING_MID + ((RSSI_MID - rssi) * ping_range) / rssi_range;

    //if (rssi >= -65) return 80;   // Excellent indoor signal: fast-fail target
    //if (rssi >= -75) return 200;  // Standard indoor signal
    //if (rssi >= -80) return 400;  // Standard indoor signal
    //if (rssi >= -85) return 500;  // Weak signal: give room for hardware retries
    //return 1000;                  // Edge of coverage boundary range
}

// Terminating and freeing up Memory for MDNS
void disableMDNS() {

  char localMsgBuffer[48] = {0};
  snprintf(localMsgBuffer, sizeof(localMsgBuffer), "MDNS | Terminating");
  logMessage(localMsgBuffer);

  enabledMDNS = false;
  MDNS.end();
}

void disconnectWifi() {
    
    char localMsgBuffer[48] = {0};
    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "WIFI | Disconnecting from %s", ssid);
    logMessage(localMsgBuffer);
           
    WiFi.disconnect();
    delay(1000);
}

void reconnectWifi() {

    char localMsgBuffer[48] = {0};
    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "WIFI | Reconnecting to %s", ssid);
    logMessage(localMsgBuffer);
    
    unsigned long startAttemptTime = millis();
    WiFi.reconnect();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
      delay(500);
    }
}


/**
 * Every 60 mins minute check if devices are expired then asked them to reregister
 * Remove from a vector the session that has expired.
 * @param null
 * @return null
 */
void performHourlyReRegister() {

  static unsigned long lastReregisterCheck = 0;
  static unsigned long lastFirewallReset = 0;
  unsigned long now = millis();

  const unsigned long ONE_HOUR_MS = 3600000UL;

  // Reset firewall failure counts once per hour, independent of the reregister throttle below
  if (now - lastFirewallReset >= ONE_HOUR_MS) {
      firewall.resetFailures();
      lastFirewallReset = now;
  }

  if (now - lastReregisterCheck < ONE_MINS) return;   // check once a minute is plenty
  lastReregisterCheck = now;

  struct ReRegisterTarget {
      char ip[sizeof(DeviceRegister::ip)];
      char hostname[sizeof(DeviceRegister::hostname)];
  };
  std::vector<ReRegisterTarget> targetsToRegister;

  if (devicesMutex != NULL) {
      FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
      if (lock.isLocked()) {

          for (auto *device : active_devices) {
              if (device == nullptr) continue;

              if (device->isRegistering && device->registeringSince > 0 && (now - device->registeringSince > TWO_MINS)) {
                  device->isRegistering = false;
                  device->registeringSince = 0;

                  char localMsgBuffer[64];
                  snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | Registration for %s has failed, Resetting", device->hostname);
                  logMessage(localMsgBuffer);
              }

              if (strcasecmp(device->type, "gateway") != 0) {

                  if (device->lastRegistrationTime == 0 || (now - device->lastRegistrationTime >= ONE_HOUR_MS)) {

                      if (device->monitored && !device->failed && !device->isRegistering) {

                          IPAddress addr;
                          if (addr.fromString(device->ip)) {
                              if (strcasecmp(device->ip, "0.0.0.0") != 0 && strcasecmp(device->ip, "::") != 0) {

                                  device->isRegistering = true;
                                  device->registeringSince = now;

                                  ReRegisterTarget target;
                                  strlcpy(target.ip, device->ip, sizeof(target.ip));
                                  strlcpy(target.hostname, device->hostname, sizeof(target.hostname));

                                  targetsToRegister.push_back(target);
                              }
                          }
                      }
                  }
              }
          }
      } // lock releases automatically here
  }

  for (const auto& target : targetsToRegister) {
      char localMsgBuffer[96] = {0};
      snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | Registration for %s %s has Now Expired", target.ip, target.hostname);
      logMessage(localMsgBuffer);

      addToQueue(target.ip, target.hostname, "reregister");
      //vTaskDelay(pdMS_TO_TICKS(100));
  }
}


// Added - FreeRTOSRAIILock
bool doesMonitoredDeviceExist(const char* hostname) {
    if (hostname == nullptr || devicesMutex == nullptr) return false;

    // Stack allocation only
    char hostnamelow[33] = {0};
    toLowerCaseNew(hostname, hostnamelow, 33);

    // RAII safety guard ensures automatic thread unlocking
    FreeRTOSRAIILock lock(devicesMutex, pdMS_TO_TICKS(10));
    if (!lock.isLocked()) {
        return false; 
    }

    // Zero-allocation search! Maps directly to the stack array
    std::string_view key(hostnamelow);
    return device_lookup_map.find(key) != device_lookup_map.end();
}

void readBMETempValues() {
  if (enableBME280) {
    temperature = bme.readTemperature() + tempOffset;
    humidity = bme.readHumidity();

    // (1013.25 is sealevel) (Hectopascal hPa == mbar millibar) (Pressure decreases as you rise in altitude because there is less air above pressing down)
    // High Pressure: Above 30.20 inHg (hPa) , Normal/Sea Level: ~29.92 inHg (1013.25 hPa), Low Pressure: Below 29.80 inHg (hPa)
    // Rising pressure generally suggests improving, fair weather, whereas falling pressure indicates storms and unsettled weather.
    pressure = bme.readPressure() / 100.0F;  // Convert Pascals to hPa
  }
}

void updateSNMPvalues() {
  strlcpy(sysLocationValue, theGateStatus, sizeof(sysLocationValue));
  strlcpy(sysContactValue, snmpDateTime(), sizeof(sysContactValue));
  snprintf(charTimeToOpen, sizeof(charTimeToOpen), "%lu", lastTimeToOpen);  //Always add nulll terminator which snmp also relies on.
  snprintf(charTimeToOpenMax, sizeof(charTimeToOpenMax), "%lu", maxTimeToOpen);
  snprintf(charTimeToOpenMin, sizeof(charTimeToOpenMin), "%lu", minTimeToOpen);
  snprintf(charTimeToClose, sizeof(charTimeToClose), "%lu", lastTimeToClose);
  snprintf(charTimeToCloseMax, sizeof(charTimeToCloseMax), "%lu", maxTimeToClose);
  snprintf(charTimeToCloseMin, sizeof(charTimeToCloseMin), "%lu", minTimeToClose);
  snprintf(charHumidity, sizeof(charHumidity), "%f", humidity);
  snprintf(charTemperature, sizeof(charTemperature), "%f", temperature);
  snprintf(charPressure, sizeof(charPressure), "%f", pressure);
  totalHeapBytes = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  maxBlockBytes  = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}


void checkSNMP() {

  if (enableSNMP) {
    readBMETempValues();
    updateSNMPvalues();
    sysUptime = getUptime();
  }

}

// Send the same Message to all devices being monitored in the network.
// These are normally Display Devices getting status updates, times, temps etc from the gatesensor?
void sendHTTPstatus(const char* url) {
  if (url == nullptr || url[0] == '\0') return;

  // Temporary local structure to hold a snapshot of target addresses
  struct TargetSnapshot {
      IPAddress ip;
      char hostname[33];
  };

  // Allocate a local tracking buffer on the stack (up to your MAX_DEVICES limit)
  TargetSnapshot targets[MAX_DEVICES];
  int targetCount = 0;

  // Safely lock the vector, extract the addresses, and release instantly
  if (devicesMutex != NULL) {
      FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
      if (lock.isLocked()) {

          for (const auto* device : active_devices) {
              if (device == nullptr) continue;

              if (strcasecmp(device->type, "display") == 0 && !device->failed && !device->dead) {
                  if (device->monitored && strcmp(device->ip, "0.0.0.0") != 0 && strcasecmp(device->ip, "::") != 0) {

                      // DEDUPLICATION EXTRA FIX: Prevent snapping the same device twice
                      // if it re-registered quickly under a secondary array slot.
                      bool alreadySnapped = false;
                      for (int j = 0; j < targetCount; j++) {
                          if (strcmp(targets[j].hostname, device->hostname) == 0) {
                              alreadySnapped = true;
                              break;
                          }
                      }
                      if (alreadySnapped) continue;

                      IPAddress addr;
                      if (addr.fromString(device->ip) && targetCount < MAX_DEVICES) {
                          targets[targetCount].ip = addr;
                          strlcpy(targets[targetCount].hostname, device->hostname, sizeof(targets[targetCount].hostname));
                          targetCount++;
                      }
                  }
              }
          }
      } // ALWAYS release the lock instantly so Core 0 web traffic isn't blocked by network delays — now automatic
  }

  // Loop through isolated snapshot data to process network requests
  // This execution runs completely free of the mutex lock boundary!
  if (debugRequests) {
    char localMsgBuffer[64] = {0};
    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | %d Request Message%s Created", targetCount, (targetCount == 1) ? "" : "s");
    logMessage(localMsgBuffer);
  }

  for (int i = 0; i < targetCount; i++) {
      // Pass the persistent snapshot text array to prevent stack lifecycle crashes
      sendHTTPrequest(url, targets[i].ip, targets[i].hostname);

      // Crucial: yield between requests to give the OS time to handle TCP/IP routing packets
      vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Macro check: Returns true ONLY if we are running on a Native USB-CDC instance
#if defined(ARDUINO_USB_CDC_ON_BOOT) && (ARDUINO_USB_CDC_ON_BOOT == 1)
    #define IS_NATIVE_USB 1
#else
    #define IS_NATIVE_USB 0
#endif

void setup(void) {

  size_t startupHeapBefore = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

  device_lookup_map.reserve(10);
  ip_lookup_map.reserve(10);

  esp_chip_info_t ESP32info;
  esp_chip_info(&ESP32info);

  esp_reset_reason_t reason = esp_reset_reason();

  // Set up timer interrupt (e.g., every 10 seconds)
  tempTimer = timerBegin(1000000);
  timerAttachInterrupt(tempTimer, &onTimer);
  timerAlarm(tempTimer, 5000000, true, 0);

  if (enableBME280) {
    Wire.begin(BME_PIN1, BME_PIN2);  // Setup the BM280 Temp Sensor
  }

  Serial.begin(115200);

  // Some Esp32 Devices use the CDC on boot Enabled.
  #if defined(ARDUINO_USB_CDC_ON_BOOT) && (ARDUINO_USB_CDC_ON_BOOT == 1)
      // USB-CDC (S3, C3, S2)
      while (!Serial) {
            delay(10); 
      }
    
    Serial.setTxTimeoutMs(0); // This stops Serial.flush() from locking up if the PC isn't listening.
        
  #else
      // ESP32-WROOM (External UART Bridge)
      // external USB-to-UART chip power up and establish lines with the PC.
      delay(1500); 

  #endif

  #if IS_NATIVE_USB
    // Native USB: Allows flushing the RX hardware queue directly
    Serial.clearWriteError();  // Clear internal stream error flags if any
        
    // Timeout loop prevents locking up if USB stack gets corrupted mid-read
    uint32_t startTime = millis();
    while (Serial.available() > 0 && (millis() - startTime < 50)) {
            Serial.read();
    }
  #else
    // Standard ESP32-WROOM UART clear
    while (Serial.available() > 0) {
      Serial.read();
    }
  #endif

  Serial.println("");

  // Allow any origin (including null for local files)
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type, Accept");  // Without this you get net::ERR_CONNECTION_REFUSED

  // Reset is activated, but the unit has been reset, so now boot up normally.
  if (reason == ESP_RST_SW && resetNVS) {
    resetNVS = false;
  }

  initDevices();
  initSessions();
  initLogBuffer();    // Set log buffer defaults
  initQueue();        // Initalize Threadsafe Queuing for Actions
  initmDNSQueue();    // Initalize Threadsafe Queuing for MDNS
  initLogger();       // Initalize Threadsafe Logging
  clearOpenClosedTimes();   // Clear the last open and closed time
      
  // Open namespace "wifi" in read/write mode
  preferences.begin("wifi", false);

  String checkssid = preferences.getString("ssid", "");
  String checkpassword = preferences.getString("password", "");

  strlcpy(lastBootResult, preferences.getString("lastboot", "").c_str(), sizeof(lastBootResult));
  
  if (checkssid == "" || checkpassword == "" || resetNVS) {

    // Setup the display devices from the default devices
    for (int i = 1; i <= 8; i++) {
      strlcpy(charhostdisplay[i], defaultHostDisplay[i], sizeof(charhostdisplay[i]));
    }
    strlcpy(charhostcamera, defaultHostCamera, sizeof(charhostcamera));
    strlcpy(charhostled, defaultHostLED, sizeof(charhostled));

    strlcpy(savedVersionID, versionID, sizeof(savedVersionID));

    // clear the current values in the namespace
    preferences.clear();

    // Save default settings as none exist.
    savetoNVRAM();

    if (Serial) {
      Serial.print("NVS Initalise for Version ");
      Serial.print(String(savedVersionID));
      Serial.println(" - OK");
    }
    
    rebootDevice("Saved");

  } else {

    // Read the Preferences Data

    useDHCP = preferences.getBool("dhcp", true);
    enableIPv6 = preferences.getBool("ipv6", false);

    strlcpy(ssid, preferences.getString("ssid", "").c_str(), sizeof(ssid));
    strlcpy(ssidpsk, preferences.getString("password", "").c_str(), sizeof(ssidpsk));

    strlcpy(deviceHostName, preferences.getString("hostname", "ESP32").c_str(), sizeof(deviceHostName));
    strlcpy(wifiHostName, preferences.getString("wifihostname", "").c_str(), sizeof(wifiHostName));

    strlcpy(defaultUserPassword, preferences.getString("adminpassword", "admin").c_str(), sizeof(defaultUserPassword));
    strlcpy(defaultUserName, preferences.getString("adminusername", "admin").c_str(), sizeof(defaultUserName));

    local_IP = preferences.getString("ip", "").c_str();
    gateway_IP = preferences.getString("gateway", "").c_str();
    subnet_IP = preferences.getString("subnet", "").c_str();
    primaryDNS = preferences.getString("dns1", "").c_str();
    secondaryDNS = preferences.getString("dns2", "").c_str();

    // Setup the display devices from Preferences
    for (int i = 1; i <= 8; i++) {
      // Generate preference keys: "gatedisplay1", "gatedisplay2", "gatedisplay3", etc.
      String keyName = "gatedisplay" + String(i);
    
      // Fetch from Preferences and safely copy to our tracking array
      strlcpy(charhostdisplay[i], preferences.getString(keyName.c_str(), "").c_str(), sizeof(charhostdisplay[i]));
    }

    strlcpy(charhostcamera, preferences.getString("gatecamera", "").c_str(), sizeof(charhostcamera));
    strlcpy(charhostled, preferences.getString("gateled", "").c_str(), sizeof(charhostled));
    
    strlcpy(NTPServer, preferences.getString("ntpserver", "").c_str(), sizeof(NTPServer));
    strlcpy(timezoneName, preferences.getString("timezone", "").c_str(), sizeof(timezoneName));

    maxTimeToCloseAlarm = preferences.getLong("alarmclose", 0);
    maxTimeToOpenAlarm  = preferences.getLong("alarmopen", 0);
    maxBoxOpenAlarm     = preferences.getLong("alarmboxopen", 0);

    maxTimeToOpen       = preferences.getLong("maxtimetoopen", 0);
    minTimeToOpen       = preferences.getLong("mintimetoopen", 0);
    maxTimeToClose      = preferences.getLong("maxtimetoclose", 0);
    minTimeToClose      = preferences.getLong("mintimetoclose", 0);

    numPings            = preferences.getInt("numpings", 0);
    useSmartSwitch      = preferences.getBool("smartswitch", false);
    enableFirewall      = preferences.getBool("firewall", false);
    enableThrash        = preferences.getBool("limiter", false);
    debugRequests       = preferences.getBool("debugrequests", false);
    debugRequestParams  = preferences.getBool("debugrequestparams", false);
    debugTokens         = preferences.getBool("debugtokens", false);
    debugMemory         = preferences.getBool("debugmemory", false);
    debugSystem         = preferences.getBool("debugsystem", false);
    debugLED            = preferences.getBool("debugled", false);
    debugSentRequests   = preferences.getBool("debugsent", false);
    debugMDNS           = preferences.getBool("debugmdns", false);
    debugQueue          = preferences.getBool("debugqueue", false);
    monitorGateway      = preferences.getBool("debuggateway", false);

    strcpy(savedVersionID, preferences.getString("version", String(versionID)).c_str());

    if (Serial) {
      Serial.print(" NVS: Version ");
      Serial.print(String(savedVersionID));
      Serial.println(" - OK");
    }
  };

// Reset the last Boot Message back to normal.
  preferences.putString("lastboot", "");  
  preferences.end();

  if(numPings > 0 ) enablePing = true;

  toLowerCaseNew(deviceHostName, wifiHostName, 33);
  toLowerCaseNew(deviceHostName, deviceHostNameLower, 27);
  // Convert all display strings to lowercase using a single loop
  for (int i = 1; i <= 8; i++) {
    toLowerCaseNew(charhostdisplay[i], charhostdisplaylocal[i], 33);
  }
  
  toLowerCaseNew(charhostcamera, charhostcameralocal, 33);
  toLowerCaseNew(charhostled, charhostledlocal, 33);

  // Append ".local" suffix safely using a loop
  const char* localSuffix = ".local";

  // Update the main Wi-Fi hostname
  strlcat(wifiHostName, localSuffix, sizeof(wifiHostName));

  // Loop through and update all 8 display hostnames
  for (int i = 1; i <= 8; i++) {
    strlcat(charhostdisplaylocal[i], localSuffix, sizeof(charhostdisplaylocal[i]));
  }
  
  strlcat(charhostcameralocal, localSuffix, sizeof(charhostcameralocal));
  strlcat(charhostledlocal, localSuffix, sizeof(charhostledlocal));

  if (Serial) {
    // Clear the input buffer before reading new data
    while (Serial.available() > 0) {
      Serial.read();  // Read and discard available bytes
    };

    if (reason == ESP_RST_SW) {
      Serial.println("**** This device was manualy reset.");
    }
  
    Serial.printf("TYPE: %s\n", ESP.getChipModel());

    uint32_t flash_size;
    esp_flash_get_size(NULL, &flash_size);

    Serial.println("");
    Serial.printf(" CPU: %dx @ %dMhz %u MB Flash", ESP32info.cores, getCpuFrequencyMhz(), flash_size / (1024 * 1024));
    Serial.println("");

    if (deviceHostName) {
      Serial.println("");
      Serial.print("HOST: ");
      Serial.println(deviceHostName);
    }

    Serial.print("WIFI: ");
    Serial.print(ssid);
    Serial.print(" ");
  }

  // Detect why Wifi did not connect.
  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    
    uint8_t reason = info.wifi_sta_disconnected.reason; 
    
    Serial.println("");

    if (reason == WIFI_REASON_AUTH_EXPIRE || 
        reason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || 
        reason == WIFI_REASON_AUTH_FAIL) {
      Serial.println("REBOOTING | Wifi Connection Failed. | WRONG or INVALID PASSWORD");
    } else if (reason == WIFI_REASON_NO_AP_FOUND) {
      Serial.printf("REBOOTING | Wifi Network Cannot Be Found. | BAD/HIDDEN SSID (%s) or NO 2.4GHz AP\n", ssid);
    } else if (reason == WIFI_REASON_BEACON_TIMEOUT) {
      Serial.println("REBOOTING | Connection Lost Due To Poor Signal Strength. | RSSI DROPPED");
    } else if (reason == WIFI_REASON_ASSOC_FAIL) {
      Serial.println("REBOOTING | MAC blacklisted Or Router IP Exhaustion. | DHCP IS FULL");
    } else {
      Serial.printf("REBOOTING | Wifi Could NOT Connect. | CODE #%d \n", reason);
    }
    delay(8000);
    rebootDevice("Bad Wifi");
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    getWifiIP(); // refresh local_IP, gateway_IP, subnet_IP, DNS, etc. immediately
    Serial.printf("WIFI IP Renewed : %d.%d.%d.%d", local_IP[0], local_IP[1], local_IP[2], local_IP[3]);
  }, ARDUINO_EVENT_WIFI_STA_GOT_IP);

  WiFi.hostname(wifiHostName);
  WiFi.setHostname(wifiHostName);  // This must be set before wifi mode otherwise it wont work!
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  // Configures static IP address
  if (useDHCP == false) {
    if (!WiFi.config(local_IP, gateway_IP, subnet_IP, primaryDNS, secondaryDNS)) {
      if (Serial) {
        Serial.println("");
        Serial.println("ERROR | NO Local IP, Gateway, Subnet, or DNS configured.");
      }
    }
  }

  // Use Wifi V6 if enabled. Will hopefully return IPAddresses V6
  if (enableIPv6) WiFi.enableIPv6();
  
  WiFi.setSleep(WIFI_PS_NONE);  // Disable Wi-Fi power savings completely right after connecting to the STA network.
  int wifiRetry = 0;
  
  while (WiFi.status() != WL_CONNECTED && wifiRetry < 3) {
    wifiRetry++;
    WiFi.disconnect();
    // Connect Wifi to the network
    WiFi.begin(ssid, ssidpsk);

    // Wait until connection or timeout
    unsigned long startAttemptTime = millis();
    
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
      delay(500);
      if (Serial) Serial.print(".");
    }
  }
  
  if (Serial) Serial.println();
  
  if (WiFi.status() != WL_CONNECTED) {
    if (Serial) Serial.printf("REBOOTING. Wifi Timed-Out connecting to %s", ssid);
    rebootDevice("Wifi Time-Out");
  }
  
  // RSSI (Received Signal Strength Indicator) is a measurement of the power of a received radio signal
  // typically expressed in dBm
  dBm = WiFi.RSSI();
  const char* rating = getSignalRating(dBm);

  Serial.print("RSSI: ");
  Serial.print(dBm);
  Serial.print(" ");
  Serial.println(rating);

  Serial.print("CHAN: ");
  Serial.println(WiFi.channel());

  getWifiIP();

  Serial.print("  IP: ");
  Serial.println(local_IP);

  if (local_IPv6) {
    Serial.print("IPV6: ");
    Serial.println(local_IPv6);
  }

  if (wifiHostName) {
    Serial.print("HOST: ");
    Serial.println(wifiHostName);
  }

  Serial.print(" MAC: ");
  Serial.println(WiFi.macAddress());

  Serial.print("  GW: ");
  Serial.println(gateway_IP);

  Serial.print(" DNS: ");
  Serial.print(primaryDNS);
  Serial.print(" ");
  Serial.println(secondaryDNS);

  Serial.print(" NTP: ");
  Serial.println(NTPServer);

  const char* rule = findTzRule(timezoneName);
  if (rule != nullptr) {
    strlcpy(myTimeZone, rule, sizeof(myTimeZone));
  } else {
    //strlcpy(myTimeZone, "GMT0", sizeof(myTimeZone)); // safe fallback if the stored name doesn't match anything
    strlcpy(myTimeZone, "AEST-10", sizeof(myTimeZone)); // safe fallback if the stored name doesn't match anything
  }

  configTzTime(myTimeZone, NTPServer);   
    
  // Enable mDNS
  enableMDNS();
  
  // Turn on and setup SNMP if enabled
  if (enableSNMP) {

    snmpMutex = xSemaphoreCreateMutex();

    snmp.setUDP(&udp);

    snmp.addCounter32Handler((char*)oidFreeHeap, &totalHeapBytes);
    snmp.addCounter32Handler((char*)oidFreeBlock, &maxBlockBytes);

    // Add SNMP Handlers of correct type to each OID
    snmp.addReadOnlyStaticStringHandler(oidSysDescr, sysDescr);
    snmp.addReadOnlyStaticStringHandler(oidSysObjectID, versionID);

    snmp.addReadWriteStringHandler(oidSysContact, &sysContact, 25, true);

    snmp.addReadWriteStringHandler(oidSysLocation, &sysLocation, 25, true);
    snmp.addReadWriteStringHandler(oidSysName, &sysName, 25, true);

    snmp.addTimestampHandler(oidSysUptime, &sysUptime);
    snmp.addTimestampHandler(oidhrSystemUptime, &sysUptime);

    //snmp.addDynamicReadOnlyIntHandler(".1.3.6.1.2.1.25.1.1.0", &getSNMPUptime);
    snmp.addDynamicReadOnlyStringHandler(".1.3.6.1.2.1.25.1.2.0", &getSNMPSystemDate);

    snmp.addReadWriteStringHandler(oidGateLastTimeToOpen, &snmpTimeToOpen, 25, true);
    snmp.addReadWriteStringHandler(oidGateMinTimeToOpen, &snmpTimeToOpenMin, 25, true);
    snmp.addReadWriteStringHandler(oidGateMaxTimeToOpen, &snmpTimeToOpenMax, 25, true);
    snmp.addReadWriteStringHandler(oidGateLastTimeToClose, &snmpTimeToClose, 25, true);
    snmp.addReadWriteStringHandler(oidGateMinTimeToClose, &snmpTimeToCloseMin, 25, true);
    snmp.addReadWriteStringHandler(oidGateMaxTimeToClose, &snmpTimeToCloseMax, 25, true);
    snmp.addReadWriteStringHandler(oidtemperature, &snmptemperature, 25, true);
    snmp.addReadWriteStringHandler(oidhumidity, &snmphumidity, 25, true);
    snmp.addReadWriteStringHandler(oidpressure, &snmppressure, 25, true);

    snmp.sortHandlers();
    snmp.begin();

    if (Serial) {
      Serial.println("SNMP: Enabled on UDP 161");
    }

    xTaskCreatePinnedToCore(snmpLoop, "SNMP_Task", 4096, NULL, 1, NULL, 0);
  }

  Serial.print("");

  for (int i = 1; i <= 8; i++) {
    if (charhostdisplay[i][0] != '\0') {

        if (display_IPs[i] == IPAddress(0, 0, 0, 0)) {
            display_IPs[i] = findHost(charhostdisplay[i]);
        }

        char ipStrBuf[IP_CHAR];
        getIP(display_IPs[i], ipStrBuf, sizeof(ipStrBuf));

        Serial.print("DISP: ");
        Serial.print(charhostdisplaylocal[i]);
        Serial.print(" (");
        Serial.print(ipStrBuf);
        Serial.println(")");

        addOrUpdateDevice(charhostdisplay[i], charhostdisplaylocal[i], ipStrBuf, "", "display", 0, true);
    }
  }

  // Search for Camera if defined.
  if (charhostcamera[0] != '\0') {
    if (camera_IP == IPAddress(0, 0, 0, 0)) {
      camera_IP = findHost(charhostcamera);
    }
    Serial.print(" CAM: ");
    Serial.println(String(charhostcameralocal) + " (" + camera_IP.toString().c_str() + ")");
    addOrUpdateDevice(charhostcamera, charhostcameralocal, camera_IP.toString().c_str(), "", "camera", 0, true);
  }

  if (charhostled[0] != '\0') {
    if (led_IP == IPAddress(0, 0, 0, 0)) {
      led_IP = findHost(charhostled);
    }
    Serial.print(" LED: ");
    Serial.println(String(charhostledlocal) + " (" + led_IP.toString().c_str() + ")");
    addOrUpdateDevice(charhostled, charhostledlocal, led_IP.toString().c_str(), "", "led", 0, true);
  }

  // Monitor network gateway/modem if enabled
  if(monitorGateway) {
    if (gateway_IP != IPAddress(0, 0, 0, 0)) {
      addOrUpdateDevice("gateway", "gateway", gateway_IP.toString().c_str(), "", "gateway", 0, true);
    }
  }

  // Setup the Sensor PINs
  pinMode(openGateSwitchPin, INPUT_PULLUP);    // Use internal pull-up resistor
  pinMode(closedGateSwitchPin, INPUT_PULLUP);  // Use internal pull-up resistor
  pinMode(gateRelaySwitchPin, OUTPUT);         // use DigitalWrite to send HIGH signal

  digitalWrite(gateRelaySwitchPin, LOW);  // Turn it Off

  // Attach the interrupt to the open and closed reed switch pin
  // Trigger on a falling edge (switch closes) or a rising edge (switch opens)
  attachInterrupt(digitalPinToInterrupt(openGateSwitchPin), onOpenGateSwitchChange, CHANGE);
  attachInterrupt(digitalPinToInterrupt(closedGateSwitchPin), onClosedGateSwitchChange, CHANGE);

  #ifdef ENABLE_2GATES
  attachInterrupt(digitalPinToInterrupt(openGateSwitchPin), onOpenGate2SwitchChange, CHANGE);
  attachInterrupt(digitalPinToInterrupt(closedGateSwitchPin), onClosedGate2SwitchChange, CHANGE);
  #endif


  // Get the latest Switch Readings.
  openGateLastState = digitalRead(openGateSwitchPin);
  closedGateLastState = digitalRead(closedGateSwitchPin);
  closedBoxLastState = digitalRead(closedBoxSwitchPin);

  #ifdef ENABLE_2GATES
    bool openGate2LastState = digitalRead(openGate2SwitchPin);  
    bool closedGate2LastState = digitalRead(closedGate2SwitchPin);
  #endif
  
  if (openGateLastState == LOW) {  // Switch is closed
    strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
    strlcpy(theGateStatus, "Open", sizeof(theGateStatus));
    gateOpen = true;
    gateClosed = false;
    gateFullyOpen = true;
  }

  if (closedGateLastState == LOW) {  // Switch is closed
    strlcpy(charGateOpen, "CLOSED", sizeof(charGateOpen));
    strlcpy(theGateStatus, "Closed", sizeof(theGateStatus));
    gateOpen = false;
    gateClosed = true;
  }

  if (closedGateLastState == HIGH) {  // Switch is open
    strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
    strlcpy(theGateStatus, "Open", sizeof(theGateStatus));
    gateOpen = true;
    gateClosed = false;
  }
  
  // If both are connected, then there must be some wiring issue?
  if (closedGateLastState == LOW && openGateLastState == LOW) {  // Switch is closed
    strlcpy(charGateOpen, "ERROR", sizeof(charGateOpen));
    strlcpy(theGateStatus, "wiring", sizeof(theGateStatus));
    gateOpen = false;
    gateClosed = false;
  }

  #ifdef ENABLE_2GATES
    if (openGate2LastState == LOW) {  // Switch is closed
      strlcpy(charGateOpen, "OPEN", sizeof(charGate2Open));
      strlcpy(theGate2Status, "Open", sizeof(theGateStatus));
      gateOpen = true;
      gateFullyOpen = true;
      gateClosed = false;
    }
    if (closedGate2LastState == LOW) {  // Switch is closed
      strlcpy(charGateOpen, "CLOSED", sizeof(charGate2Open));
      strlcpy(theGate2Status, "Closed", sizeof(theGateStatus));
      gateOpen = false;
      gateClosed = true;
    }

    if (closedGate2LastState == HIGH) {  // Switch is open  or sensor is not connected
      strlcpy(charGateOpen, "OPEN", sizeof(charGate2Open));
      strlcpy(theGate2Status, "Open", sizeof(theGateStatus));
      gateOpen = true;
      gateClosed = false;
    }
    
    // If both are connected, then there must be some wiring issue?
    if (closedGate2LastState == LOW && openGate2LastState == LOW) {  // Switch is closed
      strlcpy(charGateOpen, "ERROR", sizeof(charGate2Open));
      gateOpen = false;
      gateClosed = false;
    }
  #endif

  if (closedBoxLastState == LOW) {  // Switch is closed
    strlcpy(theBoxStatus, "Closed", sizeof(theBoxStatus));
    boxOpen = false;
  }
  if (closedBoxLastState == HIGH) {  // Switch is open   or sensor is not connected
    strlcpy(theBoxStatus, "OPEN", sizeof(theBoxStatus));
    boxOpen = true;
  }

  events.onConnect([](AsyncEventSourceClient *client) {
    if (client == nullptr) return;

    broadcastTelemetryData();
    
  }); 
 

  // The first time this is connected, it will send all the logs to the client
  logevents.onConnect([](AsyncEventSourceClient* client) {

    if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
          
      int currentCount = logBuffer.count;
      int currentHead = logBuffer.head;

      // Stream each log entry individually wrapped in HTML
      for (int i = 0; i < currentCount; i++) {
          int index = (currentHead - currentCount + i + LOG_BUFFER_SIZE) % LOG_BUFFER_SIZE;
          client->send(("<p>" + String(logBuffer.logs[index]) + "</p>\n").c_str(), "logs");
      }
      
      // Reset tracking counters inside the safe Mutex block
      logBuffer.sentcount = 0; 
      logBuffer.sentpos = logBuffer.head;

      xSemaphoreGive(logMutex);
      
    }

  });


  limiter.addTrustedIP(local_IP);    // Ensure its own IP address is OK

  // Handle CORS Preflight (OPTIONS) requests
  server.onNotFound([](AsyncWebServerRequest* request) {
    if (request->method() == HTTP_OPTIONS) {
      request->send(200);
    } else {
      request->send(404);
    }
  });
  
  if(enableThrash) server.addHandler(new RateLimitFilter());

  // when a / or /admin session is terminated the session_pool for that session is deactivated
  server.on("/terminate", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request == nullptr) return; 
    
    AsyncClient* client = request->client(); 
    if (client == nullptr) return; 

    char clientID[16] = {0}; 
    if (request->hasParam("clientId")) { 
        const AsyncWebParameter* q = request->getParam("clientId"); 
        if (q != nullptr) { 
            strlcpy(clientID, q->value().c_str(), sizeof(clientID)); 
        } 
    } else {
      return;
    }

    char sessionIP[IP_CHAR] = {0};
    char sessionToken[TOKEN_SIZE] = {0};

    // Lock briefly to detach the tracking pointer address from our static pool frame
    FreeRTOSRAIILock lock(sessionsMutex, pdMS_TO_TICKS(15));
    if (lock.isLocked()) {
        for (int i = 0; i < MAX_SESSIONS; i++) {
            if (strcmp(session_pool[i].clientID, clientID) == 0) { 
                strlcpy(sessionIP, session_pool[i].ip, sizeof(sessionIP));
                strlcpy(sessionToken, session_pool[i].token, sizeof(sessionToken));
                session_pool[i].isActive = false;
                memset(session_pool[i].token, 0, sizeof(session_pool[i].token));
                memset(session_pool[i].ip, 0, sizeof(session_pool[i].ip));
                break;
            }
        }
    }
    
    request->send(200, "text/plain", "OK");

    if(sessionIP[0] != '\0') {
      if (debugRequests) {
        char localLogBuffer[160] = {0}; 
        snprintf(localLogBuffer, sizeof(localLogBuffer), "--- | SESSION %s from %s Removed Token %s", clientID, sessionIP, sessionToken); 
        logMessage(localLogBuffer); 
      }
    }

  });

  // Register a new Web session basically grabs the IP address and creates a random token string

  server.on("/register", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;

    AsyncClient* client = request->client();
    if (client == nullptr) return;

    char clientID[16] = {0};
    if (request->hasParam("clientId")) {
        const AsyncWebParameter* q = request->getParam("clientId");
        if (q != nullptr) {
            strlcpy(clientID, q->value().c_str(), sizeof(clientID));
        }
    } else {
      return;
    }

    if (clientID[0] == '\0') return;

    char localLogBuffer[160] = { 0 };
    char localIpBuffer[IP_CHAR];
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    uint16_t clientPort = client->remotePort();

    Session newSession;
    generateRandomToken(newSession.token, TOKEN_SIZE);
    newSession.createdAt = millis();
    strlcpy(newSession.ip, localIpBuffer, sizeof(newSession.ip));
    strlcpy(newSession.clientID, clientID, sizeof(newSession.clientID));
    newSession.port = clientPort;
    newSession.isActive = true;

    bool sessionAddedSuccessfully = false;
    bool lockFailed = false;
    bool poolFull = false;

    {
        FreeRTOSRAIILock lock(sessionsMutex, pdMS_TO_TICKS(30));
        if (lock.isLocked()) {

            int currentActiveCount = 0;
            for (int i = 0; i < MAX_SESSIONS; i++) {
                if (session_pool[i].isActive) currentActiveCount++;
            }

            if (currentActiveCount >= MAX_SESSIONS) {
                poolFull = true;
            } else {
                for (int i = 0; i < MAX_SESSIONS; i++) {
                    if (!session_pool[i].isActive) {
                        session_pool[i] = newSession;
                        sessionAddedSuccessfully = true;
                        break;
                    }
                }
            }
        } else {
            lockFailed = true;
        }
    }

    if (lockFailed) {
        logMessage("SYS | ERROR: Session lock timeout, request could not be processed");
        request->send(503, "text/plain; charset=utf-8", "Server Busy");
        return;
    }

    if (poolFull) {
        snprintf(localLogBuffer, sizeof(localLogBuffer), "SYS | ERROR: Maximum of %d client connections has been reached", MAX_SESSIONS);
        logMessage(localLogBuffer);
        request->send(503, "text/plain; charset=utf-8", "Server Busy");
        return;
    }

    if (sessionAddedSuccessfully) {
        if (debugTokens) {
            snprintf(localLogBuffer, sizeof(localLogBuffer), "<-- | %s:%hu Client Web Session %s Initialized using TOKEN %s", localIpBuffer, clientPort, clientID, newSession.token);
        } else {
            snprintf(localLogBuffer, sizeof(localLogBuffer), "<-- | %s:%hu Client Web Session %s Initialized", localIpBuffer, clientPort, clientID);
        }
        logMessage(localLogBuffer);
        request->send(200, "text/plain; charset=utf-8", newSession.token);
    } else {
        request->send(500, "text/plain", "Internal Server Lock Error");
    }
  });
  
  // Send the Favicon back to the client connection
  server.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    request->client()->setNoDelay(true);
    request->send_P(200, "image/x-icon", Favicon, Favicon_Len);
  });

  // Serve the admin portal with basic authentication 
  server.on("/admin", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return;

    char localIpBuffer[IP_CHAR];
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));
    uint16_t clientPort = client->remotePort();

    char adminSessionLog[64] = {0};
    snprintf(adminSessionLog, sizeof(adminSessionLog), "<-- | %s:%hu | Received /admin Web Session", localIpBuffer, clientPort);
    logMessage(adminSessionLog);

    request->send(200, "text/html", admin_html, adminprocessor);
  });


  server.on("/login", HTTP_POST, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return;

    char localIpBuffer[IP_CHAR];
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));
    uint16_t clientPort = client->remotePort();

    const AsyncWebParameter* userParam = request->getParam("username", true);
    const AsyncWebParameter* passParam = request->getParam("password", true);

    if (userParam == nullptr || passParam == nullptr) {
        request->send(400, "text/plain", "Missing credentials");
        return;
    }

    bool validCreds = (strcmp(userParam->value().c_str(), defaultUserName) == 0 && strcmp(passParam->value().c_str(), defaultUserPassword) == 0);

    if (!validCreds) {
        char localLogBuffer[96];
        snprintf(localLogBuffer, sizeof(localLogBuffer), "<-- | %s:%hu | Failed admin login attempt", localIpBuffer, clientPort);
        logMessage(localLogBuffer);
        recordFailedAttempt(client->remoteIP());
        request->send(401, "text/plain", "Invalid credentials");
        return;
    }

    Session newSession;
    generateRandomToken(newSession.token, TOKEN_SIZE);
    newSession.createdAt = millis();
    strlcpy(newSession.ip, localIpBuffer, sizeof(newSession.ip));
    strlcpy(newSession.clientID, "admin-login", sizeof(newSession.clientID));
    newSession.port = clientPort;
    newSession.isActive = true;

    bool added = addSession(newSession);

    if (!added) {
        request->send(503, "text/plain", "Server Busy");
        return;
    }

    char localLogBuffer[96];
    snprintf(localLogBuffer, sizeof(localLogBuffer), "<-- | %s:%hu | Admin login successful", localIpBuffer, clientPort);
    logMessage(localLogBuffer);

    request->send(200, "text/plain; charset=utf-8", newSession.token);
  });

  // Setup the main web portal on the sensors local web server
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    size_t heapBefore = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    char localIpBuffer[IP_CHAR]; 
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    uint16_t clientPort = client->remotePort();

    request->send(200, "text/html", index_html, processor);

    //AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_html, processor);

    //String mdnsName = wifihostname;
    //response->addHeader("Access-Control-Allow-Methods", "GET, POST");
    //response->addHeader("Access-Control-Allow-Headers", "*");
    //response->addHeader("Access-Control-Allow-Origin", "*");

    // Build the CSP string
    //String csp = "default-src 'self' " + mdnsName + "; ";
    //csp += "script-src 'self' 'unsafe-inline' 'unsafe-eval' " + mdnsName + "; ";
    //csp += "style-src 'self' 'unsafe-inline' " + mdnsName + "; ";

    // FIX: Remove 'http://' and just use the domain names
    //csp += "connect-src 'self' " + mdnsName + "; ";
    //csp += "frame-ancestors 'self' " + mdnsName + ";";
    //response->addHeader("Content-Security-Policy", csp);
    //response->addHeader("Content-Security-Policy", "upgrade-insecure-requests");   // Forces HTTP to work as if they were HTTPS

    // SAMEORIGIN allows the page to be framed only by pages on the same domain
    //response->addHeader("X-Frame-Options", "SAMEORIGIN");
    //request->send(response);
    if (debugMemory) {
      size_t heapAfter = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      char leakLog[100];
      snprintf(leakLog, sizeof(leakLog), "SYS | MEMORY [/] Free: %u -> %u (delta %ld)", (unsigned)heapBefore, (unsigned)heapAfter, (long)heapAfter - (long)heapBefore);
      logMessage(leakLog);
    }

  });

  // Route for Button Press
  server.on("/pressbutton", HTTP_GET, [](AsyncWebServerRequest* request) {
    
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIpBuffer[IP_CHAR]; 
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    uint16_t clientPort = client->remotePort();
    
    char buttonPressLog[64] = {0};

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      snprintf(buttonPressLog, sizeof(buttonPressLog), "<-- | %s:%hu | Blocked Session Web Request /pressbutton", localIpBuffer, clientPort);
      logMessage(buttonPressLog);
      return;
    }

    if (request->hasParam("autoclose")) {
      autoCloseTriggered = true;
    }

    snprintf(buttonPressLog, sizeof(buttonPressLog), "<-- | %s:%hu | Session Request Received /pressbutton", localIpBuffer, clientPort);
    logMessage(buttonPressLog);

    if (debugRequestParams) {
      listRequestParams(request);
    }
    
    addToQueue("0.0.0.0", "", "press");

    request->send(200, "text/html", "OK");
    
  });

  // Route for Reboot Press
  server.on("/reboot", HTTP_GET, [](AsyncWebServerRequest* request) {
    
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIpBuffer[IP_CHAR]; 
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    uint16_t clientPort = client->remotePort();
    
    char localMsgBuffer[64] = {0};

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s:%hu | Blocked Session Web Request /reboot", localIpBuffer, clientPort);
      logMessage(localMsgBuffer);
      return;
    }

    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s:%hu | Session Request Received /reboot", localIpBuffer, clientPort);

    initLogBuffer();
    logMessage(localMsgBuffer);
    rebootDevice("User Requested");

    request->send(200, "text/html", "OK");
  });

  // Route for Saving Data
  server.on("/save", HTTP_POST, [](AsyncWebServerRequest* request) {

    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIpBuffer[IP_CHAR]; 
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    uint16_t clientPort = client->remotePort();

    char localMsgBuffer[64] = {0};

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s:%hu | Blocked Session Web Request /save", localIpBuffer, clientPort);
      logMessage(localMsgBuffer);
      return;
    }

    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s:%hu Session Request Received /save", localIpBuffer, clientPort);
    logMessage(localMsgBuffer);

    int params = request->params();
    checkParameters(request);

    if (debugRequestParams) { listRequestParams(request); }

    preferences.begin("wifi", false);
    preferences.clear();
    savetoNVRAM();
    preferences.end();

    configTzTime(myTimeZone, NTPServer);
    
    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "%d Preferences Saved to NVRAM", params);
    logMessage(localMsgBuffer);

    request->redirect("/admin");  //request->send(200, "text/html", "OK");
  });

  // Setup the button press action on the sensors local web server
  server.on("/press", HTTP_GET, [](AsyncWebServerRequest* request) {
    
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIPBuffer[IP_CHAR]; 
    getIP(client->remoteIP(), localIPBuffer, sizeof(localIPBuffer));
    uint16_t clientPort = client->remotePort();
    
    char localMsgBuffer[64] = {0};

    if (isValidDeviceToken(request) == false) {
      sendUnAuthorisedRequest(request);
      snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s:%hu | Blocked Device Web Request /press", localIPBuffer, clientPort);
      logMessage(localMsgBuffer);
      return;
    }

    // Queue the press instead of calling sendGateSwitch() directly —
    // keeps the relay-timing delays off the async_tcp task and avoids
    // tripping the task watchdog.
    addToQueue("0.0.0.0", "", "press");

    request->send(200, "text/plain; charset=utf-8", "OK");
  
  });

  // Client requesting this device to send back a status message back with all the info
  server.on("/status", HTTP_GET, [](AsyncWebServerRequest* request) {
    
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 
    
    client->setNoDelay(true);

    uint16_t clientPort = client->remotePort();
    char localIpBuffer[IP_CHAR]; 
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    char localMsgBuffer[64] = {0};

    if (isValidDeviceToken(request) == false) {
      sendUnAuthorisedRequest(request);
      snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s:%hu | Blocked Device Token Web Request /status", localIpBuffer, clientPort );
      logMessage(localMsgBuffer);
      return;
    }
    
   
    if (request->hasParam("hostname")) {
        char hostnameValue[33] = {0};
        const AsyncWebParameter* q = request->getParam("hostname");
        if (q != nullptr) {
            strlcpy(hostnameValue, q->value().c_str(), sizeof(hostnameValue));
            snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s:%hu | Authorized Device Request Received /status?hostname=%s", localIpBuffer, clientPort, hostnameValue);
            logMessage(localMsgBuffer);
  
            addToQueue(localIpBuffer, hostnameValue, "status" );

        }
    }

    if (request->hasParam("message")) {
      char messageValue[64] = {0};
      const AsyncWebParameter* pp = request->getParam("message");
      if (pp != nullptr) { // Extra safety check
        strlcpy(messageValue, pp->value().c_str(), sizeof(messageValue));
        snprintf(localMsgBuffer, sizeof(localMsgBuffer), "<-- | %s | %s", localIpBuffer,  messageValue);
        logMessage(localMsgBuffer);
      }
    }

    request->send(200, "text/plain; charset=utf-8", "OK");
  });

  // A device is trying to register 
  server.on("/registerdevice", HTTP_GET, [](AsyncWebServerRequest* request) {

    if (request == nullptr) return;
    AsyncClient* client = request->client();

    if (client == nullptr) return;
    client->setNoDelay(true);

    uint16_t clientPort = client->remotePort();
    char localLogBuffer[160] = {0};
    char localBase64Buffer[128] = {0};

    char localIpBuffer[IP_CHAR];
    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    if (isValidXDUIDToken(request) == false) {
        snprintf(localLogBuffer, sizeof(localLogBuffer), "<-- | %s:%hu | Blocked XDUID /registerdevice request", localIpBuffer, clientPort);
        logMessage(localLogBuffer);
        recordFailedAttempt(client->remoteIP());
        sendUnAuthorisedRequest(request);
        return;
    }

    // Check size safely (This temporary lock is fine because it releases before calling helper functions)
    bool queueFull = false;
    if (devicesMutex != NULL) {
        FreeRTOSRAIILock lock(devicesMutex, pdMS_TO_TICKS(10));
        if (lock.isLocked()) {
            if (active_devices.size() >= MAX_DEVICES) {
                queueFull = true;
            }
        }
    }

    if (queueFull) {
        snprintf(localLogBuffer, sizeof(localLogBuffer), "<-- | %s | Too Many Display Devices", localIpBuffer);
        logMessage(localLogBuffer);
        request->send(503, "text/plain; charset=utf-8", "Server Busy");
        return;
    }

    char foundhostname[27] = { 0 };
    char foundhostnamelocal[33] = { 0 };
    char foundtype[17] = { 0 };
    int clientdBm = 0;

    if (request->hasParam("hostname")) {
        const AsyncWebParameter* p = request->getParam("hostname");
        if (p != nullptr) {
            char tmpname[33] = { 0 };
            strlcpy(tmpname, p->value().c_str(), sizeof(tmpname));

            // Truncate to the canonical hostname length first
            strlcpy(foundhostname, tmpname, sizeof(foundhostname));

            // Build the .local variant FROM the truncated name, so both fields
            // always share the same base identity regardless of input length
            strlcpy(foundhostnamelocal, foundhostname, sizeof(foundhostnamelocal));
            strlcat(foundhostnamelocal, ".local", sizeof(foundhostnamelocal));
        }
    }

    if (request->hasParam("type")) {
        const AsyncWebParameter* q = request->getParam("type");
        if (q != nullptr) {
            strlcpy(foundtype, q->value().c_str(), sizeof(foundtype));
        }
    }

    if (request->hasParam("dbm")) {
        const AsyncWebParameter* r = request->getParam("dbm");
        if (r != nullptr) {
            long parsedDbm = r->value().toInt();
            if (parsedDbm < -100) parsedDbm = -100;
            if (parsedDbm > 0) parsedDbm = 0;
            clientdBm = (int)parsedDbm;
        }
    }

    snprintf(localLogBuffer, sizeof(localLogBuffer), "<-- | %s:%hu %s | Authorized Device Request Received /registerdevice", localIpBuffer, clientPort, foundhostname);
    logMessage(localLogBuffer);

    char newToken[TOKEN_SIZE] = {0};
    generateRandomToken(newToken, TOKEN_SIZE);

    // Add or update a device if all the parameters were passed
    if (foundhostname[0] != '\0' && foundhostnamelocal[0] != '\0' && foundtype[0] != '\0') {

        addOrUpdateDevice(foundhostname, foundhostnamelocal, localIpBuffer, newToken, foundtype, clientdBm, true);

        encryptAndBase64(newToken, localBase64Buffer);

        if (debugTokens) {
            snprintf(localLogBuffer, sizeof(localLogBuffer), "--> | TOKEN %s (%s) Sent to %s:%hu", localBase64Buffer, newToken, localIpBuffer, clientPort);
            logMessage(localLogBuffer);
        }

        request->send(200, "text/plain; charset=utf-8", localBase64Buffer);

    } else {
        if (debugRequests) {
            snprintf(localLogBuffer, sizeof(localLogBuffer), "--- | REGISTRATION Failed for %s:%hu", localIpBuffer, clientPort);
            logMessage(localLogBuffer);
        }
        request->send(400, "text/plain", "");
    }

  });

  server.on("/logmessages", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIpBuffer[IP_CHAR]; 
    char asyncLogBuffer[64];

    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));
    uint16_t clientPort = client->remotePort();

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);

      sprintf(asyncLogBuffer, "<-- | %s:%hu | Blocked Session Web Request /logmessages", localIpBuffer, clientPort);
      logMessage(asyncLogBuffer);

      return;
    }
    
    sprintf(asyncLogBuffer, "<-- | %s:%hu | Session Request Received /logmessages", localIpBuffer, clientPort);
    logMessage(asyncLogBuffer);

    size_t totalBytesSent = 0;
    int msgCount = 0;

    AsyncResponseStream *response = request->beginResponseStream("text/html");
    
    // Add anti-caching headers to force fresh browser rendering every time
    response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Expires", "0");
    
    // Loop through the log messages and create a response, which is then sent back to the client.
    
    if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        if (logBuffer.sentcount > 0) {
          int currentCount = logBuffer.count;
          int currentHead = logBuffer.head;
          msgCount = currentCount;

          // Loop through logs and print each one straight into the network stream
          for (int i = 0; i < currentCount; i++) {
              int index = (currentHead - currentCount + i + LOG_BUFFER_SIZE) % LOG_BUFFER_SIZE;
            
              // Accumulate bytes written by checking the return value of each print call
              totalBytesSent += response->print("<p>");
              totalBytesSent += response->print(logBuffer.logs[index]);
              totalBytesSent += response->print("</p>\n");
          }
        
          logBuffer.sentcount = 0;             // reset the amount of logs sent back to 0
          logBuffer.sentpos = logBuffer.head;
        }

        xSemaphoreGive(logMutex);
        
    }

    // Send the response stream back to the client
    request->send(response);

    if (debugRequests) {
      sprintf(asyncLogBuffer, "--> | LOGS %d Message Lines sent in %zu bytes to Session %s:%hu", msgCount,  totalBytesSent, localIpBuffer, clientPort);
      logMessage(asyncLogBuffer);
    }
  });

  // Route for Reboot Press
  server.on("/test", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIpBuffer[IP_CHAR]; 
    char asyncLogBuffer[64];

    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));
    uint16_t clientPort = client->remotePort();

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      sprintf(asyncLogBuffer, "<-- | %s:%hu | Blocked Session Web Request /test", localIpBuffer, clientPort);
      logMessage(asyncLogBuffer);
      return;
    }

    memset(testHTTPstatus, 0, sizeof(testHTTPstatus));

    if (request->hasParam("Open")) {
      
      strlcpy(testHTTPstatus, "Open", sizeof(testHTTPstatus));
      strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
      strlcpy(theGateStatus, "Open", sizeof(theGateStatus));
      if (openingTime > 0) {
        calcTime = (millis() - openingTime);
        lastTimeToOpen = calcTime;
      }
      checkAlert = false;
      gateFullyOpen = true;
      gateOpen = true;
      gateClosed = false;
      lastAutoCloseTime = millis();
    }

    if (request->hasParam("Closed")) {
      strlcpy(testHTTPstatus, "Closed", sizeof(testHTTPstatus));
      strlcpy(charGateOpen, "CLOSED", sizeof(charGateOpen));
      strlcpy(theGateStatus, "Closed", sizeof(theGateStatus));
      if (closingTime > 0) {
        calcTime = (millis() - closingTime);
        lastTimeToClose = calcTime;
      }
      checkAlert = false;
      gateFullyOpen = false;
      gateOpen = false;
      gateClosed = true;
      getMinTime(lastTimeClosed, sizeof(lastTimeClosed));
    }

    if (request->hasParam("Opening")) {
      strlcpy(testHTTPstatus, "Opening", sizeof(testHTTPstatus));
      strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
      strlcpy(theGateStatus, "Opening", sizeof(theGateStatus));
      openingTime = millis();  // Start calculating the time it takes to open
      gateFullyOpen = false;
      gateOpen = true;
      gateClosed = false;
      if(maxTimeToOpenAlarm > 0 ) {
        checkAlert = true;
      }
      getMinTime(lastTimeOpened, sizeof(lastTimeOpened));
    }

    if (request->hasParam("Closing")) {
      strlcpy(testHTTPstatus, "Closing", sizeof(testHTTPstatus));
      strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
      strlcpy(theGateStatus, "Closing", sizeof(theGateStatus));
      closingTime = millis();  // Start calculating the time it takes to open
      gateFullyOpen = false;
      gateOpen = true;
      gateClosed = false;
      if(maxTimeToCloseAlarm > 0 ) {
        checkAlert = true;
      }
    }
    if (request->hasParam("LidClosed")) {
      strlcpy(testHTTPstatus, "LidClosed", sizeof(testHTTPstatus));
      strlcpy(theBoxStatus, "Closed", sizeof(theBoxStatus));
    }
    if (request->hasParam("LidOpen")) {
      strlcpy(testHTTPstatus, "LidOpen", sizeof(testHTTPstatus));
      strlcpy(theBoxStatus, "OPEN", sizeof(theBoxStatus));
    }
    if (request->hasParam("BoxAlarmOpen")) {
      strlcpy(testHTTPstatus, "BoxAlarmOpen", sizeof(testHTTPstatus));
    }
    if (request->hasParam("GateAlarmOpen")) {
      strlcpy(testHTTPstatus, "GateAlarmOpen", sizeof(testHTTPstatus));
    }
    if (request->hasParam("GateAlarmClosed")) {
      strlcpy(testHTTPstatus, "GateAlarmClosed", sizeof(testHTTPstatus));
    }
    if (request->hasParam("HelpAlarm")) {
      strlcpy(testHTTPstatus, "HelpAlarm", sizeof(testHTTPstatus));
    }
    if (request->hasParam("printDeviceTable")) {
      printDeviceTable();
    }
    
    snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "<-- | TEST %s Request received from %s:%hu", testHTTPstatus, localIpBuffer, clientPort );
    logMessage(asyncLogBuffer);

    if (debugRequestParams) { listRequestParams(request); }

    request->redirect("/admin");

    // Push the test into the request reply vector. (blank hostname and must be a vaild ip = '0.0.0.0')
    if (testHTTPstatus[0] != '\0') {
      addToQueue("0.0.0.0", "", testHTTPstatus);
    }
 
  });

  // Route for Reboot Press
  server.on("/testsensor", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIpBuffer[IP_CHAR]; 
    char asyncLogBuffer[64];

    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    uint16_t clientPort = request->client()->remotePort();

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      sprintf(asyncLogBuffer, "<-- | %s:%hu | Blocked Session Web Request /testsensor", localIpBuffer, clientPort);
      logMessage(asyncLogBuffer);
      return;
    }

    if (request->hasParam("Open")) {
      strcpy(testHTTPsensor, "Open");
    }
    if (request->hasParam("Closed")) {
      strcpy(testHTTPsensor, "Closed");
    }

    snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "<-- | %s:%hu | Session Request Received /testsensor?%s", localIpBuffer, clientPort, testHTTPsensor);
    logMessage(asyncLogBuffer);

    if (debugRequestParams) { listRequestParams(request); }

    request->redirect("/admin");
  });

  // Route for getting the devices SSIDS
  server.on("/ssidlist", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return;

    char localIpBuffer[IP_CHAR];
    char asyncLogBuffer[64];

    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));

    uint16_t clientPort = client->remotePort();

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "<-- | %s:%hu | Blocked Session Web Request /ssidlist", localIpBuffer, clientPort);
      logMessage(asyncLogBuffer);
      return;
    }

    snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "<-- | %s:%hu | Session Request Received /ssidlist", localIpBuffer, clientPort);
    logMessage(asyncLogBuffer);

    if (WiFi.status() != WL_CONNECTED) {
      request->send(503, "text/plain; charset=utf-8", "WiFi not connected");
      return;
    }

    int scanResult = WiFi.scanComplete();

    // A scan is actively running right now — tell the client to retry shortly
    if (scanResult == WIFI_SCAN_RUNNING) {
      snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "--> | %s WIFI Scan already in progress", localIpBuffer);
      logMessage(asyncLogBuffer);
      request->send(202, "text/plain; charset=utf-8", "Scan in progress, try again shortly");
      return;
    }

    // No scan has been run yet, or the previous result was already consumed — start one now
    if (scanResult == WIFI_SCAN_FAILED) {
      WiFi.scanNetworks(true, true); // async = true, show_hidden = true
      snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "--> | %s WIFI Scan started (async)", localIpBuffer);
      logMessage(asyncLogBuffer);
      request->send(202, "text/plain; charset=utf-8", "Scan started, try again shortly");
      return;
    }

    // scanResult >= 0 means a completed scan is sitting ready to be read
    int n = scanResult;

    #define MAX_SCAN_RESULTS 40
    static char ssidJsonBuffer[MAX_SCAN_RESULTS * 36 + 8];

    size_t pos = 0;
    ssidJsonBuffer[pos++] = '[';

    if (n > 0) {
      int resultsToSend = (n > MAX_SCAN_RESULTS) ? MAX_SCAN_RESULTS : n;

      for (int i = 0; i < resultsToSend; i++) {
        String ssidStr = WiFi.SSID(i);
        const char* rawSsid = ssidStr.c_str();

        char escapedSsid[64];
        if (escapeJsonString(escapedSsid, sizeof(escapedSsid), rawSsid) < 0) {
          continue;
        }

        int written = snprintf(ssidJsonBuffer + pos, sizeof(ssidJsonBuffer) - pos, "%s\"%s\"", (i > 0 ? "," : ""), escapedSsid);

        if (written < 0 || (size_t)written >= sizeof(ssidJsonBuffer) - pos) {
          break;
        }
        pos += written;
      }
    }

    ssidJsonBuffer[pos++] = ']';
    ssidJsonBuffer[pos] = '\0';

    // Free the internal scan result buffer now that we've read everything we need
    WiFi.scanDelete();

    snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "--> | %s WIFI Scanning Wifi Network Sent %d ssids", localIpBuffer, n);
    logMessage(asyncLogBuffer);

    request->send(200, "text/html", ssidJsonBuffer);
  });
  
 server.on("/timezones", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return;

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      return;
    }

    static char tzJsonBuffer[16384];
    size_t pos = 0;
    char nameBuf[48];

    int written = snprintf(tzJsonBuffer + pos, sizeof(tzJsonBuffer) - pos, "[");
    pos += written;

    for (int i = 0; i < tzCount; i++) {
        const char* namePtr = (const char*)pgm_read_ptr(&(tzTable[i].zoneName));
        strncpy_P(nameBuf, namePtr, sizeof(nameBuf) - 1);
        nameBuf[sizeof(nameBuf) - 1] = '\0';

        written = snprintf(tzJsonBuffer + pos, sizeof(tzJsonBuffer) - pos,
                            "%s\"%s\"", (i > 0 ? "," : ""), nameBuf);

        if (written < 0 || (size_t)written >= sizeof(tzJsonBuffer) - pos) {
            break; // stop safely if we ever ran out of buffer room
        }
        pos += written;
    }

    written = snprintf(tzJsonBuffer + pos, sizeof(tzJsonBuffer) - pos, "]");
    pos += written;

    AsyncWebServerResponse* response = request->beginResponse(200, "application/json", tzJsonBuffer);
    response->addHeader("Cache-Control", "public, max-age=86400");
    request->send(response);
  });
  

  // Route for syncing to a NTP Server
  server.on("/sync", HTTP_GET, [](AsyncWebServerRequest* request) {
    if (request == nullptr) return;
    AsyncClient* client = request->client();
    if (client == nullptr) return; 

    char localIpBuffer[IP_CHAR];
    char asyncLogBuffer[64];

    getIP(client->remoteIP(), localIpBuffer, sizeof(localIpBuffer));
    uint16_t clientPort = client->remotePort();

    if (isBadSessionToken(request)) {
      sendUnAuthorisedRequest(request);
      snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "<-- | %s:%hu | Blocked Session Web Request /sync", localIpBuffer, clientPort);
      logMessage(asyncLogBuffer);
      return;
    }

    if (request->hasParam("ntpserver")) {
      strlcpy(NTPServer, request->getParam("ntpserver")->value().c_str(), sizeof(NTPServer));
    }
    if (request->hasParam("timezone")) {
      strlcpy(timezoneName, request->getParam("timezone")->value().c_str(), sizeof(timezoneName));

      const char* rule = findTzRule(timezoneName);
      if (rule != nullptr) {
        strlcpy(myTimeZone, rule, sizeof(myTimeZone));
      } else {
        snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "--- | WARNING: Unknown timezone '%s' requested, keeping previous rule", timezoneName);
        logMessage(asyncLogBuffer);
      }
    }

    snprintf(asyncLogBuffer, sizeof(asyncLogBuffer), "<-- | %s:%hu | Session Request Received /sync for %s", localIpBuffer, clientPort, NTPServer);
    logMessage(asyncLogBuffer);

    request->send(200, "text/plain; charset=utf-8", "OK");
        
    configTzTime(myTimeZone, NTPServer);  // apply the (possibly updated) timezone rule before syncing
    updateNTP();
  });


  char setupLogMessage[64] = {0};

  // Update SNMP details
  strlcpy(sysName, wifiHostName, sizeof(sysNameValue));
  updateSNMPvalues();

  if (enableBME280) {
    if (!bme.begin(0x77, &Wire)) {  // Try 0x77 if 0x76 fails
      Serial.println("TEMP: BME280 Sensor not found!");
      enableBME280 = false;
    } else {
      Serial.println(getBME280sensors());
    }
  }

  if (Serial) {
    Serial.println("");
    Serial.flush();
  }

  if (reason == ESP_RST_SW) {
    snprintf(setupLogMessage, sizeof(setupLogMessage), "%s Was manually forced to Restart", deviceHostName);
    logMessage(setupLogMessage);
  }

  if (lastBootResult[0] != '\0') {
      snprintf(setupLogMessage, sizeof(setupLogMessage), "Device Rebooted Because %s \n", lastBootResult);
      logMessage(setupLogMessage);
  } 

  snprintf(setupLogMessage, sizeof(setupLogMessage), "%s is connected to %s %d %s", wifiHostName, ssid, dBm, rating);
  logMessage(setupLogMessage);
  
  // Now we are connected to the internet, Set the Date + Time using the predefined TimeZone
  updateNTP();

  // Add Events to the Server who are pushed to the Clients
  server.addHandler(&events);
  server.addHandler(&logevents);
  server.begin();

  char localIp[IP_CHAR];
  getIP(local_IP, localIp, sizeof(localIp));

  snprintf(setupLogMessage, sizeof(setupLogMessage), "Web server %s now listening on Port %d", localIp , WEB_PORT);
  logMessage(setupLogMessage);

  if (useSmartSwitch) {
    snprintf(setupLogMessage, sizeof(setupLogMessage), "Smart+Switch is Enabled. (If gate is moving, button press x2)");
    logMessage(setupLogMessage);
  }
  if (enablePing) {
    snprintf(setupLogMessage, sizeof(setupLogMessage), "Monitoring Device IP Addresses. Ping & mDNS Network Device Discovery");
    logMessage(setupLogMessage);
  }

  randomSeed(analogRead(0)); // Seed random with noise from pin 0
  lastHourlySync = millis(); 
  
  masterDBM = (int8_t)WiFi.RSSI();




  if (debugMemory) {
      size_t startupHeapAfter = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      char leakLog[100];
      snprintf(leakLog, sizeof(leakLog), "SYS | MEMORY [STARTUP] Free: %u -> %u (delta %ld)", (unsigned)startupHeapBefore, (unsigned)startupHeapAfter, (long)startupHeapAfter - (long)startupHeapBefore);
      logMessage(leakLog);
  }

  triggerStartupCheck();

}  // END of SETUP

const char* getMemoryBlock() {
  static char buf[10] = { 0 };
  snprintf(buf, sizeof(buf),"%d", heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  return buf;
}
const char* getMemoryHeap() {
  static char buf[10] = { 0 };
  snprintf(buf, sizeof(buf),"%d", heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  return buf;
}

const char* getBME280sensors() {
  readBMETempValues();
  static char buf[80];
  snprintf(buf, sizeof(buf), "SENS: Temp: %.2f °C  Humidity: %.2f %%  Pressure: %.1f hPa", temperature, humidity, pressure);
  return buf;
}

const char* getBME280temp() {
  readBMETempValues();
  static char buf[8] = { 0 };
  sprintf(buf, "%.1f", temperature);
  return buf;
}

const char* getBME280humidity() {
  readBMETempValues();
  static char buf[8] = { 0 };
  sprintf(buf, "%.1f", humidity);
  return buf;
}

const char* getBME280pressure() {
  readBMETempValues();
  static char buf[8] = { 0 };
  sprintf(buf, "%.1f", pressure);
  return buf;
}

void logHeapFragmentation() {
  static size_t previousFreeHeap = 0;
  static bool firstRun = true;

  size_t freeHeap = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  size_t largestBlock = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

  float fragPct = (freeHeap > 0) ? (100.0f * (1.0f - ((float)largestBlock / (float)freeHeap))) : 0.0f;

  const char* trend;
  if (firstRun) {
    trend = "";       // no previous value to compare against yet
    firstRun = false;
  } else if (freeHeap < previousFreeHeap) {
    trend = "DOWN";
  } else if (freeHeap > previousFreeHeap) {
    trend = "UP";
  } else {
    trend = "SAME";
  }

  char buf[180];
  snprintf(buf, sizeof(buf), "HEAP Free: %u  LargestBlock: %u  Fragmentation: %.1f%%  %s", (unsigned)freeHeap, (unsigned)largestBlock, fragPct, trend);
  logMessage(buf);

  previousFreeHeap = freeHeap;
}

void checkSchedule() {

  if (WiFi.status() == WL_CONNECTED) {
  
    char localMsgBuffer[64] ={0};

    struct tm t;
    if (!getLocalTime(&t)) return;

    // needs to be static so each action is not run multiple times during the same minute.
    static int lastMinute = -1;     
  
    // Only check once per minute to prevent repeated triggering
    if (t.tm_min != lastMinute) {

      for (int i = 0; i < scheduleCount; i++) {
        // Check Hour and Minute match
        if (t.tm_hour == schedule[i].hour && t.tm_min == schedule[i].minute) {
          snprintf(localMsgBuffer, sizeof(localMsgBuffer), "TASK Initiating ScheduledTask | %s", schedule[i].name);
          logMessage(localMsgBuffer);
          schedule[i].action();
        }
      }
      lastMinute = t.tm_min;  // Update logic lock
    }
  
  } // WIFI Connected

}


// Start the MDNS service
// MDNS relies on having WIFI connected
void enableMDNS() {
 
  if (WiFi.status() == WL_CONNECTED) {
  
    enabledMDNS = false;
    MDNS.end();
    
    if (!MDNS.begin(deviceHostName)) {
    
      Serial.println("MDNS: ERROR mDNS could not be started.");
      return;

    } else {
    
      MDNS.addService("_http", "_tcp", WEB_PORT);
      MDNS.addServiceTxt("_http", "_tcp", "type", "gate");
      Serial.println("MDNS: Enabled on UDP 5353");
    
    } // MDNS Started

    enabledMDNS = true;

  }

}

void getFormattedTime(unsigned long atime, char* destBuffer, size_t maxLen) {
  if (destBuffer == nullptr || maxLen == 0) return;

  if (atime == 0) {
    snprintf(destBuffer, maxLen, "0 Secs");
    return;
  }
  
  unsigned long allSeconds = atime / 1000;
  unsigned long runMinutes = allSeconds / 60;
  unsigned long runSeconds = allSeconds % 60;
  
  if (runMinutes > 0) {
    snprintf(destBuffer, maxLen, "%lu Mins %lu Secs", runMinutes, runSeconds);  
  } else {
    snprintf(destBuffer, maxLen, "%lu Secs", runSeconds);
  }
}


// Clear the last opena nd closed times for the next day
void clearOpenClosedTimes() {
  memset(lastTimeOpened, 0, sizeof(lastTimeOpened));
  memset(lastTimeClosed, 0, sizeof(lastTimeClosed));
  memset(lastBoxOpened, 0, sizeof(lastBoxOpened));
  memset(lastBoxClosed, 0, sizeof(lastBoxClosed));
  resetQueue();
}

void listAllDevicesStatus() {
    if (devicesMutex == NULL) return;

    logMessage("");
    logMessage("--------------------- Device Status Table -----------------------------------");
    logMessage("Hostname         | IP Address      |  dBm  | Status   | Latency   | Loss   ");
    logMessage("-----------------------------------------------------------------------------");

    // Create a lightweight local structure to snapshot data
    struct DeviceSnapshot {
        char hostname[27];
        char ip[16];
        int8_t dBm;
        const char* status;
        float avgLatency;
        float packetLossPercent;
        int pingsFailures;
    };
    std::vector<DeviceSnapshot> snapshotList;

    // Lock, snapshot, and release within microseconds
    if (xSemaphoreTake(devicesMutex, portMAX_DELAY) == pdTRUE) {
        for (const auto* device : active_devices) { // Corrected pointer syntax
            if (device != nullptr) {
                DeviceSnapshot snap;
                strlcpy(snap.hostname, device->hostname, sizeof(snap.hostname));
                strlcpy(snap.ip, device->ip, sizeof(snap.ip));
                snap.dBm = device->dBm;
                snap.status = device->failed ? "OFFLINE " : (device->unstable ? "UNSTABLE" : "ONLINE  ");
                snap.avgLatency = device->avgLatency;
                snap.packetLossPercent = device->packetLossPercent;
                snap.pingsFailures = device->pingsFailures; // or failCount depending on struct naming
                
                snapshotList.push_back(snap);
            }
        }
        // RELEASE IMMEDIATELY before doing slow printing/logging operations
        xSemaphoreGive(devicesMutex);
    }

    char mbuffer[128];
    for (const auto& snap : snapshotList) {
        snprintf(mbuffer, sizeof(mbuffer), "%-16s | %-15s | %5d | %s | %06.2f ms | %.1f%% %d", 
                 snap.hostname, 
                 snap.ip, 
                 snap.dBm, 
                 snap.status, 
                 snap.avgLatency,
                 snap.packetLossPercent,
                 snap.pingsFailures);
                 
        logMessage(mbuffer);
        yield(); // Feed the watchdog cleanly between logs
    }
}

void printMemoryStats() {
  if(debugMemory == false) return;
  printMemoryTable();
}

void printDeviceTable() {
  
    listAllDevicesStatus();
    char localMsgBuffer[128] = {0};

    logMessage("");
    dBm = WiFi.RSSI();
    const char* rating = getSignalRating(dBm);
    logMessage("-------------------------------------------------------------------------------------------------------------------");
    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "#  | Port | mDNS Network Scanning Subnet %s | %d dBm %s", subnet_IP.toString().c_str(), dBm, rating);
    logMessage(localMsgBuffer);
    logMessage("-------------------------------------------------------------------------------------------------------------------");

    mdns_result_t* results = nullptr;
    
    vTaskDelay(pdMS_TO_TICKS(100)); // Yields control to ESP32 system tasks for 100ms
    esp_err_t err = mdns_query_ptr("_http", "_tcp", timeoutMDNS, resultsMDNS, &results);

    if (err != ESP_OK || !results) return;
    
    mdns_result_t* r = results;
    int index = 1;

    while (r) {
   
      char lineBuffer[128];
    
      const char* instance = r->instance_name ? r->instance_name : "Unknown";
      const char* host = r->hostname ? r->hostname : "Unknown";
      uint16_t port = r->port;

      int written = snprintf(lineBuffer, sizeof(lineBuffer), "%-2d | %-4u | %s %s.local | ", index++, port, instance, host);

      // Append all associated IP addresses to the end of the line
      mdns_ip_addr_t* a = r->addr;
      bool firstIp = true;
    
      while (a && written < (int)sizeof(lineBuffer) - 5) {
        if (!firstIp) {
          //Append comma separator for multiple IPs
          written += snprintf(lineBuffer + written, sizeof(lineBuffer) - written, ", ");
        }
        firstIp = false;

        if (a->addr.type == IPADDR_TYPE_V6) {
          // Append IPv6
          written += snprintf(lineBuffer + written, sizeof(lineBuffer) - written, IPV6STR, IPV62STR(a->addr.u_addr.ip6));
        } else {
          // Append IPv4
          written += snprintf(lineBuffer + written, sizeof(lineBuffer) - written, IPSTR, IP2STR(&(a->addr.u_addr.ip4)));
        }
        a = a->next;
      }
    
      // Close the IP bracket
      snprintf(lineBuffer + written, sizeof(lineBuffer) - written, "");
      logMessage(lineBuffer);
   
      r = r->next;
    }

  mdns_query_results_free(results); 
  disableMDNS();
  enableMDNS();

  logMessage("");
  
  printMemoryTable();
  
}

// Send a unauthrorised reponse back to the client browser as the session token was wrong or misssing.
void sendUnAuthorisedRequest(AsyncWebServerRequest* request) {
  AsyncWebServerResponse* response = request->beginResponse(401, "text/plain; charset=utf-8", "Unauthorized");
  response->addHeader("WWW-Authenticate", "Bearer realm=\"Secure Area\"");
  request->send(response);
}

// Getting the request query parameters
void listRequestParams(AsyncWebServerRequest* request) {

  int params = request->params();
  
  for (int i = 0; i < params; i++) {
    const AsyncWebParameter* p = request->getParam(i);
    char paramsLog[64] = {0};
    snprintf(paramsLog, sizeof(paramsLog), "--- | %s = %s", p->name().c_str(), p->value().c_str());
    logMessage(paramsLog);
  }

}

// Getting the request query parameters
void checkParameters(AsyncWebServerRequest* request) {

if (request == nullptr) return;

const AsyncWebParameter* p = nullptr;

  // Wi-Fi & Device Identity
  if ((p = request->getParam("ssid", true)))         { strlcpy(ssid, p->value().c_str(), sizeof(ssid)); }
  if ((p = request->getParam("password", true)))     { strlcpy(ssidpsk, p->value().c_str(), sizeof(ssidpsk)); }
  if ((p = request->getParam("hostname", true)))     { strlcpy(deviceHostName, p->value().c_str(), sizeof(deviceHostName)); }
  if ((p = request->getParam("wifihostname", true))) { strlcpy(wifiHostName, p->value().c_str(), sizeof(wifiHostName)); }

  // IP Network Settings & DHCP Logic (Unified Check)
  if ((p = request->getParam("ip", true))) {
    useDHCP = false;
    local_IP.fromString(p->value().c_str());
  } else {
    useDHCP = true;
  }

  if ((p = request->getParam("gateway", true)))     { gateway_IP.fromString(p->value().c_str()); }
  if ((p = request->getParam("subnet", true)))      { subnet_IP.fromString(p->value().c_str()); }
  if ((p = request->getParam("dns1", true)))        { primaryDNS.fromString(p->value().c_str()); }
  if ((p = request->getParam("dns2", true)))        { secondaryDNS.fromString(p->value().c_str()); }

  // Admin Credentials
  if ((p = request->getParam("adminusername", true))) { strlcpy(defaultUserName, p->value().c_str(), sizeof(defaultUserName)); }
  if ((p = request->getParam("adminpassword", true)) && p->value().length() > 0) { strlcpy(defaultUserPassword, p->value().c_str(), sizeof(defaultUserPassword)); }
  
  // Gate Displays & Cameras
  for (int i = 1; i <= 8; i++) {
    // Generate parameter names: "gatedisplay1", "gatedisplay2", "gatedisplay3", etc.
    String paramName = "gatedisplay" + String(i);

    if ((p = request->getParam(paramName, true))) {
        strlcpy(charhostdisplay[i], p->value().c_str(), sizeof(charhostdisplay[i]));
    }
  }
  
  if ((p = request->getParam("gatecamera", true))) { 
    strlcpy(charhostcamera, p->value().c_str(), sizeof(charhostcamera)); 
  }
  if ((p = request->getParam("gateled", true))) { 
    strlcpy(charhostled, p->value().c_str(), sizeof(charhostled)); 
  }
  if ((p = request->getParam("timezone", true))) {
    strlcpy(timezoneName, p->value().c_str(), sizeof(timezoneName));

    const char* rule = findTzRule(timezoneName);
    if (rule != nullptr) {
        strlcpy(myTimeZone, rule, sizeof(myTimeZone));
    }
  }
  
  // Timers and Numerical Configurations
  if ((p = request->getParam("alarmclose", true)))   { maxTimeToCloseAlarm = strtoul(p->value().c_str(), NULL, 10); }
  if ((p = request->getParam("alarmopen", true)))    { maxTimeToOpenAlarm  = strtoul(p->value().c_str(), NULL, 10); }
  if ((p = request->getParam("alarmboxopen", true))) { maxBoxOpenAlarm     = strtoul(p->value().c_str(), NULL, 10); }
  if ((p = request->getParam("numpings", true)))     { numPings            = atoi(p->value().c_str()); }

  // Boolean Flags (Checkboxes)
  useSmartSwitch     = request->hasParam("smartswitch", true);
  enableThrash       = request->hasParam("limiter", true);
  enableFirewall     = request->hasParam("firewall", true);
  debugRequests      = request->hasParam("debugrequests", true);
  debugRequestParams = request->hasParam("debugrequestparams", true);
  debugTokens        = request->hasParam("debugtokens", true);
  debugMemory        = request->hasParam("debugmemory", true);
  debugSystem        = request->hasParam("debugsystem", true);
  debugLED           = request->hasParam("debugled", true);
  debugSentRequests  = request->hasParam("debugsent", true);
  debugMDNS          = request->hasParam("debugmdns", true);
  debugQueue         = request->hasParam("debugqueue", true);
  monitorGateway     = request->hasParam("debuggateway", true);
  
  // Unified assignment for linked booleans
  bool hasPing       = request->hasParam("debugping", true);
  debugPing          = hasPing;
  enablePing         = hasPing;

  // Explicit Check Options
  if ((p = request->getParam("ipv6", true))) {
    enableIPv6 = (strcasecmp(p->value().c_str(), "on") == 0);
  }
}

// Helper: copies src into dest, escaping " and \ for JSON safety.
// Returns number of bytes written (excluding null terminator), or -1 if it would overflow destSize.
int escapeJsonString(char* dest, size_t destSize, const char* src) {
  size_t di = 0;
  for (size_t si = 0; src[si] != '\0'; si++) {
    char c = src[si];
    if (c == '"' || c == '\\') {
      if (di + 2 >= destSize) return -1;
      dest[di++] = '\\';
      dest[di++] = c;
    } else {
      if (di + 1 >= destSize) return -1;
      dest[di++] = c;
    }
  }
  dest[di] = '\0';
  return (int)di;
}

// Helper to generate a random alphanumeric token safely across cores
void generateRandomToken(char* buf, size_t len) {
  if (buf == nullptr || len == 0) return;

  // The charset string has a hidden null terminator at index 36
  const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  const size_t charset_size = sizeof(charset) - 1; // Exactly 36 characters

  for (size_t n = 0; n < len - 1; n++) {
    // esp_random() returns a highly secure uint32_t instantly from hardware
    uint32_t random_index = esp_random() % charset_size; 
    buf[n] = charset[random_index];
  }
  
  // Enforce absolute null termination at the final boundary
  buf[len - 1] = '\0';
}

void convertToBase64(char* mesg, char* buffer, size_t bufferSize) {

  const int sl = strlen(mesg);
  // Ensure the buffer is large enough for the encoded string and null terminator
  const int el = Base64.encodedLength(sl);

  if (el + 1 <= bufferSize) {
    Base64.encode(buffer, mesg, sl);
    // buffer is already null-terminated by Base64.encode if implemented correctly
  } else {
    // Handle error: buffer too small
    buffer[0] = '\0';  // Set to empty string
  }
}

void convertFromBase64(char* mesg, char* buffer, size_t bufferSize) {

  const int sl = strlen(mesg);
  // Ensure the buffer is large enough for the encoded string and null terminator
  const int el = Base64.decodedLength(mesg, sl);

  if (el + 1 <= bufferSize) {
    Base64.decode(buffer, mesg, sl);
  } else {
    // Handle error: buffer too small
    buffer[0] = '\0';  // Set to empty string
  }
}

void getMinTime(char* outBuffer, size_t bufferSize) {
  time_t epochTime = time(NULL);

  struct tm timeinfo;
  localtime_r(&epochTime, &timeinfo);
  static char timeValue[12];

  if (display24HourTime) {
    
    strftime(timeValue, sizeof(timeValue), "%H:%M", &timeinfo);

  } else {

    int hour12 = timeinfo.tm_hour % 12;
    if (hour12 == 0) hour12 = 12;
    const char* ampm = (timeinfo.tm_hour < 12) ? "am" : "pm";
    snprintf(timeValue, sizeof(timeValue), "%d:%02d%s", hour12, timeinfo.tm_min, ampm);

  }

  snprintf(outBuffer, bufferSize, "%s", timeValue);
}


void getSecs(unsigned long* currentMillis, char* outBuffer, size_t bufferSize) {

  if (currentMillis == nullptr) return;

  // Use * to get the value from the pointer
  unsigned long seconds = (*currentMillis) / 1000;
  unsigned long remainderMillis = (*currentMillis) % 1000;

  // Format the milliseconds to two digits
  unsigned long twoDecimalPlaces = remainderMillis / 10;

  snprintf(outBuffer, bufferSize, "%lu.%02lu", seconds, twoDecimalPlaces);
}

char* getIP(IPAddress addr, char* outBuf, size_t bufSize) {
    if (outBuf == nullptr) {
      return nullptr;
    }

    if (addr.type() == IPv4) {
      if (bufSize < 16) return nullptr;
      snprintf(outBuf, bufSize, "%d.%d.%d.%d",
             addr[0], addr[1], addr[2], addr[3]);
    } else {
      if (bufSize < 40) return nullptr;
      snprintf(outBuf, bufSize, "%04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x",
             (addr[0] << 8 | addr[1]), (addr[2] << 8 | addr[3]),
             (addr[4] << 8 | addr[5]), (addr[6] << 8 | addr[7]),
             (addr[8] << 8 | addr[9]), (addr[10] << 8 | addr[11]),
             (addr[12] << 8 | addr[13]), (addr[14] << 8 | addr[15]));
    } 

    return outBuf;
}

IPAddress findHost(const char* hostname) {
  if (hostname == nullptr || hostname[0] == '\0') return IPAddress(0, 0, 0, 0);
  if (WiFi.status() != WL_CONNECTED) return IPAddress(0, 0, 0, 0);

  size_t heapBefore = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

  IPAddress finalIP = IPAddress(0, 0, 0, 0);

  vTaskDelay(pdMS_TO_TICKS(10));

  if (enableIPv6) {
      esp_ip6_addr_t addr_v6;
      memset(&addr_v6, 0, sizeof(esp_ip6_addr_t));

      esp_err_t err = mdns_query_aaaa(hostname, timeoutMDNS, &addr_v6);
      if (err == ESP_OK) {
          finalIP = IPAddress(IPv6, (const uint8_t*)addr_v6.addr);
      }
  }

  // Always fall back to IPv4 if we don't have a result yet
  if (finalIP == IPAddress(0, 0, 0, 0)) {
      esp_ip4_addr_t addr_v4;
      addr_v4.addr = 0;

      esp_err_t err = mdns_query_a(hostname, timeoutMDNS, &addr_v4);
      if (err == ESP_OK) {
          finalIP = IPAddress(addr_v4.addr);
      }
  }

  if (debugMemory) {
      size_t heapAfter = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      char leakLog[100];
      snprintf(leakLog, sizeof(leakLog), "SYS | MEMORY [findHost] Free: %u -> %u (delta %ld)", (unsigned)heapBefore, (unsigned)heapAfter, (long)heapAfter - (long)heapBefore);
      logMessage(leakLog);
  }

  return finalIP;
}


const char* getSignalRating(int8_t dbm) {
  if (dbm >= -50) {
    return "Excellent Signal (Full Strength)";
  } else if (dbm >= -60) {
    return "Good Signal (Strong)";
  } else if (dbm >= -70) {
    return "Fair Signal (Average)";
  } else if (dbm >= -80) {
    return "Weak Signal (Poor)";
  } else {
    return "Very Poor or no signal";
  }
}

void initSessions() {

  if (sessionsMutex == NULL) {
    sessionsMutex = xSemaphoreCreateMutex();
  }
}

void initDevices() {

  if (devicesMutex == NULL) {
    devicesMutex = xSemaphoreCreateCounting(1, 1);
  }
}

void initLogger() {

  if (logMutex == NULL) {
    logMutex = xSemaphoreCreateMutex();
  }
}

void initmDNSQueue() {

  // Set the size allocation to match 'mDNSJob' structure type
  mDNSRecoveryQueue = xQueueCreate(MAX_MDNS_QUEUE_SIZE, sizeof(mDNSJob));
  
  if (mDNSRecoveryQueue != NULL) {
    
    // Allocation increased to 8192 to prevent mDNS stack overflows.
    // Pinned explicitly to Core 1 to leave Core 0 clear for radio traffic.
    xTaskCreatePinnedToCore(
        permanentmDNSRecoveryWorker,  // Function name
        "mDNSWorkerTask",             // Debugging name
        8192,                         // Stack size 8192 protects networking calls
        NULL,                         // No parameters needed
        1,                            // Normal priority
        NULL,                         // No handle tracking needed
        1                             // Core 1 handles user application tasks smoothly
    );
    
    Serial.println(" SYS: mDNS WorkerQueue Successfully Initialized");
  } else {
    Serial.println(" ERR: mDNS Critical Error allocating WorkerQueue!");
  }
}


void resetQueue() {
  nextQueueSlot = 0;
}

void initQueue() {
  
  // Allocates all memory contiguously upfront (30 * 124 bytes)
  espRequestQueue = xQueueCreate(MAX_QUEUE_SIZE, sizeof(RequestQueue));
    
  if (espRequestQueue != NULL) {

    // Start the background worker thread
    xTaskCreatePinnedToCore(
        backgroundQueueWorker,    // Function name
        "QueueWorker",            // Name of the task (for debugging)
        8192,                     // 4096 - Stack size in bytes (allocate more if doing networking)
        NULL,                     // Task input parameter
        1,                        // Priority (1 is standard, higher means more urgent) - 0 to share with IDLE task
        NULL,                     // Task handle
        1                         // Core ID (ESP32 has Core 0 and Core 1. Arduino runs on 1)
    );
    Serial.println(" SYS: QUEUE WorkerQueue Successfully Initialized");
  } else {
    Serial.println(" ERR: QUEUE Critical Error allocating WorkerQueue!");
  }
  
}


/*
void handleSendLogsUpdate() {
  String payload = "";
  bool updatesAvailable = false;

  // Acquire the lock to read the logs and manipulate pointers safely
  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    
    if (logBuffer.sentcount > 0) {
      payload = readSendLogs();
      updatesAvailable = true;

      // Safely update your tracking markers while holding the lock
      logBuffer.sentpos = (logBuffer.sentpos + logBuffer.sentcount) % LOG_BUFFER_SIZE;
      logBuffer.sentcount = 0; 
    }

    // Release the lock immediately
    xSemaphoreGive(logMutex);
  }

  // Send the payload over the network completely OUTSIDE the locked zone
  if (updatesAvailable && payload.length() > 0) {
    logevents.send(payload.c_str(), "logs");
  }
}
*/


void rebootDevice(const char* reason) {
  //Save the Last Boot Details
  preferences.begin("wifi", false);
  preferences.putString("lastboot", reason);  // Save the reason fror rebooting
  preferences.end();
  esp_restart();
}


// Add to the Queue a Ping to check the device is still alive
void checkDevicesPing() {
  if (!isWifiNetworkHealthy()) return;
  if (enablePing == false) return;

  unsigned long now = millis();

  if (now - lastGlobalPing >= PING_INTERVAL) {
      lastGlobalPing = now;

      // Temporary local stack structure to hold text snapshot copies
      struct PingTarget {
          char ip[sizeof(DeviceRegister::ip)];
          char hostname[sizeof(DeviceRegister::hostname)];
      };
      std::vector<PingTarget> targetsToPing;

      // Safely lock the vector, extract data, and release instantly
      if (devicesMutex != NULL && xSemaphoreTake(devicesMutex, portMAX_DELAY) == pdTRUE) {
          
          for (const auto* device : active_devices) {
              if (device == nullptr) continue; // Safety guard against unallocated memory slots

              // ONLY snap if monitored AND IP is valid
              
              if (device->monitored && strcmp(device->ip, "0.0.0.0") != 0 && strcasecmp(device->ip, "::") != 0) {
                  PingTarget target;
                  strlcpy(target.ip, device->ip, sizeof(target.ip));
                  strlcpy(target.hostname, device->hostname, sizeof(target.hostname));
                  
                  targetsToPing.push_back(target);
              }
          }
          
          // ALWAYS release the lock instantly (Total lock time is under 1 millisecond!)
          xSemaphoreGive(devicesMutex);
      }

      // Loop through isolated snapshot data to pace queue additions safely OUTSIDE the mutex
      // The rest of your system (web routes, background workers) runs free while this loop spaces things out.
      for (const auto& target : targetsToPing) {
          addToQueue(target.ip, target.hostname, "ping");
          
          // Safe to delay here! This cleanly yields CPU control and feeds the watchdog.
          vTaskDelay(pdMS_TO_TICKS(100)); 
      }
  }
}


// Detected that a button press has been activated. Either from Device, or Web
// SmartSwitch: (Uses 2 Switchs required to make the gate change direction)
// if the gate is currently Closing, one relay hit stops the gate, and another makes the gate Open.
// If the gate is currently Opening one relay hit stops the gate, and another switch makes the gate Close.
// if the gate is Fully Open, or Fully closed, then only one relay hit is required.
void sendGateSwitch(void) {

  unsigned long now = millis();
  
  if (now - lastButtonPressTime < BUTTON_PRESS_COOLDOWN_MS) {
    if(debugSystem) {
      char localMsgBuffer[96];
      snprintf(localMsgBuffer, sizeof(localMsgBuffer), "SYS | BUTTON Press ignored, only %lums since last press (min %lums)", now - lastButtonPressTime, BUTTON_PRESS_COOLDOWN_MS);
      logMessage(localMsgBuffer);
    }
    return;
  }
  
  lastButtonPressTime = now;

  
    // If the gate is currently Opening or Closing then it must stop first.
    if (strncmp(theGateStatus, "Opening", 7) == 0) {
      
      if (useSmartSwitch) {
        gateStopped = true;
        sendGateSwitchRelay();  // Manually Make Gate Stop First.
        if(debugSystem) {
          logMessage("SYS | Gate Stopped Moving");
        }
        vTaskDelay(pdMS_TO_TICKS(gatePauseDuration)); //delay(gatePauseDuration);  // Wait for this time so the gate has time to stop moving.
      }

      sendGateSwitchRelay();
      gateStopped = false;
      
      // Stop measuring as the gate has now changed direction. And did not fully open or fully close so timings will be wrong
      openingTime = 0;
      closingTime = 0;

      strlcpy(theGateStatus, "Closing", sizeof(theGateStatus));
      sendHTTPstatus("Closing");  // Notify Displays gate is now Closing
      return;

    } else if (strncmp(theGateStatus, "Closing", 7) == 0) {

      if (useSmartSwitch) {
        gateStopped = true;
        sendGateSwitchRelay();  // Manually Make Gate Stop First.
        if(debugSystem) {
          logMessage("SYS | Gate Stopped Moving");
        }
        vTaskDelay(pdMS_TO_TICKS(gatePauseDuration)); //delay(gatePauseDuration);  // Wait for this time so the gate has time to stop moving.
      }

      sendGateSwitchRelay();
      gateStopped = false;
      
      // Stop measuring as the gate has now changed direction. And did not fully open or fully close so timings will be wrong
      openingTime = 0;
      closingTime = 0;

      strlcpy(theGateStatus, "Opening", sizeof(theGateStatus));
      sendHTTPstatus("Opening");  //  Notify Displays gate is now Opening
      return;

    }

  // Finally the Gate has either Stopped, or was Fully Open or Fully Closed, so we can ask it to (Open or Close)
  // Let the Gatesensors notify the opening or closing 
  sendGateSwitchRelay();
  gateStopped = false;
  // Stop measuring as the gate has now changed direction. And did not fully open or fully close so timings will be wrong
  openingTime = 0;
  closingTime = 0;

}

uint64_t uptimeMillis() {
  return (esp_timer_get_time() / 1000);
}

int getUptime() {
  return (int)(uptimeMillis() / 10);  // Convert milliseconds to timeticks (hundredths of a second)
}

// Function to initialize the log buffer and set the data to blank
void initLogBuffer() {
  char blanklog[LOG_MSG_MAX_LEN] = { 0 };
  int i;

  for (i = 0; i < logBuffer.count; i++) {
    strncpy(logBuffer.logs[i], blanklog, LOG_MSG_MAX_LEN - 1);
  }

  logBuffer.head = 0;
  logBuffer.tail = 0;  // Tail can stay at 0 if we just want to read all
  logBuffer.count = 0;
  logBuffer.sentpos = 0;
  logBuffer.sentcount = 0;
}

void logMessage(const char* mesg) {
  // Thread-safe local buffers on the stack (unique to each core)
  char dateBuffer[32];
  char microBuffer[8];
  char fullLogBuffer[512]; // Expanded to handle large messages safely

  // Fetch timestamps safely using the thread-safe function variants
  returnDateTimeX(dateBuffer, sizeof(dateBuffer));
  returnDateTimeMicro(microBuffer, sizeof(microBuffer));

  // Assemble the final log string safely in isolated memory
  snprintf(fullLogBuffer, sizeof(fullLogBuffer), "%s.%s | %s", dateBuffer, microBuffer, mesg);

  // Protect shared hardware resources (Serial and Storage) using a Mutex
  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    
    // Store log safely without other tasks interrupting mid-write
    storeLog(fullLogBuffer);

    // Print to Serial safely
    Serial.println(fullLogBuffer);

    // Release the lock immediately for the next core to use
    xSemaphoreGive(logMutex);

  } 

}

// Function to store a new log message into memory array
void storeLog(const char* message) {

  snprintf(logBuffer.logs[logBuffer.head], LOG_MSG_MAX_LEN, "%s", message);

  if (logBuffer.sentcount == 0) {
    // First unsent entry — mark where the unsent window starts
    logBuffer.sentpos = logBuffer.head;
  } else if (logBuffer.sentcount >= LOG_BUFFER_SIZE) {
    // Unsent window is already full — this write is about to overwrite
    // the oldest unsent entry, so advance sentpos to drop it and keep
    // the window valid (still full, but shifted forward by one).
    logBuffer.sentpos = (logBuffer.sentpos + 1) % LOG_BUFFER_SIZE;
  }

  if (logBuffer.sentcount < LOG_BUFFER_SIZE) {
    logBuffer.sentcount++;
  }

  // Move the head to the next position (wrap around if necessary)
  logBuffer.head = (logBuffer.head + 1) % LOG_BUFFER_SIZE;

  if (logBuffer.count < LOG_BUFFER_SIZE) {
    logBuffer.count++;
  }

}

// Press the Gate Button via the Relay. Action: Turn On, Short Delay, Turn Off
void sendGateSwitchRelay(void) {
  
  if(debugSystem) {
    logMessage("SYS | Activating Switch Relay");
  }

  sendGateSwitchON();                               // Turn it On;
  vTaskDelay(pdMS_TO_TICKS(gateRelayDuration));     //delay(gateRelayDuration);                 // Wait for this time
  sendGateSwitchOFF(); 

}
  
// Turning Relay ON
void sendGateSwitchON(void) {
  digitalWrite(gateRelaySwitchPin, HIGH);           // Turn it On;
}

// Turning Relay OFF
void sendGateSwitchOFF(void) {
  digitalWrite(gateRelaySwitchPin, LOW);            // Turn it Off;
}

void setOppositeGateStatus(void) {
  
  if (wasOpening) {
    wasOpening = false;
    strlcpy(theGateStatus, "Opening", sizeof(theGateStatus));
    addToQueue("0.0.0.0", "", "Opening");
  }
  
  if (wasClosing) {
    wasClosing = false;
    strlcpy(theGateStatus, "Closing", sizeof(theGateStatus));
    addToQueue("0.0.0.0", "", "Closing");
  }
  
  openingTime = 0;
  closingTime = 0;
  gateStopped = false;

}

// Make the gate move in the same direction before it was stopped.
void makeGateContinueMoving(void) {

  // Check that the gate has stopped, and is not fully open or fully closed
  if (gateStopped && gateClosed == false && gateOpen == false) {

    sendGateSwitchRelay();                               // Manully Make Gate Move again (Oposite Direction)
    vTaskDelay(pdMS_TO_TICKS(gatePauseDuration));        //delay(gatePauseDuration);  // Wait for this time so the gate has time to start moving.
    sendGateSwitchRelay();                               // Manually Make Gate Move in the same direction after it was stopped.

    if (wasOpening) {
      wasOpening = false;
      strlcpy(theGateStatus, "Opening", sizeof(theGateStatus));
      sendHTTPstatus("Opening");                                  // Notify Displays that the Gate is now Opening again.
    }

    if (wasClosing) {
      wasClosing = false;
      strlcpy(theGateStatus, "Closing", sizeof(theGateStatus));
      sendHTTPstatus("Closing");                                  // Notify Displays that the Gate is now Closing again.
    }

    openingTime = 0;
    closingTime = 0;
    gateStopped = false;
  }
}

// This routine can be called if the gate receives a notification that the radar has picked up some object in the way and we dont want the gate to hit it.
void makeGateStopMoving(void) {

  if (useSmartSwitch) {

    if (strncmp(theGateStatus, "Opening", 7) == 0 || strncmp(theGateStatus, "Closing", 7) == 0) {

      if (strncmp(theGateStatus, "Closing", 7) == 0) {
        wasOpening = false;
        wasClosing = true;
      }

      if (strncmp(theGateStatus, "Opening", 7) == 0) {
        wasOpening = true;
        wasClosing = false;
      }

      sendGateSwitchRelay();  // Make Gate Stop First.

      strlcpy(theGateStatus, "Stopped", sizeof(theGateStatus));
      sendHTTPstatus("Stopped");  // Notify Displays that the Gate has stopped moving

      checkAlert = false;        // Turn off Alert
      gateOpen = true;           // Gate is NOT open
      gateClosed = false;        // Gate is CLOSED
      gateStopped = true;        // Gate is NOT Moving
      closingTime = 0;           // Reset Closing Time
      openingTime = 0;           // Reset Opening Time
      autoCloseTriggered = false;  // Turn off autoClose if it was already running

    }
  }
}

void storeGraph() {
}

bool isWifiNetworkHealthy() {
    // Is the Wi-Fi physically disconnected?
    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }

    // Is the master's own signal in the drop-out zone?
    if ((int8_t)WiFi.RSSI() <= -90) {
        // -90 dBm or worse means the master itself is about to disconnect.
        // It will drop packets locally, so we cannot trust network metrics right now.
        return false; 
    }

    return true; // Local connection is stable and trustworthy
}

// Simply queueing any new requests each to to be kicked off
void backgroundQueueWorker(void* parameter) {
  char localMsgBuffer[128] = {0};
    
  while (1) {
    
    // If Wi-Fi is not connected, yield and wait.
    if (WiFi.status() != WL_CONNECTED) {
      vTaskDelay(pdMS_TO_TICKS(1000)); // Wait 1 second before checking Wi-Fi status again
      continue;  // Jumps back to the top of the while(1) loop
    }

    // BACKOFF GUARD: If the async network client is actively transmitting a payload,
    // Do not pull a new job yet. Yield CPU control and let the client finish.
    if (isAsyncClientBusy) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }

    RequestQueue currentJob;

    // system IDLE task to run and feed the Watchdog Timer natively with 0% CPU waste.
    // use pdMS_TO_TICKS(5000) to periodically run outside of this:
    if (xQueueReceive(espRequestQueue, &currentJob, portMAX_DELAY) == pdTRUE) {  
    
      // Ensure that null termination is guaranteed
      currentJob.request[sizeof(currentJob.request) - 1] = '\0';
      currentJob.ip[sizeof(currentJob.ip) - 1] = '\0';
      currentJob.hostname[sizeof(currentJob.hostname) - 1] = '\0';

      IPAddress addr;
      if (addr.fromString(currentJob.ip)) {  // Ensure the IP string parses successfully

        if (currentJob.request[0] != '\0') {

          if (debugQueue) {
              snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | QUEUE %u Now Running %s", currentJob.position, currentJob.request);
              logMessage(localMsgBuffer);
          }
          
          // ACTION PROCESSING TREE
          if (strcasecmp(currentJob.request, "ping") == 0) {
              triggerPingByIP(currentJob.ip);
          } else if (strcasecmp(currentJob.request, "press") == 0) {
              sendGateSwitch();
          } else if (strcasecmp(currentJob.request, "reboot") == 0) {
              rebootDevice("User Requested");
          } else if (strcasecmp(currentJob.request, "mdns") == 0) {
              // Safely schedules an mDNS discovery job onto the secondary worker thread
              triggerRediscoveryByIP(currentJob.ip);
          } else if (strcasecmp(currentJob.request, "reregister") == 0 || strcasecmp(currentJob.request, "status") == 0) {
              if (currentJob.hostname[0] != '\0') {
                sendHTTPrequest(currentJob.request, addr, currentJob.hostname);
              } 
          } else {
              
              // Send A global message to all registered display devices
              sendHTTPstatus(currentJob.request);

          }
        } else {
          if(debugSystem) {
            char errBuf[96];
            snprintf(errBuf, sizeof(errBuf), "SYS | QUEUE ERROR: Blank Request '%s' for job ip '%s', dropped", currentJob.request, currentJob.ip);
            logMessage(errBuf);   // unconditional — always logged, not gated behind debugQueue
          }
        }
      } else {
        if(debugSystem) {
          char errBuf[96];
          snprintf(errBuf, sizeof(errBuf), "SYS | QUEUE ERROR: Malformed IP '%s' for job '%s', dropped", currentJob.ip, currentJob.request);
          logMessage(errBuf);   // unconditional — always logged, not gated behind debugQueue
        }
      }
    
      // Prevent radio buffer flooding
      vTaskDelay(pdMS_TO_TICKS(100));  
    } 

    // Extra heartbeat breathing room slice
    vTaskDelay(pdMS_TO_TICKS(10));

  } // While
}


void addToQueue(const char* new_ip, const char* new_hostname, const char* new_request) {
    if (espRequestQueue == NULL) return;

    RequestQueue item{};

    // Safely copy string data and force null termination
    strncpy(item.ip, new_ip ? new_ip : "", sizeof(item.ip) - 1);
    item.ip[sizeof(item.ip) - 1] = '\0';

    strncpy(item.hostname, new_hostname ? new_hostname : "", sizeof(item.hostname) - 1);
    item.hostname[sizeof(item.hostname) - 1] = '\0';

    strncpy(item.request, new_request ? new_request : "", sizeof(item.request) - 1);
    item.request[sizeof(item.request) - 1] = '\0';
    
    // Thread-Safe ID Assignment: Use an atomic block or a brief portMUX lock 
    //portMUX_TYPE myMutex = portMUX_INITIALIZER_UNLOCKED;
    // Now genuinely thread/core-safe — all callers contend on the same lock
    portENTER_CRITICAL(&queueSlotMux);
    nextQueueSlot++;
    item.position = nextQueueSlot;
    portEXIT_CRITICAL(&queueSlotMux);
    
    // Thread-Safe Atomic Queue Write
    if (xQueueSend(espRequestQueue, &item, 0) == pdTRUE) {
        if (debugQueue) {
            char localMsgBuffer[128] = {0}; 
            unsigned int currentItems = uxQueueMessagesWaiting(espRequestQueue);

            if (strcmp(item.ip, "0.0.0.0") == 0) {
                snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | QUEUE %u.%u Added %s", item.position, currentItems, item.request);
            } else {
                snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | QUEUE %u.%u Added %s for %s", item.position, currentItems, item.request, item.ip);
            }
            logMessage(localMsgBuffer);
        }
    }  
    // Handle queue saturation cleanly
    else {
        RequestQueue discardedItem;

        // Eject the single oldest item instantly from the front
        if (xQueueReceive(espRequestQueue, &discardedItem, 0) == pdTRUE) {
            if (debugQueue) {
                char localMsgBADBuffer[128]; 
                snprintf(localMsgBADBuffer, sizeof(localMsgBADBuffer), "--- | QUEUE Hit Max (%u Items) - Dropping Oldest", (unsigned int)MAX_QUEUE_SIZE);
                logMessage(localMsgBADBuffer);
            }
        }//Read from Queue

        // Retry the push and check the result to ensure it wasn't sniped by another core
        if (xQueueSend(espRequestQueue, &item, 0) != pdTRUE) {
            if (debugQueue) {
                logMessage("SYS | QUEUE ERROR: Failed to insert item after drop purge.");
            }
        }
    }//Write to Queue
}

void returnDateTimeX(char* output, size_t size) {
  time_t epochTime = time(NULL);
  struct tm timeinfo;
  localtime_r(&epochTime, &timeinfo);
  strftime(output, size, "%a %d %b %Y %H:%M:%S", &timeinfo);
}

void returnDateTimeMicro(char* output, size_t size) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  snprintf(output, size, "%04ld", (long)(tv.tv_usec / 1000));
}

// Function to return the Date and Time as a String EG: Sun 22 Feb 2026 08:37:00
char* returnDateTime() {
  time_t epochTime = time(NULL);
  struct tm timeinfo;

  localtime_r(&epochTime, &timeinfo);

  static char timeValue[32];
  strftime(timeValue, sizeof(timeValue), "%a %d %b %Y %H:%M:%S", &timeinfo);

  return timeValue;
}

// Function to return the Date and Time as a String EG: 22-02-2026 08:37:05
char* returnMinDateTime() {

  struct tm timeinfo;
  time_t epochTime = time(NULL);
  localtime_r(&epochTime, &timeinfo);

  static char theTime[26];
  strftime(theTime, sizeof(theTime), "%d-%m-%Y %H:%M:%S", &timeinfo);

  return theTime;
}

// Function to return the Date and Time as a String EG: Sunday 22 February 2026 09:46:02 GMT
char* returnFullDateTime() {

  struct tm timeinfo;
  time_t epochTime = time(NULL);

  localtime_r(&epochTime, &timeinfo);

  static char theTime[64];
  strftime(theTime, sizeof(theTime), "%A %d %B %Y %H:%M:%S %Z", &timeinfo);

  return theTime;
}


// Function to return the Time as a String EG: 08:37:05
char* returnTime() {
  time_t epochTime = time(NULL);
  
  struct tm timeinfo;
  localtime_r(&epochTime, &timeinfo);

  // 'static' ensures the memory isn't cleared when the function ends
  static char timeValue[10];
  strftime(timeValue, sizeof(timeValue), "%H:%M:%S", &timeinfo);

  return timeValue;
}

// Function to return the Time as a String EG: 08:37:05
char* returnMinTime() {

  time_t epochTime = time(NULL);
  struct tm timeinfo;
  localtime_r(&epochTime, &timeinfo);

  // 'static' ensures the memory isn't cleared when the function ends
  static char timeValue[8];
  strftime(timeValue, sizeof(timeValue), "%H:%M", &timeinfo);

  return timeValue;

}

// Update Date and Time with NTP Server
void updateNTP() { 
  struct tm timeinfo; 
  
  // Update the Devices Date And Time via Wifi using a UDP NTP Server 
  if (WiFi.status() == WL_CONNECTED) { 
    
    char ntpLogMessage[64] = {0};
    // Attempt to sync up to 3 times (initial attempt + 2 retries)
    for (int attempt = 1; attempt <= 3; attempt++) {
      if (getLocalTime(&timeinfo, 5000)) { // 8sec timeout
        syncSuccess = true;
        break; // Exit loop early if successful
      }
      
      snprintf(ntpLogMessage, sizeof(ntpLogMessage), "NTP Sync Failed. Attempt #%d - Retrying", attempt);
      logMessage(ntpLogMessage);
      delay(1000); // Short delay between retries 1 second.
    }
    
    if (syncSuccess) { 
      snprintf(ntpLogMessage, sizeof(ntpLogMessage), "The System Clock using %s has now Synchronised with %s", myTimeZone, NTPServer); 
      logMessage(ntpLogMessage); 
    } else { 
      snprintf(ntpLogMessage, sizeof(ntpLogMessage), "The System Clock failed Synchronising with %s after 3 attempts", NTPServer); 
      logMessage(ntpLogMessage); 
    } 
  } 
}

void insert_commas(char* dest, double value, int precision) {
    char raw[32];
    // Format the number to a string first
    snprintf(raw, sizeof(raw), "%.*f", precision, value);

    char* dot = strchr(raw, '.');
    int len = dot ? (int)(dot - raw) : (int)strlen(raw);
    int commas = (len - 1) / 3;
    int out_idx = 0;

    for (int i = 0; i < (int)strlen(raw); i++) {
        dest[out_idx++] = raw[i];
        // Insert comma if we are in the integer part and at the right position
        if (i < len - 1 && (len - 1 - i) % 3 == 0) {
            dest[out_idx++] = ',';
        }
    }
    dest[out_idx] = '\0';
}

char* formatAsBytes(size_t bytes) {
    static char buf[40];  
    double dBytes = (double)bytes;

    char numBuf[32];
    insert_commas(numBuf, dBytes, 0);
    snprintf(buf, sizeof(buf), "%s Bytes", numBuf);

    return buf;
}

char* formatAsSize(size_t bytes) {
    static char buf[40];  
    const char* units[] = { "B", "KB", "MB", "GB", "TB" };
    int i = 0;
    double dBytes = (double)bytes;

    while (dBytes >= 1024 && i < 4) {
        dBytes /= 1024;
        i++;
    }

    char numBuf[32];
    insert_commas(numBuf, dBytes, (i == 0 ? 0 : 2));
    snprintf(buf, sizeof(buf), "%s %s", numBuf, units[i]);

    return buf;
}

String returnCPUTemp() {
  float temp = temperatureRead();
  if (!isnan(temp)) {
    return String(temp);
  }
  return String();
}

void triggerPingByIP(const char* searchIP) {
    if (searchIP == nullptr || searchIP[0] == '\0') return;
    if (strcmp(searchIP, "0.0.0.0") == 0 || strcasecmp(searchIP, "::") == 0 ) return;

    size_t heapBefore = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    DeviceRegister* targetDevice = nullptr;
    int32_t rssi = WiFi.RSSI(); 

    // Query via the IP map (Zero Allocations)
    {
        FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
        if (lock.isLocked()) {
            std::string_view ip_key(searchIP);
            auto it = ip_lookup_map.find(ip_key);
            if (it != ip_lookup_map.end()) {
                targetDevice = it->second;
            }
        }
    }

    // If the device isn't tracked or is a null pointer, exit immediately
    if (targetDevice == nullptr) return;

    // RUN PING WORK OUTSIDE THE MUTEX (Keeps system threads free)
    byte packetCount = 1;
    uint16_t adaptiveTimeout = getLocalTimeoutByRSSI(rssi);
    
    // Execute network ping
    bool pingWorked = Ping.pingMs(searchIP, packetCount, adaptiveTimeout);
    float currentLatency = pingWorked ? (float)Ping.averageTime() : -1.0f;
 
    {
        FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
        if (lock.isLocked()) {
            // Update tracking statistics directly via our saved pointer
            targetDevice->failed = !pingWorked;
            targetDevice->failCount = !pingWorked ? (targetDevice->failCount + 1) : 0;

            // Push latest latency to the history matrix array
            targetDevice->latencyHistory[targetDevice->historyIdx] = currentLatency;
            targetDevice->historyIdx = (targetDevice->historyIdx + 1) % 5;

            // Compute statistics loop
            float latencySum = 0.0f;
            int validPacketsCount = 0;
            float totalDroppedPackets = 0.0f; // Made float to prevent math precision loss

            for (int i = 0; i < 5; i++) {
                if (targetDevice->latencyHistory[i] >= 0.0f) {
                    latencySum += targetDevice->latencyHistory[i];
                    validPacketsCount++;
                } else if (targetDevice->latencyHistory[i] == -1.0f) {
                    totalDroppedPackets += 1.0f;
                }
            }

            // Calculate metric markers safely
            targetDevice->packetLossPercent = (totalDroppedPackets / 5.0f) * 100.0f;

            if (validPacketsCount > 0) {
                targetDevice->avgLatency = latencySum / (float)validPacketsCount;
                targetDevice->lastLatency = currentLatency;
            } else {
                targetDevice->avgLatency = 0.0f;
                targetDevice->lastLatency = 0.0f;
                targetDevice->unstable = true; 
            }
        }
    }

    char localLogBuf[192] = { 0 };
    if (pingWorked) {
      
      if (debugPing) {
            snprintf(localLogBuf, sizeof(localLogBuf), "--> | PING %s %s (using %d dBm max %u ms) Response %.1f ms", targetDevice->hostname, searchIP, rssi, adaptiveTimeout, currentLatency);
            logMessage(localLogBuf);
      }
    
    } else {

      // Advise PING failure
      if (debugPing) {
          snprintf(localLogBuf, sizeof(localLogBuf), "--> | PING %s %s (using %d dBm) TIMEOUT %u ms", targetDevice->hostname, searchIP, rssi, adaptiveTimeout);
          logMessage(localLogBuf);
      }

      // If the Gateway PING failed, then maybe WIFI needs to be reconnected, IF Wifi Fails to Connect, then Reboot as a a last resourt
      if (strcasecmp(targetDevice->type, "gateway") == 0) {
          if (adaptiveTimeout >= 500) {
              disableMDNS();
              disconnectWifi();
              delay(2000);
              reconnectWifi();
              delay(2000);
              if (WiFi.status() != WL_CONNECTED) {
                  snprintf(localLogBuf, sizeof(localLogBuf), "SYS | WIFI Gateway %s | %d dBm %u ms | REBOOTING Due to a Degraded Network Connection", searchIP, rssi, adaptiveTimeout);
                  logMessage(localLogBuf);
                  rebootDevice("Bad Gateway");
              }
              enableMDNS();
          }
      }// Gateway Failed
    
    } // Ping Failed

    if(debugMemory) {
      size_t heapAfter = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      char leakLog[100];
      snprintf(leakLog, sizeof(leakLog), "SYS | MEMORY [triggerPingByIP] Free: %u -> %u (delta %ld)", (unsigned)heapBefore, (unsigned)heapAfter, (long)heapAfter - (long)heapBefore);
      logMessage(leakLog);
    }
}

void triggerRediscoveryByIP(const char* failedIP) { 
    if (failedIP == nullptr || failedIP[0] == '\0') return;

    unsigned long now = millis();
    DeviceRegister* targetDevice = nullptr;

    // LOOKUP: Search directly via the IP tracking map (Zero Allocations)
    {
        FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
        if (lock.isLocked()) {
            std::string_view ip_key(failedIP);
            auto it = ip_lookup_map.find(ip_key);
            if (it != ip_lookup_map.end()) {
                DeviceRegister* device = it->second;
                
                // CRITERIA & THROTTLING CHECKS (Evaluated under the single lock)
                if (device != nullptr && (now - device->lastRecoveryAttempt > 30000)) {
                    if (strcasecmp(device->type, "gateway") != 0) {
                        device->failed = true;
                        targetDevice = device; // Save pointer to handle outside the lock
                    }
                }
            }
        }
    }

    // Exit immediately if the device wasn't found, was a gateway, or was throttled
    if (targetDevice == nullptr) return;

    if (debugMDNS) {
        char localMdnsLog[128] = { 0 };
        snprintf(localMdnsLog, sizeof(localMdnsLog), "---> | MDNS %s | Triggering mDNS Host Lookup for %s", failedIP, targetDevice->hostname);
        logMessage(localMdnsLog);
    }

    // Safely dispatch the recovery job using the direct pointer we preserved
    // This removes the entire second map search and second mutex lock entirely!
    triggerNonBlockingRecovery(targetDevice);
}

// Internal helper — assumes devicesMutex is already held by the caller.
// Updates an existing device's fields in place and keeps ip_lookup_map in sync.
static void updateDeviceInternal(DeviceRegister* device, const char* ip, const char* token, const char* type, int8_t dBm, bool monitored) {

    bool ipChanged = (strcmp(device->ip, ip) != 0);

    if (ipChanged && device->ip[0] != '\0') {
        auto oldIpIt = ip_lookup_map.find(std::string_view(device->ip));
        if (oldIpIt != ip_lookup_map.end()) {
            ip_lookup_map.erase(oldIpIt);
        }
    }

    strlcpy(device->token, token, sizeof(device->token));
    strlcpy(device->ip, ip, sizeof(device->ip));
    strlcpy(device->type, type, sizeof(device->type));

    device->monitored = monitored;
    device->failed = false;
    device->dBm = dBm;
    device->isRegistering = false;
    device->lastRegistrationTime = millis();

    std::string_view ip_key_view(device->ip);
    auto ip_it = ip_lookup_map.find(ip_key_view);

    if (ip_it != ip_lookup_map.end()) {
        ip_it->second = device;
    } else {
        ip_lookup_map.insert_or_assign(std::string(ip_key_view), device);
    }
}

void addOrUpdateDevice(const char* hostname, const char* hostnamelocal, const char* ip, const char* token, const char* type, int8_t dBm, bool monitored) {

    if (hostname == nullptr || ip == nullptr || token == nullptr || type == nullptr) return;
    if (hostname[0] == '\0' || ip[0] == '\0') return;

    char hostnamelow[33] = {0};
    toLowerCaseNew(hostname, hostnamelow, 33);

    if (devicesMutex == NULL) return;

    // --- First pass: update in place if the device already exists ---
    {
        FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
        if (lock.isLocked()) {

            std::string_view key(hostnamelow);
            auto it = device_lookup_map.find(key);

            if (it != device_lookup_map.end() && it->second != nullptr) {
                updateDeviceInternal(it->second, ip, token, type, dBm, monitored);
                return; // done — existing device updated, lock releases automatically
            }
        }
    } // lock released here regardless of which branch was taken

    // --- Device doesn't exist yet — need hostnamelocal to register a new one ---
    if (hostnamelocal == nullptr || hostnamelocal[0] == '\0') return;

    DeviceRegister* newDevice = new DeviceRegister();

    newDevice->historyIdx = 0;
    for (int i = 0; i < 5; i++) {
        newDevice->latencyHistory[i] = 0.0f;
    }
    newDevice->lastLatency = 0;
    newDevice->active = true;

    strlcpy(newDevice->token, token, sizeof(newDevice->token));
    strlcpy(newDevice->ip, ip, sizeof(newDevice->ip));
    strlcpy(newDevice->hostname, hostnamelow, sizeof(newDevice->hostname));
    strlcpy(newDevice->hostnamelocal, hostnamelocal, sizeof(newDevice->hostnamelocal));
    strlcpy(newDevice->type, type, sizeof(newDevice->type));

    newDevice->monitored = monitored;
    newDevice->unstable = false;
    newDevice->failed = false;
    newDevice->dead = false;
    newDevice->dBm = dBm;

    newDevice->isRegistering = false;
    newDevice->lastRegistrationTime = 0;
    newDevice->mDNSTaskRunning = false;
    newDevice->nextRecoveryAllowed = 0;

    if (strcasecmp(ip, "0.0.0.0") == 0 || strcasecmp(ip, "::") == 0) {
        newDevice->failed = true;
    }

    {
        FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
        if (lock.isLocked()) {

            // Re-check under lock — another task may have registered this
            // hostname between our first check above and now.
            std::string_view key(newDevice->hostname);
            auto it = device_lookup_map.find(key);

            if (it != device_lookup_map.end() && it->second != nullptr) {
                // Lost the race — update the existing entry instead, discard newDevice.
                updateDeviceInternal(it->second, ip, token, type, dBm, monitored);
                delete newDevice;
                return;
            }

            if (active_devices.size() < MAX_DEVICES) {
                active_devices.push_back(newDevice);
                device_lookup_map[newDevice->hostname] = newDevice;
                ip_lookup_map[newDevice->ip] = newDevice;
            } else {
                delete newDevice;
                if (debugMDNS) {
                    char localMsgBuffer[96];
                    snprintf(localMsgBuffer, sizeof(localMsgBuffer), "SYS | ERROR: Max %d Devices Reached. Registration for %s was rejected", MAX_DEVICES, hostnamelow);
                    logMessage(localMsgBuffer);
                }
            }

        } else {
            delete newDevice;
        }
    }
}

void checkDeadAndMissedPings() {
    if (!isWifiNetworkHealthy()) return;
    if (devicesMutex == NULL) return;

    // Temporary local stack buffer to track which devices need recovery
    std::vector<DeviceRegister*> recoveryTargets;
    unsigned long now = millis();

    // Lock the collection briefly to evaluate status states
    {
        FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
        if (lock.isLocked()) {

            for (auto *device : active_devices) {
                if (device == nullptr) continue; // Always protect against null allocations

                // Skip health monitoring if mDNS is actively running or cooling down
                if (device->mDNSTaskRunning || now < device->nextRecoveryAllowed) {
                    continue;
                }

                // Gateways are hardcoded anchors, skip their validation
                if (strcasecmp(device->type, "gateway") != 0) {
                    // If consecutive pings have failed, tag it for recovery
                    if (device->failed) {
                        recoveryTargets.push_back(device);
                    }
                }
            }
        }
    } // lock releases automatically here

    // Run the recovery triggers completely outside the mutex boundary!
    // No more deadlocks or thread cross-locking friction.
    for (auto *device : recoveryTargets) {
        triggerNonBlockingRecovery(device);

        // Brief slice yield to maintain core pacing stability
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


void broadcastTelemetryData() {
    
    char localMessageBuffer[256] = {0}; 

    snprintf(localMessageBuffer, sizeof(localMessageBuffer), 
             "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%d|%s|%s|%s", 
             charGateOpen,           // 0
             theGateStatus,          // 1
             getBME280temp(),        // 2
             getBME280humidity(),    // 3
             getBME280pressure(),    // 4
             lastTimeOpened,         // 5
             lastTimeClosed,         // 6
             getMemoryHeap(),        // 7
             getMemoryBlock(),       // 8
             returnTime(),           // 9
             returnFullDateTime(),   // 10
             logBuffer.sentcount,    // 11
             theBoxStatus,           // 12
             lastBoxOpened,          // 13
             lastBoxClosed);         // 14

    events.send(localMessageBuffer, "events"); 
}

void permanentmDNSRecoveryWorker(void *pvParameters) {
    char msgMDNSbuffer[128] = {0};
    while (1) {
        if (WiFi.status() != WL_CONNECTED) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        if (enabledMDNS == false) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        mDNSJob job;
        // Task blocks here automatically until a hostname arrives in the queue.
        if (xQueueReceive(mDNSRecoveryQueue, &job, portMAX_DELAY) == pdTRUE) {
            // Run the slow mDNS discovery completely UNPROTECTED.
            // This can take up to 2 seconds. The server thread runs free!
            IPAddress newIP = findHost(job.hostname);
            unsigned long currentMillis = millis();

            // Briefly lock the system map index to commit the network changes
            {
                FreeRTOSRAIILock lock(devicesMutex, portMAX_DELAY);
                if (lock.isLocked()) {
                    std::string_view key(job.hostname);
                    auto it = device_lookup_map.find(key);
                    if (it != device_lookup_map.end() && it->second != nullptr) {
                        DeviceRegister* device = it->second;

                        // FIX: Safe parsing fallback. If it fails, oldIP becomes 0.0.0.0, which is fine!
                        IPAddress oldIP;
                        if (!oldIP.fromString(device->ip)) {
                            oldIP = IPAddress(0, 0, 0, 0);
                        }

                        if (newIP != oldIP && newIP != IPAddress(0, 0, 0, 0)) {
                            // Update IP address safely without padding overflows
                            getIP(newIP, device->ip, sizeof(device->ip));

                            // Reset device records under mutex boundary protection
                            device->dead = false;
                            device->failed = false;
                            device->failCount = 0;
                            device->lastRecoveryAttempt = 0;
                            device->nextRecoveryAllowed = 0;
                            //device->pingsSent = 0;

                            if (debugMDNS) {
                                snprintf(msgMDNSbuffer, sizeof(msgMDNSbuffer), "--- | MDNS %s Device %s now has a new IP Address %s", device->type, device->hostname, device->ip);
                                logMessage(msgMDNSbuffer);
                            }
                            device->isRegistering = true;
                            addToQueue(device->ip, device->hostname, "reregister");
                        } else if (newIP == IPAddress(0, 0, 0, 0)) {
                            device->failed = true;
                            // Set a 5-minute throttling backoff directly on the device
                            // so checkDeadAndMissedPings() doesn't hammer the queue instantly again
                            device->nextRecoveryAllowed = currentMillis + PING_INTERVAL;
                            if (debugMDNS) {
                                snprintf(msgMDNSbuffer, sizeof(msgMDNSbuffer), "--- | MDNS %s Device %s %s is OFFLINE ", device->type, device->hostname, device->ip);
                                logMessage(msgMDNSbuffer);
                            }
                        } else {
                            // Means newIP == oldIP (Device IP hasn't shifted, but it's responding to mDNS again)
                            device->dead = false;
                            device->failed = false;
                            device->failCount = 0;
                            device->lastRecoveryAttempt = 0;
                            device->nextRecoveryAllowed = 0;
                            if (debugMDNS) {
                                snprintf(msgMDNSbuffer, sizeof(msgMDNSbuffer), "--- | MDNS %s Device %s %s is back ONLINE", device->type, device->hostname, device->ip);
                                logMessage(msgMDNSbuffer);
                            }
                        }
                        // Always release the tracking execution flags before unlocking
                        device->lastRecoveryAttempt = currentMillis;
                        device->mDNSTaskRunning = false;
                    }
                }
            } // lock releases automatically here
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


void printMemoryTable() {

  // IF snmp is not running then get the values again.
  if (enableSNMP == false) {
    totalHeapBytes = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    maxBlockBytes  = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  }
  float fragmentation = 100.0f * (1.0f - ((float)maxBlockBytes / totalHeapBytes));

  char heapStr[21];
  char blockStr[21];
  char fragStr[14];

  int val_heap = snprintf(heapStr, sizeof(heapStr), "%s", formatAsBytes(totalHeapBytes));
  int val_block =  snprintf(blockStr, sizeof(blockStr), "%s", formatAsBytes(maxBlockBytes));
  int val_frag = snprintf(fragStr, sizeof(fragStr), "%.1f%%", fragmentation);

  int pad_heapL = (20 - val_heap) / 2;
  if (pad_heapL < 0) pad_heapL = 0;
  int pad_heapR = 20 - val_heap - pad_heapL;

  int pad_blockL = (20 - val_block) / 2;
  if (pad_blockL < 0) pad_blockL = 0;
  int pad_blockR = 20 - val_block - pad_blockL;

  int pad_fragL = (13 - val_frag) / 2;
  if (pad_fragL < 0) pad_fragL = 0;
  int pad_fragR = 13 - val_frag - pad_fragL;

  char localMsgBuffer[96] = {0};

  logMessage("--------------------------------------------------------------");
  logMessage("  Free Memory Heap   |  Free Memory Blocks  |  Fragmentation |");
  snprintf(localMsgBuffer, sizeof(localMsgBuffer), "%*s%s%*s | %*s%s%*s | %*s%s%*s  |",  pad_heapL, "", heapStr, pad_heapR, "",  pad_blockL, "", blockStr, pad_blockR, "",  pad_fragL, "", fragStr, pad_fragR, "");
  logMessage(localMsgBuffer);
  logMessage("--------------------------------------------------------------");

}

bool is_valid_char(char c) {
    // Check if the character is a digit or an uppercase letter
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')) {
        return true;
    }
    return false;
}

bool check_buffer(const char* buffer) {
    // Iterate through the buffer
    size_t length = strlen(buffer);
    for (size_t i = 0; i < length; ++i) {
        if (!is_valid_char(buffer[i])) {
            return false; // Return false if an invalid character is found
        }
    }
    return true; // Return true if all characters are valid
}


void checkLowHeapFailsafe() {
  size_t freeHeap = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

  if (freeHeap < LOW_HEAP_REBOOT_THRESHOLD) {
    char rebootMsg[100];
    snprintf(rebootMsg, sizeof(rebootMsg), "*** | FAILSAFE: Free heap %u bytes below threshold %u, rebooting to recover", (unsigned)freeHeap, (unsigned)LOW_HEAP_REBOOT_THRESHOLD);
    logMessage(rebootMsg);

    // Give the log message and any in-flight network activity a moment to flush
    delay(500);

    rebootDevice("Low Heap Failsafe");
  }
}


// **************************************************** LOOP *************************************************************************************
void loop(void) {

  // Check if we are at the start of a minute (second 00)
  unsigned long epochTime = time(NULL);
  unsigned long now = millis();

  if (tempTimerFlag) {
    readBMETempValues();
    tempTimerFlag = false;
  }

  if (enableSNMP) {
    if (now - lastSNMPUpdateTime >= SNMP_UPDATE_INTERVAL) {
      if (xSemaphoreTake(snmpMutex, portMAX_DELAY) == pdTRUE) {
        // Safe to update multiple values at once
        updateSNMPvalues();
        xSemaphoreGive(snmpMutex);
        lastSNMPUpdateTime += SNMP_UPDATE_INTERVAL;
        sysUptime = getUptime();
      }
    }
  }
  
  // Log Memory Details every few minutes.
  if(debugMemory) {
    if(millis() - previousMemoryMillis >= MemoryInterval) {
      logHeapFragmentation();
      checkLowHeapFailsafe();
      previousMemoryMillis = millis();
    }
  }

  // if WiFi is down, try reconnecting after a little time.
  if ((WiFi.status() != WL_CONNECTED) && (millis() - previousWiFiMillis >= WiFiInterval)) {
    
    disableMDNS();
    disconnectWifi();
    reconnectWifi();

    if(WiFi.status() == WL_CONNECTED) {
      enableMDNS();
      masterDBM = (int8_t)WiFi.RSSI();
      getWifiIP();
      updateNTP();
      previousWiFiMillis = millis();
    }

  }

  // the gate is Open, it has to wait a little bit and then automatically close.
  // If the gate stops , then autoclose is disabled.
  
  if (WiFi.status() == WL_CONNECTED) {

    // Run the testing functions.
    if (testHTTPsensor[0] != '\0') {
      if (strcasecmp(testHTTPsensor, "Open") == 0) {
        openGateStateChanged = true;
        openLastDebounceTime = millis() - debounceDelay;
      }
      if (strcasecmp(testHTTPsensor, "closed") == 0) {
        closedGateStateChanged = true;
        closedLastDebounceTime = millis() - debounceDelay;
      }
      // clear out the testsensor
      memset(testHTTPsensor, 0, sizeof(testHTTPsensor));
    }
     
    // openGateStateChanged has priority in the main loop, so we need to ensure that its priority is maintained.

    if (!openGateStateChanged) {
      terminateLongSessions();              // Remove any Web sessions that exceeed the SESSION_TIMEOUT
      checkDevicesPing();             // Ping Devices to check that they are still alive
      checkDeadAndMissedPings();      // If devices Are Down, then rediscover them again
      performHourlyReRegister();      // Ensure All Devices are Reregistered and get New Tokens.
      checkSchedule();                // Run Tasks at set Times.
    } // No GateChanged

    if(!openGateStateChanged) {
      if ((millis() - eventLastTime) > eventTimerDelay) {
        broadcastTelemetryData();     // Send Details via Session Events
        eventLastTime = millis();
      }
    }

    if(!openGateStateChanged) {
      // Send the Log Messages back to the client.
      if  ((millis() - sendLogsLastTime) > sendLogsTimerDelay) {
        bool updatesAvailable = false;
    
        if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      
          int currentSentCount = logBuffer.sentcount;
          int currentSentPos   = logBuffer.sentpos;
        
          if (currentSentCount > 0) {
            char lineBuffer[LOG_MSG_MAX_LEN + 16]; // room for "<p>", "</p>\n", null terminator

            for (int i = 0; i < currentSentCount; i++) {
              int index = (currentSentPos + i) % LOG_BUFFER_SIZE;
              snprintf(lineBuffer, sizeof(lineBuffer), "<p>%s</p>\n", logBuffer.logs[index]);
              logevents.send(lineBuffer, "logs");
            }

            logBuffer.sentpos = (logBuffer.sentpos + logBuffer.sentcount) % LOG_BUFFER_SIZE;
            logBuffer.sentcount = 0;
          }
          xSemaphoreGive(logMutex);
        }
    
        // Always update the timer regardless of whether logs were sent
        sendLogsLastTime = millis();
      }
    }
  }  // Wifi is Connected
  
  char localMsgBuffer[160] ={0};

  // Send an alert message if gate has not closed or opened in a certain amount of time.
  if (checkAlert) {
    now = millis();

    if (strncasecmp(theGateStatus, "Opening", 7) == 0) {
      if (openingTime > 0 && (now - openingTime >= maxTimeToOpenAlarm)) {
      
        char localTimeBuffer[24] = { 0 };
        getFormattedTime(maxTimeToOpenAlarm, localTimeBuffer, sizeof(localTimeBuffer));
        snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | ALARM The Gate has taken too long to fully open. More Than %s", localTimeBuffer);
        logMessage(localMsgBuffer);

        sendHTTPstatus("GateAlarmOpen");
        checkAlert = false;  // We only want 1 message sent
      }
    }
  
    if (strncasecmp(theGateStatus, "Closing", 7) == 0) {
      if (closingTime > 0 && (now - closingTime >= maxTimeToCloseAlarm)) {
      
        char localTimeBuffer[24] = { 0 };

        getFormattedTime(maxTimeToCloseAlarm, localTimeBuffer, sizeof(localTimeBuffer));
        snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | ALARM The Gate has taken too long to Close. More than %s", localTimeBuffer);
        logMessage(localMsgBuffer);
      
        sendHTTPstatus("GateAlarmClose");
        checkAlert = false;  // We only want 1 message sent
      }
    }

  } // Alert

  // Send an alert message if lid has not been closed after a certain amount of time.
  if (checkBoxAlert) {
    now = millis();
    if (boxOpenTime > 0 && (now - boxOpenTime >= maxBoxOpenAlarm)) {
        snprintf(localMsgBuffer, sizeof(localMsgBuffer), "---| BOX Lid has taken too long to be Closed");
        sendHTTPstatus("BoxAlarmOpen");
        checkBoxAlert = false;  // We only want 1 message sent
    }
  }

  // Check if the Gate Open Switch Sensor state has changed
  if (openGateStateChanged) {
    
    // Disable interrupts briefly to safely read the state
    noInterrupts();
    openGateStateChanged = false;  // Reset the flag
    bool currentSwitchState = digitalRead(openGateSwitchPin);
    interrupts();

    // Debounce the reading
    if (millis() - openLastDebounceTime >= debounceDelay) {
      if (currentSwitchState != openGateLastState) {
        openLastDebounceTime = millis();
        openGateLastState = currentSwitchState;

        if (openGateLastState == LOW) {  // Example: Switch is closed
          if (openingTime > 0) {
            calcTime = (millis() - openingTime);
            lastTimeToOpen = calcTime;

            if (strncmp(theGateStatus, "Opening", 7) == 0) {

              if (calcTime >= maxTimeToOpen) {
                maxTimeToOpen = calcTime;
              }
              if (calcTime <= minTimeToOpen) {
                minTimeToOpen = calcTime;
              }
              if (minTimeToOpen == 0) {
                minTimeToOpen = calcTime;
              }
            }
          }

          // Keeping a history of the last 20 times the sensor tiggered before it was activated.
          bounceOpenHistory[historyOpenIndex] = openNumBounces;
          historyOpenIndex = (historyOpenIndex + 1) % bounceLogSize;
          openNumBounces = 0;

          checkAlert = false;  // Turn off Open Gate Alert
          gateOpen = true;     // Gate is Fully Open
          gateClosed = false;
          gateFullyOpen = true;

          strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
          strlcpy(theGateStatus, "Open", sizeof(theGateStatus));

          getMinTime(lastTimeOpened, sizeof(lastTimeOpened));

          closingTime = 0;     // Reset Closing Time
          openingTime = 0;     // Reset Opening Time
          gateStopped = true;  // Gate is NOT Moving

          static char ltto[12], mtto[12], ntto[12];
          getSecs(&lastTimeToOpen, ltto, sizeof(ltto));
          getSecs(&maxTimeToOpen, mtto, sizeof(mtto));
          getSecs(&minTimeToOpen, ntto, sizeof(ntto));

          snprintf(localMsgBuffer, sizeof(localMsgBuffer), "*** | The Open Gate Sensor (PIN %d is now LOW) | Gate is FULLY OPEN | %ss | Min %ss | Max %ss", openGateSwitchPin, ltto, ntto, mtto);
          logMessage(localMsgBuffer);

          sendHTTPstatus("Open");

          // start the AutoClose Timer so a button press can be activated.
          if (autoCloseTriggered) {
            logMessage("SYS | AutoClose -> Timer Activated");
            lastAutoCloseTime = millis();
          }

        } else {

          closingTime = millis();     // Start calculating the time it takes to close
          openingTime = 0;            // Reset Opening Time
          checkAlert = true;          // Turn on Alert
          gateOpen = true;            // Gate is Partually Open
          gateFullyOpen = false;
          gateClosed = false;
          gateStopped = false;        // Gate is Moving

          strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
          strlcpy(theGateStatus, "Closing", sizeof(theGateStatus));

          snprintf(localMsgBuffer, sizeof(localMsgBuffer), "*** | The Open Gate Switch (PIN %d is now LOW) | Gate is CLOSING", openGateSwitchPin);
          logMessage(localMsgBuffer);

          sendHTTPstatus("Closing");
        }
      }
    }
  }  //Open Gate

  // Check if the Gate Closed Switch state has changed
  if (closedGateStateChanged) {

    // Disable interrupts briefly to safely read the state
    noInterrupts();
    closedGateStateChanged = false;  // Reset the flag
    bool currentSwitchState = digitalRead(closedGateSwitchPin);
    interrupts();

    // Debounce the reading
    if (millis() - closedLastDebounceTime >= debounceDelay) {
      if (currentSwitchState != closedGateLastState) {
        closedLastDebounceTime = millis();
        closedGateLastState = currentSwitchState;

        if (closedGateLastState == LOW) {  // Example: Switch is closed
          if (closingTime > 0) {

            calcTime = (millis() - closingTime);
            lastTimeToClose = calcTime;

            // Only calculate if the gate was closing?
            if (strncmp(theGateStatus, "Closing", 7) == 0) {

              if (calcTime >= maxTimeToClose) {
                maxTimeToClose = calcTime;
              }
              if (calcTime <= minTimeToClose) {
                minTimeToClose = calcTime;
              }
              if (minTimeToClose == 0) {
                minTimeToClose = calcTime;
              }
            }
          }

          // Keeping a history of the last 20 times the sensor tiggered before it was activated.
          
          bounceCloseHistory[historyClosedIndex] = closedNumBounces;
          historyClosedIndex = (historyClosedIndex + 1) % bounceLogSize;
          closedNumBounces = 0;

          checkAlert = false;  // Turn off Alert
          gateOpen = false;    // Gate is NOT open
          gateClosed = true;   // Gate is CLOSED
          gateStopped = true;  // Gate is NOT Moving
          gateFullyOpen = false;
          closingTime = 0;     // Reset Closing Time
          openingTime = 0;     // Reset Opening Time
          autoCloseTriggered = false;

          strlcpy(charGateOpen, "CLOSED", sizeof(charGateOpen));
          strlcpy(theGateStatus, "Closed", sizeof(theGateStatus));

          getMinTime(lastTimeClosed, sizeof(lastTimeClosed));

          static char lttc[12], mttc[12], nttc[12];
          getSecs(&lastTimeToClose, lttc, sizeof(lttc));
          getSecs(&maxTimeToClose, mttc, sizeof(mttc));
          getSecs(&minTimeToClose, nttc, sizeof(nttc));

          snprintf(localMsgBuffer, sizeof(localMsgBuffer), "*** | The Closed Gate Switch (PIN %d is now LOW) | Gate is CLOSED | %ss | Min %ss | Max %ss", closedGateSwitchPin, lttc, nttc, mttc);
          logMessage(localMsgBuffer);

          sendHTTPstatus("Closed");

        } else {  // Example: Switch is open

          openingTime = millis();  // Start calculating the time it takes to open
          closingTime = 0;         // Reset closing Time
          checkAlert = true;       // Turn on Alert
          gateOpen = true;         // Gate is Partually Open
          gateFullyOpen = false;
          gateClosed = false;
          gateStopped = false;  // Gate is Moving

          strlcpy(charGateOpen, "OPEN", sizeof(charGateOpen));
          strlcpy(theGateStatus, "Opening", sizeof(theGateStatus));

          snprintf(localMsgBuffer, sizeof(localMsgBuffer), "*** | The Closed Gate Switch (PIN %d is now HIGH) | Gate is OPENING", closedGateSwitchPin);
          logMessage(localMsgBuffer);

          sendHTTPstatus("Opening");
        }
      }
    }

  }  // Closed Gate

  // Check if the Box (Lid) Switch state has changed if its LOW then the lid is CLOSED and if its HIGH then Lid of box is OPEN.
  if (closedBoxStateChanged) {
    // Disable interrupts briefly to safely read the state
    noInterrupts();
    closedBoxStateChanged = false;  // Reset the flag
    bool currentSwitchState = digitalRead(closedBoxSwitchPin);
    interrupts();

    // Debounce the reading
    if (millis() - closedBoxLastDebounce > debounceDelay) {
      if (currentSwitchState != closedGateLastState) {
        closedBoxLastDebounce = millis();
        closedBoxLastState = currentSwitchState;

        // Perform actions here that should only happen on a stable state change
        if (closedBoxLastState == LOW) {  // Example: Switch is closed
          maxBoxOpenTime = millis() - boxOpenTime;
          checkBoxAlert = false;
          boxOpen = false;
          snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | BOX Closed Box Switch (PIN %d is now LOW) | Lid is CLOSED", closedBoxSwitchPin);
          logMessage(localMsgBuffer);

          strlcpy(theBoxStatus, "Closed", sizeof(theBoxStatus));
          getMinTime(lastBoxClosed, sizeof(lastBoxClosed));
          sendHTTPstatus("LidClosed");

        } else {

          boxOpen = true;
          checkBoxAlert = true;
          boxOpenTime = millis();

          snprintf(localMsgBuffer, sizeof(localMsgBuffer), "--- | BOX Closed Box Switch (PIN %d is now HIGH) | Lid is OPEN", closedBoxSwitchPin);
          logMessage(localMsgBuffer);
          
          strlcpy(theBoxStatus, "OPEN", sizeof(theBoxStatus));
          getMinTime(lastBoxOpened, sizeof(lastBoxOpened));
          sendHTTPstatus("LidOpen");

        }
      }
    }
  }  // Closed Box

  // AUTO Close triggered
  if (autoCloseTriggered && gateFullyOpen) {
    if(lastAutoCloseTime != 0) {
      if (millis() - lastAutoCloseTime >= AUTOCLOSE_DELAY) {
        logMessage("SYS | AutoClose -> Closing Gate");
        addToQueue("0.0.0.0", "", "press");
        lastAutoCloseTime = 0;
        autoCloseTriggered = false;
      }
    }
  }

}  // Loop
