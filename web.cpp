#include "config.h"

// Handle GET parameters from settings page and write them to EEPROM
void handleParamSettings(String const &name, String const &value) {
  extern String ssidClient;
  extern String passClient;
  if (name == "ssid") {
    ssidClient = value;
    EEPROM.writeString(EEPROM_SSID_OFFSET, ssidClient);
    EEPROM.commit();
  }
  else if (name == "pass") {
    passClient = value;
    EEPROM.writeString(EEPROM_SSID_OFFSET + ssidClient.length() + 1, passClient);    
    EEPROM.commit();
    ESP.restart();    
  }
}

// Fill placeholders in HTML code with variables
String htmlProcessor(const String & var) {
  extern String ssidClient;
  extern uint8_t volume;
  if (var == "SSID") return ssidClient;
  else if (var == "UPTIME") return upTime();
  else if (var == "HEAP") return String(ESP.getFreeHeap());
  else if (var == "HEAPLOW") return String(ESP.getMinFreeHeap());
  else if (var == "HEAPSIZE") return String(ESP.getHeapSize());
  else if (var == "HEAPALLOC") return String(ESP.getMaxAllocHeap());
  else if (var == "VOLUME") return String(volume);
  else if (var == "STATIONS") return stationsTable();
  else return "n/a";
}

String upTime(void) {
  uint64_t microSeconds = esp_timer_get_time();
  uint32_t timeSeconds = microSeconds / 1000000;
  uint32_t timeMinutes = timeSeconds / 60;
  uint32_t timeHours = timeMinutes / 60;
  uint16_t timeDays = timeHours / 24;
  char uptime[18];
  sprintf(uptime, "%i days %.2i:%.2i:%.2i\0", timeDays, timeHours % 24, timeMinutes % 60, timeSeconds % 60);
  return String(uptime);
}

// Handle message received from web browser
void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  extern AsyncWebSocket ws;
  extern Audio audio;
  extern uint8_t volume;
  extern uint8_t streamingOn;
  extern uint16_t fileSize;
  extern uint8_t numStations;
  extern char * stations;
  extern char ** URLs;
  extern char ** names;
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    char command = *data;
    if (command == 'V') {
      volume = (len == 2) ? ((char) * (data + 1) - '0') : ((((char) * (data + 1) - '0') * 10) + ((char) * (data + 2) - '0'));
      ws.textAll("message|Volume changed to " + String(volume));
    }
    if (command == 'T') {
      char urlInput[len] = {};
      memcpy(urlInput, data + 1, len - 1);
      urlInput[len] = '\0';
      ws.textAll("message|" + String((char *)data + 1));
      audio.stopSong();
      audio.connecttohost(urlInput);
    }
    if (command == 'P') {
      uint16_t num;
      num = (data[1] - '0') * 100 + (data[2] - '0') * 10 + (data[3] - '0');
      if (num == 999) {
        audio.stopSong();
        ws.textAll("message|Stopped.");
      }
      else {
        audio.stopSong();
        audio.connecttohost(URLs[num]);
        ws.textAll("message|Now playing " + String(names[num]));
      }
    }
    if (command == 'U') {
      ws.textAll("stationsTable|" + stationsTable());
    }
    if (command == 'D') {
      ws.textAll("stationsTable|" + stationsTable());
    }
    if (command == 'X') {
      uint16_t numStation = (data[1] - '0') * 100 + (data[2] - '0') * 10 + (data[3] - '0');
      char * length = (char *) malloc((uint32_t) names[numStation + 1] - (uint32_t) names[numStation]);
      ws.textAll("message|Deleting station " + String(numStation));
      ws.textAll("stationsTable|" + stationsTable());
    }
  }
}

String stationsTable(void) {
  extern uint16_t fileSize;
  extern uint8_t numStations;
  extern char * stations;
  extern char ** URLs;
  extern char ** names;
  String output = "";
  for (uint8_t i = 0; i < numStations; i++) {
    char * row = (char *) malloc(1024 * sizeof(char));
    sprintf(row, "<tr>");
    sprintf(row + strlen(row), "<td class=\"innertd\"><button id=\"P%.3d\" onClick=\"sendButtonId(this.id)\">&#9658</button></td>", i);
    sprintf(row + strlen(row), "<td class=\"innertd\">%s</td>\n", names[i]);
    sprintf(row + strlen(row), "<td class=\"innertd\"><button id=\"U%.3d\" onClick=\"sendButtonId(this.id)\">&#9206</button></td>", i);
    sprintf(row + strlen(row), "<td class=\"innertd\"><button id=\"D%.3d\" onClick=\"sendButtonId(this.id)\">&#9207</button></td>", i);
    sprintf(row + strlen(row), "<td class=\"innertd\"><button id=\"X%.3d\" onClick=\"sendButtonId(this.id)\">&#10060</button></td>", i);
    sprintf(row + strlen(row), "</tr>");
    output += String(row);
    free(row);
  }  
  return output;
}