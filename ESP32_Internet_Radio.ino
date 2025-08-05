#include "config.h"

Audio audio;

String ssidClient;
String passClient;

unsigned long previousMillis = 0;
uint8_t streamingOn = 0;
uint8_t volume = 5;
uint8_t station = 1;

uint16_t fileSize = 0;
uint8_t numStations = 0;
char * stations;
char ** URLs;
char ** names;

void readEEPROMConfig(void) {
  extern String ssidClient;
  extern String passClient;
  EEPROM.begin(EEPROM_SIZE);
  ssidClient = EEPROM.readString(EEPROM_SSID_OFFSET);
  passClient = EEPROM.readString(EEPROM_SSID_OFFSET + ssidClient.length() + 1);
}

void wifiInit(void) {
  extern String ssidClient;
  extern String passClient;
  const char* ssidAp = "ESP_Radio";
  const char* passAp = NULL;
  IPAddress localIp(192,168,1,1);
  IPAddress gateway(192,168,1,1);
  IPAddress subnet(255,255,255,0);
  if (ssidClient.length() > 0) {
    uint8_t ssidLen = ssidClient.length() + 1;
    uint8_t passLen = passClient.length() + 1;
    char char_ssidClient[ssidLen];
    char char_passClient[passLen];
    ssidClient.toCharArray(char_ssidClient, ssidLen);
    passClient.toCharArray(char_passClient, passLen);
    WiFi.mode(WIFI_STA);
    WiFi.begin(char_ssidClient, char_passClient);
    for (uint8_t i = 0; i < 20; i++) {
      delay(500);
      if (WiFi.status() == WL_CONNECTED) {
        break;
      }
    }
  }
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    delay(200);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssidAp, passAp);
    WiFi.softAPConfig(localIp, gateway, subnet);
  }
}

void WiFiReconnect() {
  extern unsigned long previousMillis;
  unsigned long currentMillis = millis();
  if ((WiFi.status() != WL_CONNECTED) && (currentMillis - previousMillis >= 30000)) {
    WiFi.disconnect();
    WiFi.reconnect();
    previousMillis = currentMillis;
  }
}

void getFileStats(String filename) {
  extern uint8_t numStations;
  extern uint16_t fileSize;
  uint8_t strings = 0;
  File file = LittleFS.open(filename, "r");
  fileSize = file.size();
  while (file.available()) {
    file.readStringUntil('\n');
    strings++;
  }
  file.close();
  numStations = (uint8_t)(strings / 2);
}

void readURLs(String filename) {
  extern uint16_t fileSize;
  extern uint8_t numStations;
  extern char * stations;
  extern char ** URLs;
  extern char ** names;
  File file = LittleFS.open(filename, "r");
  uint16_t i = 0;
  uint8_t k = 0;
  names[0] = stations;
  while(file.available()) {
    * (stations + i) = file.read();
    if ((* (stations + i)) == '\n') {
      * (stations + i) = '\0';
      k++;
      if ((k % 2) == 0) {
        names[(int)(k / 2)] = stations + i + 1;
      }
      else {
        URLs[(int)((k - 1) / 2)] = stations + i + 1;
      }
    }
    i++;
  }
  names[numStations] = stations + fileSize + 1;
  file.close();
}

void initTables() {
  extern uint16_t fileSize;
  extern uint8_t numStations;
  extern char ** URLs;
  extern char ** names;
  extern char * stations;
  getFileStats("/stacje.txt");
  stations = (char *) malloc(fileSize * sizeof(char));
  URLs = (char **) malloc(numStations * sizeof(char *));
  names = (char **) malloc((numStations + 1) * sizeof(char *));
  readURLs("/stacje.txt");
}

void setup() {
  readEEPROMConfig();
  wifiInit();
  ArduinoOTA.begin();
  webServerInit();
  initWebSocket();
  LittleFS.begin();
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(volume);
  initTables();
  streamingOn = 1;
}

void loop() {
  if(streamingOn == 1) {audio.loop();}
  audio.setVolume(volume);
  ArduinoOTA.handle();
  WiFiReconnect();
  delay(1);
}