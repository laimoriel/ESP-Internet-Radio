#include "config.h"

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// Web server init
void webServerInit(void) {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){request->redirect("/panel");});
  server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *request){request->send(LittleFS, "/settings.html", String(), false, htmlProcessor);});
  server.on("/panel", HTTP_GET, [](AsyncWebServerRequest *request){request->send(LittleFS, "/panel.html", String(), false, htmlProcessor);});
  server.on("/stats", HTTP_GET, [](AsyncWebServerRequest *request){request->send(LittleFS, "/stats.html", String(), false, htmlProcessor);});
  server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){request->send(LittleFS, "/style.css", "text/css");});
  server.on("/settingsget", HTTP_GET, [](AsyncWebServerRequest *request){handleGetSettings(request);});
  server.onNotFound(notFound);
  server.begin();
}

// Handle GET request from settings.html
void handleGetSettings(AsyncWebServerRequest *request) {
  int params = request->params();
  for(int i = 0; i < params; i++) {
    const AsyncWebParameter* p = request->getParam(i);
    handleParamSettings(p->name().c_str(), p->value().c_str());
  }
  request->redirect("/settings");
}

// Url not found
void notFound(AsyncWebServerRequest *request) {
   request->redirect("/");
}

// Handle events on websocket
void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      ws.cleanupClients(2);
      break;
    case WS_EVT_DISCONNECT:
      break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
      break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

// Init websocket to send async messages to web browser
void initWebSocket(void) {
  ws.onEvent(onEvent);
  server.addHandler(&ws);
}