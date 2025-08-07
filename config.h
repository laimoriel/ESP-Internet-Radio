#include "Arduino.h"
#include <Audio.h>
#include <WiFi.h>
#include <EEPROM.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>

#define I2S_DOUT      2
#define I2S_BCLK      3
#define I2S_LRC       1

#define PIN_NEO_PIXEL  21
#define NUM_PIXELS     1

#define EEPROM_SIZE 160
#define EEPROM_SSID_OFFSET 0


void readEEPROMConfig(void);

// Web server functions
void webServerInit(void);
void handleGetSettings(AsyncWebServerRequest *);
void notFound(AsyncWebServerRequest *);
void onEvent(AsyncWebSocket *, AsyncWebSocketClient *, AwsEventType, void *, uint8_t *, size_t);
void initWebSocket(void);

// Web content functions
void handleWebSocketMessage(void *, uint8_t *, size_t);
void handleParamSettings(String const &, String const &);
String stationsTable(void);
String htmlProcessor(const String &);
String upTime(void);

void initTables();
void getFileStats(String);
void readURLs(String);
String memoryBlock(char* block, uint16_t length);


