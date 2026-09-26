#include <Arduino.h>

// ============================================================
//                  FEATURE CONFIGURATION
// ============================================================
#pragma region FEATURE_CONFIG {

// ------------------------------------------------------------
// IR receiver
// 1 = enabled
// 0 = disabled
// ------------------------------------------------------------
#define ENABLE_IR 1

// ------------------------------------------------------------
// ESP-01 / WiFi / Web Server
//
// 1 = enabled
// 0 = disabled
// ------------------------------------------------------------
#define ENABLE_WIFI 1

// ------------------------------------------------------------
// Buzzer activation
//
// 1 = enabled
// 0 = disabled
// ------------------------------------------------------------
#define ENABLE_BUZZER 1

// ------------------------------------------------------------
// Maximum / configured relay count.
// Allowed: 1 ... 9
// ------------------------------------------------------------
#define RELAY_COUNT 9

static_assert(RELAY_COUNT >= 1 && RELAY_COUNT <= 9, "RELAY_COUNT must be between 1 and 9");

#pragma endregion }

// ============================================================
//              CONDITIONAL LIBRARY INCLUDES
// ============================================================
#pragma region LIBRARY_INCLUDES {

#if ENABLE_IR
  #include <IRremote.hpp>
#endif

#if ENABLE_WIFI
  #include <WiFiEspAT.h>
#endif

#pragma endregion }

// ============================================================
//                         PIN MAP
// ============================================================
#pragma region PIN_MAP {

// ------------------------------------------------------------
// IR receiver
// ------------------------------------------------------------
#if ENABLE_IR
  #define IR_RECEIVE_PIN 2
#endif

// ------------------------------------------------------------
// Active buzzer
// ------------------------------------------------------------
#if ENABLE_BUZZER
  #define BUZZER_PIN 3
#endif

// ------------------------------------------------------------
// 7-segment display
//
// Segments A-G
// ------------------------------------------------------------
#define SEG_A_PIN 4
#define SEG_B_PIN 5
#define SEG_C_PIN 6
#define SEG_D_PIN 7
#define SEG_E_PIN 8
#define SEG_F_PIN 9
#define SEG_G_PIN 10

// ------------------------------------------------------------
// Relay outputs
//
// Relay 1 -> D11
// Relay 2 -> D12
// Relay 3 -> D13
// Relay 4 -> A0
// Relay 5 -> A1
// Relay 6 -> A2
// Relay 7 -> A3
// Relay 8 -> A4
// Relay 9 -> A5
// ------------------------------------------------------------
const uint8_t relayPins[9] = {11, 12, 13, A0, A1, A2, A3, A4, A5};

#pragma endregion }

// ============================================================
//                      PROJECT CONFIG
// ============================================================
#pragma region PROJECT_CONFIG {

// ------------------------------------------------------------
// Buzzer Configuration
// ------------------------------------------------------------
#if ENABLE_BUZZER

  // Buzzer beep duration in milliseconds
  #define BUZZER_BEEP_MS 60

#endif

// ------------------------------------------------------------
// Relay Configuration
// ------------------------------------------------------------
#define RELAY_ACTIVE_LOW    true  // true = relay ON when pin LOW, false = relay ON when pin HIGH
#define RELAY_DEFAULT_STATE false // true = ON, false = OFF

// ------------------------------------------------------------
// 7-segment Display Configuration
// ------------------------------------------------------------
#define SEG_TYPE_COMMON_CATHODE true
#define SEG_TYPE_COMMON_ANODE   false
#define SEG_TYPE                SEG_TYPE_COMMON_CATHODE

#pragma endregion }

// ============================================================
//                        IR CONFIG
// ============================================================
#pragma region IR_CONFIG {

#if ENABLE_IR

  // ------------------------------------------------------------
  // IR command mapping
  // ------------------------------------------------------------
  #define IR_CMD_0 0x0D
  #define IR_CMD_1 0x0C
  #define IR_CMD_2 0x18
  #define IR_CMD_3 0x5E
  #define IR_CMD_4 0x0B
  #define IR_CMD_5 0x1C
  #define IR_CMD_6 0x5A
  #define IR_CMD_7 0x42
  #define IR_CMD_8 0x52
  #define IR_CMD_9 0x4A

#endif

#pragma endregion }

// ============================================================
//                     WIFI CONFIG
// ============================================================
#pragma region WIFI_CONFIG {

#if ENABLE_WIFI

  // ESP-01 is connected to hardware UART.
  //
  // Arduino D0 = RX
  // Arduino D1 = TX
  #define ESP_BAUD_RATE 115200

  // --------------------------------------------------------
  // ESP-01 SoftAP Configuration
  //
  // Final SSID:
  //   <prefix>-<last 3 MAC bytes>
  //
  // Example:
  //   RelayControl-A1B2C3
  //
  // Maximum ESP8266 SSID length = 32 characters.
  // --------------------------------------------------------
  #define WIFI_AP_SSID_PREFIX "RelayControl"
  #define WIFI_AP_PASSWORD    "12345678"

  #define WIFI_MAX_SSID_LENGTH 32

  // 3 MAC bytes = 6 hexadecimal characters
  #define WIFI_UNIQUE_ID_LENGTH    6
  #define WIFI_UNIQUE_ID_SEPARATOR '-'

  #define WIFI_AP_CHANNEL         1
  #define WIFI_AP_MAX_CONNECTIONS 4
  #define WIFI_AP_HIDDEN          false

  // --------------------------------------------------------
  // Maximum allowed prefix:
  //
  // 32 total
  // - 1 separator
  // - 6 unique characters
  // = 25 characters
  // --------------------------------------------------------
  #define WIFI_MAX_PREFIX_LENGTH (WIFI_MAX_SSID_LENGTH - 1 - WIFI_UNIQUE_ID_LENGTH)

static_assert((sizeof(WIFI_AP_SSID_PREFIX) - 1) <= WIFI_MAX_PREFIX_LENGTH, "WIFI_AP_SSID_PREFIX is too long for unique SSID");
static_assert((sizeof(WIFI_AP_PASSWORD) - 1) >= 8 && (sizeof(WIFI_AP_PASSWORD) - 1) <= 63, "WIFI_AP_PASSWORD length must be between 8 and 63 characters");

  // --------------------------------------------------------
  // Fixed SoftAP IP
  // Same on every board.
  // --------------------------------------------------------
  #define WIFI_AP_IP_1 192
  #define WIFI_AP_IP_2 168
  #define WIFI_AP_IP_3 4
  #define WIFI_AP_IP_4 1

  // --------------------------------------------------------
  // Web server configuration
  // --------------------------------------------------------
  #define WIFI_AP_SERVER_PORT 80

  // HTTP request buffer.
  //
  // Keep intentionally small because ATmega328P has only 2 KB
  // SRAM.
  //
  #define HTTP_REQUEST_BUFFER_SIZE 96

  #define CLIENT_TIMEOUT_MS 1500UL

#endif

#pragma endregion }

// ============================================================
//                    GLOBAL VARIABLES & OBJECTS
// ============================================================
#pragma region GLOBALS {

// ============================================================
//                        RELAY GLOBALS
// ============================================================
bool relayState[9] = {false, false, false, false, false, false, false, false, false};

// Stores relay indexes.
//
// Example:
//
// Relay 1 ON
// Relay 4 ON
// Relay 2 ON
//
// activationOrder:
//
// [0, 3, 1]
//
// Latest active relay = 2
//
uint8_t activationOrder[9];
uint8_t activationCount = 0;

// ============================================================
//                  7-SEGMENT DISPLAY GLOBALS
// ============================================================
const uint8_t segmentPins[7] = {SEG_A_PIN, SEG_B_PIN, SEG_C_PIN, SEG_D_PIN, SEG_E_PIN, SEG_F_PIN, SEG_G_PIN};

// 7-Segment display mapping:
//
// bit 0 = A
// bit 1 = B
// bit 2 = C
// bit 3 = D
// bit 4 = E
// bit 5 = F
// bit 6 = G
//
const uint8_t SEG_DIGIT_MAP[10] = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111  // 9
};

// F = A F G E
const uint8_t SEG_F_MAP = 0b01110001;

// ============================================================
//                    BUZZER GLOBALS
// ============================================================
#if ENABLE_BUZZER

bool          buzzerActive    = false;
unsigned long buzzerStartTime = 0;

#endif

// ============================================================
//                    WIFI GLOBALS
// ============================================================
#if ENABLE_WIFI

WiFiServer server(WIFI_AP_SERVER_PORT);

char httpRequest[HTTP_REQUEST_BUFFER_SIZE];

// Generated final SSID.
// 32 characters + null terminator.
char wifiApSsid[WIFI_MAX_SSID_LENGTH + 1];

bool wifiInitialized = false;

#endif

#pragma endregion }

// ============================================================
//                   FUNCTION PROTOTYPES
// ============================================================
#pragma region FUNCTION_PROTOTYPES {

// ============================================================
// RELAY FUNCTIONS PROTOTYPES
// ============================================================
void setRelayState(uint8_t relayIndex, bool newState);
void allRelaysOff();
void allRelaysOn();
bool allRelaysAreOff();
bool allRelaysAreOn();

// ============================================================
// ACTIVATION ORDER FUNCTIONS PROTOTYPES
// ============================================================
void removeFromActivationOrder(uint8_t relayIndex);
void addToActivationOrder(uint8_t relayIndex);

// ============================================================
// BUZZER FUNCTIONS PROTOTYPES
// ============================================================
void startBuzzer();
void serviceBuzzer();

// ============================================================
// 7-SEGMENT DISPLAY FUNCTIONS PROTOTYPES
// ============================================================
void clearDisplay();
void displayRaw(uint8_t pattern);
void displayDigit(uint8_t digit);
void displayF();
void updateDisplay();

#pragma endregion }

// ============================================================
//                      RELAY FUNCTIONS
// ============================================================
#pragma region RELAY_FUNCTIONS {

bool relayIsValid(uint8_t relayIndex) { return relayIndex < RELAY_COUNT; }
void writeRelayHardware(uint8_t relayIndex, bool on)
{
  if(!relayIsValid(relayIndex)) return;

#if RELAY_ACTIVE_LOW

  digitalWrite(relayPins[relayIndex], on ? LOW : HIGH);

#else

  digitalWrite(relayPins[relayIndex], on ? HIGH : LOW);

#endif
}

void setRelayState(uint8_t relayIndex, bool newState)
{
  if(!relayIsValid(relayIndex)) return;

  // No state transition.
  //
  // Therefore:
  // - no buzzer
  // - no activation history change
  // - no unnecessary GPIO write
  //

  if(relayState[relayIndex] == newState) { return; }

  relayState[relayIndex] = newState;

  writeRelayHardware(relayIndex, newState);

  if(newState) { addToActivationOrder(relayIndex); }
  else { removeFromActivationOrder(relayIndex); }

  // Beep only after actual transition.
#if ENABLE_BUZZER
  startBuzzer();
#endif

  // Keep display synchronized.
  updateDisplay();
}

void allRelaysOff()
{
  for(uint8_t i = 0; i < RELAY_COUNT; i++) { setRelayState(i, false); }

  updateDisplay();
}
void allRelaysOn()
{
  for(uint8_t i = 0; i < RELAY_COUNT; i++) { setRelayState(i, true); }

  updateDisplay();
}
bool allRelaysAreOff()
{
  for(uint8_t i = 0; i < RELAY_COUNT; i++)
  {
    if(relayState[i]) return false;
  }

  return true;
}
bool allRelaysAreOn()
{
  for(uint8_t i = 0; i < RELAY_COUNT; i++)
  {
    if(!relayState[i]) return false;
  }

  return true;
}

#pragma endregion }

// ============================================================
//                 ACTIVATION ORDER FUNCTIONS
// ============================================================
#pragma region ACTIVATION_ORDER_FUNCTIONS {

void removeFromActivationOrder(uint8_t relayIndex)
{
  for(uint8_t i = 0; i < activationCount; i++)
  {
    if(activationOrder[i] == relayIndex)
    {
      for(uint8_t j = i; j + 1 < activationCount; j++) { activationOrder[j] = activationOrder[j + 1]; }

      activationCount--;

      return;
    }
  }
}
void addToActivationOrder(uint8_t relayIndex)
{
  // Remove existing entry first.
  removeFromActivationOrder(relayIndex);

  if(activationCount >= RELAY_COUNT) return;

  activationOrder[activationCount] = relayIndex;

  activationCount++;
}

#pragma endregion }

// ============================================================
//                       BUZZER FUNCTIONS
// ============================================================
#pragma region BUZZER_FUNCTIONS {

#if ENABLE_BUZZER

void startBuzzer()
{
  digitalWrite(BUZZER_PIN, HIGH);
  buzzerActive    = true;
  buzzerStartTime = millis();
}
void serviceBuzzer()
{
  if(!buzzerActive) return;

  if(millis() - buzzerStartTime >= BUZZER_BEEP_MS)
  {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerActive = false;
  }
}

void initializeBuzzer()
{
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  buzzerActive = false;
}

#endif

#pragma endregion }

// ============================================================
//                    7-SEGMENT DISPLAY FUNCTIONS
// ============================================================
#pragma region DISPLAY_FUNCTIONS {

void clearDisplay()
{
  for(uint8_t i = 0; i < 7; i++)
  {
#if SEG_TYPE
    digitalWrite(segmentPins[i], LOW);
#else
    digitalWrite(segmentPins[i], HIGH);
#endif
  }
}
void displayRaw(uint8_t pattern)
{
  for(uint8_t i = 0; i < 7; i++)
  {
#if SEG_TYPE
    digitalWrite(segmentPins[i], (pattern & (1 << i)) ? HIGH : LOW);
#else
    digitalWrite(segmentPins[i], (pattern & (1 << i)) ? LOW : HIGH);
#endif
  }
}
void displayDigit(uint8_t digit)
{
  if(digit > 9)
  {
    clearDisplay();
    return;
  }

  displayRaw(SEG_DIGIT_MAP[digit]);
}
void displayF() { displayRaw(SEG_F_MAP); }

/**
 * @brief Updates the 7-segment display based on the current relay states
 * 
 * Display rules:
 * 0 -> all OFF
 * F -> all ON
 * 1..9 -> latest active relay
 */
void updateDisplay()
{
  if(allRelaysAreOff())
  {
    displayDigit(0);
    return;
  }

  if(allRelaysAreOn())
  {
    displayF();
    return;
  }

  if(activationCount == 0)
  {
    displayDigit(0);
    return;
  }

  uint8_t latestRelay = activationOrder[activationCount - 1];

  displayDigit(latestRelay + 1);
}

#pragma endregion }

// ============================================================
//                         IR FUNCTIONS
// ============================================================
#pragma region IR_FUNCTIONS {

#if ENABLE_IR

void toggleRelayFromIR(uint8_t relayNumber)
{
  // relayNumber = 1...9

  if(relayNumber < 1 || relayNumber > RELAY_COUNT) { return; }

  uint8_t index = relayNumber - 1;

  setRelayState(index, !relayState[index]);
}

void handleIRCommand(uint32_t command)
{
  switch(command)
  {
    case IR_CMD_0:
      if(allRelaysAreOff()) { allRelaysOn(); }
      else { allRelaysOff(); }
      break;

    case IR_CMD_1:
      toggleRelayFromIR(1);
      break;

    case IR_CMD_2:
      toggleRelayFromIR(2);
      break;

    case IR_CMD_3:
      toggleRelayFromIR(3);
      break;

    case IR_CMD_4:
      toggleRelayFromIR(4);
      break;

    case IR_CMD_5:
      toggleRelayFromIR(5);
      break;

    case IR_CMD_6:
      toggleRelayFromIR(6);
      break;

    case IR_CMD_7:
      toggleRelayFromIR(7);
      break;

    case IR_CMD_8:
      toggleRelayFromIR(8);
      break;

    case IR_CMD_9:
      toggleRelayFromIR(9);
      break;

    default:
      break;
  }
}

void serviceIR()
{
  if(!IrReceiver.decode()) return;

  // Ignore held-key repeat frames.
  //
  // This prevents one long press from toggling a relay
  // repeatedly.
  if(!(IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT)) { handleIRCommand(IrReceiver.decodedIRData.command); }

  IrReceiver.resume();
}

#endif

#pragma endregion }

// ============================================================
//                        WIFI FUNCTIONS
// ============================================================
#pragma region WIFI_FUNCTIONS {

#if ENABLE_WIFI

// ------------------------------------------------------------
// HTTP request prefix check
// ------------------------------------------------------------
bool requestStartsWith(const char *request, const char *prefix)
{
  while(*prefix)
  {
    if(*request++ != *prefix++) return false;
  }

  return true;
}

// ------------------------------------------------------------
// Query parameter number
//
// Example:
//
// GET /relay?ch=3&state=1 HTTP/1.1
//
// ------------------------------------------------------------
bool getQueryNumber(const char *request, const char *parameter, uint8_t &value)
{
  const char *p = request;

  while((p = strstr(p, parameter)) != nullptr)
  {
    bool validStart = (p == request) || (*(p - 1) == '?') || (*(p - 1) == '&');

    if(validStart)
    {
      p += strlen(parameter);

      if(*p == '=')
      {
        p++;

        if(*p >= '0' && *p <= '9')
        {
          value = (uint8_t)(*p - '0');

          return true;
        }
      }
    }

    p++;
  }

  return false;
}

// ------------------------------------------------------------
// Query state
//
// state=1 -> ON
// state=0 -> OFF
// ------------------------------------------------------------
bool getQueryState(const char *request, bool &state)
{
  const char *p = strstr(request, "state=");

  if(!p) return false;

  p += 6;

  if(*p == '1')
  {
    state = true;
    return true;
  }

  if(*p == '0')
  {
    state = false;
    return true;
  }

  return false;
}

// ============================================================
//                       WEB PAGE DATA
// ============================================================
const char HTML_HEAD[] PROGMEM = {"<!DOCTYPE html>"
                                  "<html>"
                                  "<head>"
                                  "<meta charset='UTF-8'>"
                                  "<meta name='viewport' "
                                  "content='width=device-width,initial-scale=1'>"
                                  "<title>Relay Controller</title>"
                                  "<style>"
                                  "*{box-sizing:border-box}"
                                  "body{"
                                  "margin:0;"
                                  "background:#101114;"
                                  "color:#eee;"
                                  "font-family:Arial,sans-serif"
                                  "}"
                                  ".wrap{"
                                  "max-width:600px;"
                                  "margin:auto;"
                                  "padding:20px"
                                  "}"
                                  "h1{"
                                  "text-align:center;"
                                  "font-size:25px;"
                                  "margin:5px 0 20px"
                                  "}"
                                  ".master{"
                                  "display:flex;"
                                  "gap:10px;"
                                  "margin-bottom:18px"
                                  "}"
                                  "button{"
                                  "border:0;"
                                  "border-radius:12px;"
                                  "padding:15px;"
                                  "font-size:16px;"
                                  "font-weight:bold;"
                                  "cursor:pointer"
                                  "}"
                                  ".on{"
                                  "background:#20c878;"
                                  "color:#08130d"
                                  "}"
                                  ".off{"
                                  "background:#e44;"
                                  "color:white"
                                  "}"
                                  ".master button{"
                                  "flex:1"
                                  "}"
                                  ".grid{"
                                  "display:grid;"
                                  "grid-template-columns:repeat(2,1fr);"
                                  "gap:12px"
                                  "}"
                                  ".relay{"
                                  "padding:18px;"
                                  "border-radius:15px;"
                                  "background:#1b1d22;"
                                  "box-shadow:0 3px 10px rgba(0,0,0,.3)"
                                  "}"
                                  ".relay h2{"
                                  "margin:0 0 10px;"
                                  "font-size:19px"
                                  "}"
                                  ".state{"
                                  "font-size:13px;"
                                  "opacity:.8;"
                                  "margin-bottom:12px"
                                  "}"
                                  ".relay button{"
                                  "width:100%"
                                  "}"
                                  ".footer{"
                                  "text-align:center;"
                                  "margin-top:20px;"
                                  "font-size:12px;"
                                  "opacity:.5"
                                  "}"
                                  "</style>"
                                  "</head>"
                                  "<body>"
                                  "<div class='wrap'>"
                                  "<h1>Relay Controller</h1>"
                                  "<div class='master'>"
                                  "<button class='on' onclick='setAll(1)'>"
                                  "ALL ON"
                                  "</button>"
                                  "<button class='off' onclick='setAll(0)'>"
                                  "ALL OFF"
                                  "</button>"
                                  "</div>"
                                  "<div id='grid' class='grid'></div>"
                                  "<div class='footer'>"
                                  "Arduino Uno + ESP-01"
                                  "</div>"
                                  "</div>"};

// ------------------------------------------------------------
const char HTML_SCRIPT_PREFIX[] PROGMEM = "<script>const n="; // const n=RELAY_COUNT;
const char HTML_SCRIPT_SUFFIX[] PROGMEM = {";"
                                           "function draw(s){"
                                           "let g=document.getElementById('grid');"
                                           "g.innerHTML='';"
                                           "for(let i=0;i<n;i++){"
                                           "let on=s[i]===1;"
                                           "let d=document.createElement('div');"
                                           "d.className='relay';"
                                           "d.innerHTML="
                                           "'<h2>Relay '+(i+1)+'</h2>'"
                                           "+'<div class=\"state\">'"
                                           "+(on?'ON':'OFF')"
                                           "+'</div>'"
                                           "+'<button class=\"'"
                                           "+(on?'off':'on')"
                                           "+'\" onclick=\"setRelay('"
                                           "+i+','+(on?0:1)+"
                                           "+')\">'"
                                           "+(on?'TURN OFF':'TURN ON')"
                                           "+'</button>';"
                                           "g.appendChild(d);"
                                           "}"
                                           "}"

                                           "async function refresh(){"
                                           "try{"
                                           "let r=await fetch("
                                           "'/api/state',{cache:'no-store'}"
                                           ");"
                                           "let j=await r.json();"
                                           "draw(j);"
                                           "}catch(e){}"
                                           "}"

                                           "async function setRelay(i,s){"
                                           "try{"
                                           "await fetch("
                                           "'/relay?ch='+(i+1)+'&state='+s"
                                           ");"
                                           "}catch(e){}"
                                           "refresh();"
                                           "}"

                                           "async function setAll(s){"
                                           "try{"
                                           "await fetch('/all?state='+s);"
                                           "}catch(e){}"
                                           "refresh();"
                                           "}"

                                           "refresh();"
                                           "setInterval(refresh,1000);"

                                           "</script>"
                                           "</body>"
                                           "</html>"};

// ============================================================
//                    SEND PROGMEM DATA
// ============================================================
void sendProgmem(WiFiClient &client, const char *data)
{
  uint8_t buffer[32];

  const size_t length = strlen_P(data);

  size_t offset = 0;

  while(offset < length)
  {
    size_t chunk = length - offset;

    if(chunk > sizeof(buffer)) { chunk = sizeof(buffer); }

    memcpy_P(buffer, data + offset, chunk);

    client.write(buffer, chunk);

    offset += chunk;
  }
}

// ============================================================
//                    SEND WEB PAGE
// ============================================================
void sendWebPage(WiFiClient &client)
{
  client.println(F("HTTP/1.1 200 OK"));
  client.println(F("Content-Type: text/html; charset=UTF-8"));
  client.println(F("Cache-Control: no-store"));
  client.println(F("Connection: close"));
  client.println();

  // Send HTML directly from Flash
  sendProgmem(client, HTML_HEAD);

  // Send JavaScript prefix
  sendProgmem(client, HTML_SCRIPT_PREFIX);
  // Insert relay count
  client.print(RELAY_COUNT);
  // Send remaining JavaScript and HTML from Flash
  sendProgmem(client, HTML_SCRIPT_SUFFIX);
}

// ============================================================
//                     JSON STATE
// ============================================================
void sendStateJson(WiFiClient &client)
{
  client.println(F("HTTP/1.1 200 OK"));
  client.println(F("Content-Type: application/json"));
  client.println(F("Cache-Control: no-store"));
  client.println(F("Connection: close"));
  client.println();

  client.print('[');
  for(uint8_t i = 0; i < RELAY_COUNT; i++)
  {
    if(i > 0) client.print(',');

    client.print(relayState[i] ? '1' : '0');
  }
  client.print(']');
}

// ============================================================
//                         404
// ============================================================
void send404(WiFiClient &client)
{
  client.println(F("HTTP/1.1 404 Not Found"));
  client.println(F("Content-Type: text/plain"));
  client.println(F("Connection: close"));
  client.println();
  client.println(F("404"));
}

// ============================================================
//                   HTTP REQUEST PROCESSOR
// ============================================================
void processHttpRequest(WiFiClient &client, char *request)
{
  // --------------------------------------------------------
  // /
  // --------------------------------------------------------
  if(requestStartsWith(request, "GET / HTTP/"))
  {
    sendWebPage(client);
    return;
  }

  // --------------------------------------------------------
  // /api/state
  // --------------------------------------------------------
  if(requestStartsWith(request, "GET /api/state "))
  {
    sendStateJson(client);
    return;
  }

  // --------------------------------------------------------
  // /relay
  // --------------------------------------------------------
  if(requestStartsWith(request, "GET /relay?"))
  {
    uint8_t channel;
    bool    state;
    bool    hasChannel = getQueryNumber(request, "ch", channel);
    bool    hasState   = getQueryState(request, state);

    if(hasChannel && hasState && channel >= 1 && channel <= RELAY_COUNT)
    {
      setRelayState(channel - 1, state);

      client.println(F("HTTP/1.1 200 OK"));
      client.println(F("Content-Type: text/plain"));
      client.println(F("Connection: close"));
      client.println();
      client.println(F("OK"));

      return;
    }

    send404(client);
    return;
  }

  // --------------------------------------------------------
  // /all
  // --------------------------------------------------------
  if(requestStartsWith(request, "GET /all?"))
  {
    bool state;

    if(getQueryState(request, state))
    {
      if(state) allRelaysOn();
      else allRelaysOff();

      client.println(F("HTTP/1.1 200 OK"));
      client.println(F("Content-Type: text/plain"));
      client.println(F("Connection: close"));
      client.println();
      client.println(F("OK"));

      return;
    }

    send404(client);
    return;
  }

  send404(client);
}

// ============================================================
//                  READ HTTP REQUEST
// ============================================================
bool readHttpRequest(WiFiClient &client, char *buffer, size_t bufferSize)
{
  size_t        index     = 0;
  unsigned long startTime = millis();

  buffer[0] = '\0';

  while(client.connected())
  {
    while(client.available())
    {
      char c = client.read();

      // End of first HTTP line.
      if(c == '\r' || c == '\n')
      {
        if(index > 0)
        {
          buffer[index] = '\0';
          return true;
        }

        continue;
      }

      if(index < bufferSize - 1) { buffer[index++] = c; }
    }

    if(millis() - startTime >= CLIENT_TIMEOUT_MS) { break; }

  #if ENABLE_IR
    serviceIR();
  #endif

  #if ENABLE_BUZZER
    serviceBuzzer();
  #endif
  }

  buffer[index] = '\0';

  return index > 0;
}

// ============================================================
//                    WEB SERVER SERVICE
// ============================================================
void serviceWebServer()
{
  WiFiClient client = server.accept();
  if(!client) return;

  if(readHttpRequest(client, httpRequest, sizeof(httpRequest))) { processHttpRequest(client, httpRequest); }

  client.flush();
  client.stop();
}

// ============================================================
//                 UNIQUE SSID BUILDER
// ============================================================
bool buildUniqueWifiSsid()
{
  uint8_t mac[6];

  // Use the ESP module's hardware MAC address.
  if(WiFi.macAddress(mac) == nullptr)
  {
    wifiApSsid[0] = '\0';
    return false;
  }

  const size_t prefixLength = strlen(WIFI_AP_SSID_PREFIX);

  // Safety check.
  if(prefixLength + 1 + WIFI_UNIQUE_ID_LENGTH > WIFI_MAX_SSID_LENGTH)
  {
    wifiApSsid[0] = '\0';
    return false;
  }

  // Copy prefix.
  memcpy(wifiApSsid, WIFI_AP_SSID_PREFIX, prefixLength);

  size_t index = prefixLength;

  // Separator.
  wifiApSsid[index++] = WIFI_UNIQUE_ID_SEPARATOR;

  // Last 3 MAC bytes:
  //
  // XX:XX:XX:A1:B2:C3
  //
  // becomes:
  //
  // A1B2C3
  const uint8_t idBytes[3] = {mac[3], mac[4], mac[5]};

  for(uint8_t i = 0; i < 3; i++)
  {
    uint8_t value = idBytes[i];

    uint8_t high = value >> 4;
    uint8_t low  = value & 0x0F;

    wifiApSsid[index++] = (high < 10) ? ('0' + high) : ('A' + high - 10);
    wifiApSsid[index++] = (low < 10) ? ('0' + low) : ('A' + low - 10);
  }

  wifiApSsid[index] = '\0';

  return true;
}

// ============================================================
//                    WIFI INITIALIZATION
// ============================================================
bool initializeWiFi()
{
  // Arduino Uno hardware UART:
  //
  // D0 = RX
  // D1 = TX
  //
  // USB serial/debug cannot be shared with ESP normally.
  Serial.begin(ESP_BAUD_RATE);

  // Initialize ESP-01.
  if(!WiFi.init(Serial)) { return false; }

  // ----------------------------------------------------------
  // Build unique SSID from ESP MAC.
  // ----------------------------------------------------------
  if(!buildUniqueWifiSsid()) { return false; }

  // ----------------------------------------------------------
  // Start SoftAP.
  // ----------------------------------------------------------
  int status = WiFi.beginAP(wifiApSsid, WIFI_AP_PASSWORD, WIFI_AP_CHANNEL, ENC_TYPE_WPA2, WIFI_AP_MAX_CONNECTIONS, WIFI_AP_HIDDEN);
  if(status != WL_AP_LISTENING) { return false; }

  // ----------------------------------------------------------
  // Fixed SoftAP IP.
  // ----------------------------------------------------------
  IPAddress apIP(WIFI_AP_IP_1, WIFI_AP_IP_2, WIFI_AP_IP_3, WIFI_AP_IP_4);
  if(!WiFi.configureAP(apIP))
  {
    WiFi.endAP(false);
    return false;
  }

  // ----------------------------------------------------------
  // HTTP server.
  // ----------------------------------------------------------
  server.begin();

  wifiInitialized = true;

  return true;
}

#endif

#pragma endregion }

// ============================================================
//                 INITIALIZATION FUNCTIONS
// ============================================================
#pragma region INIT_FUNCTIONS {

void initializeRelays()
{
  for(uint8_t i = 0; i < RELAY_COUNT; i++)
  {
    pinMode(relayPins[i], OUTPUT);

#if RELAY_ACTIVE_LOW
    digitalWrite(relayPins[i], HIGH);
#else
    digitalWrite(relayPins[i], LOW);
#endif

    relayState[i] = false;
  }

  activationCount = 0;
}

void initializeDisplay()
{
  for(uint8_t i = 0; i < 7; i++)
  {
    pinMode(segmentPins[i], OUTPUT);

#if SEG_TYPE
    digitalWrite(segmentPins[i], LOW);
#else
    digitalWrite(segmentPins[i], HIGH);
#endif
  }
}

#pragma endregion }

// ============================================================
//                          MAIN FUNCTIONS
// ============================================================
void setup()
{
  // --------------------------------------------------------
  // Relay hardware
  // --------------------------------------------------------
  initializeRelays();

  // --------------------------------------------------------
  // 7-segment
  // --------------------------------------------------------
  initializeDisplay();

  // --------------------------------------------------------
  // Buzzer
  // --------------------------------------------------------
#if ENABLE_BUZZER
  initializeBuzzer();
#endif

  // --------------------------------------------------------
  // IR
  // --------------------------------------------------------
#if ENABLE_IR
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
#endif

  // --------------------------------------------------------
  // WiFi
  // --------------------------------------------------------
#if ENABLE_WIFI
  initializeWiFi();
#endif

  // --------------------------------------------------------
  // Initial display
  // --------------------------------------------------------
  updateDisplay();
}
void loop()
{
  // --------------------------------------------------------
  // IR
  // --------------------------------------------------------
#if ENABLE_IR
  serviceIR();
#endif

  // --------------------------------------------------------
  // Buzzer
  // --------------------------------------------------------
#if ENABLE_BUZZER
  serviceBuzzer();
#endif

  // --------------------------------------------------------
  // WiFi / Web
  // --------------------------------------------------------
#if ENABLE_WIFI
  serviceWebServer();
#endif
}
