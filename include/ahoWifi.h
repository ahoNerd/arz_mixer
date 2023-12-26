AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

String mac2String(uint64_t mac) {
  char buf[13];
  sprintf(buf, "%012llX", mac);
  return String(buf);
}
const char *AP_PASWD = "27272727";

void setup_wifi() {
  WiFi.mode(WIFI_AP);
  delay(200);
  WiFi.softAP(("labtek-" + mac2String(ESP.getEfuseMac())).c_str(), AP_PASWD); // WiFi.softAP(ssid, password, channel, hidden, max_connection) // max_connection = 4 (default) or (0 - 8)
#ifdef devMode
  Serial.println("ESP32 is in Access Point mode");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());
  Serial.print("SSID: ");
  Serial.println(("labtek-" + mac2String(ESP.getEfuseMac())).c_str());
#endif
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
#ifdef devMode
      Serial.printf("WebSocket message: %s\n", (char *)data);
#endif
    if (strcmp((char *)data, "reboot") == 0) {
      shouldReboot = 1;
    }
    else {
      // check if the message starts with a string "rtc"
      if (strncmp((char *)data, "rtc", 3) == 0) {
        // get the date string
        char *dateStr = (char *)data + 3;
        // dateStr will be like this "2023, 12, 26, 0, 51, 20"
        // extract year, month, day, hour, minute, second from the date string
        int year = atoi(strtok(dateStr, ","));
        int month = atoi(strtok(NULL, ",")); // NULL to continue from the previous string
        int day = atoi(strtok(NULL, ",")); // NULL to continue from the previous string
        int hour = atoi(strtok(NULL, ",")); // NULL to continue from the previous string
        int minute = atoi(strtok(NULL, ",")); // NULL to continue from the previous string
        int second = atoi(strtok(NULL, ",")); // NULL to continue from the previous string
        // adjust the rtc
        rtc.adjust(DateTime(year, month, day, hour, minute, second));
#ifdef devMode
        Serial.print("RTC adjusted to: ");
        Serial.println(DateTime(year, month, day, hour, minute, second).timestamp());
#endif
      }
    }
  }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
#ifdef devMode
          Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
#endif
      break;
    case WS_EVT_DISCONNECT:
#ifdef devMode
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
#endif
      break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
      break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

void initWebSocket() {
  ws.onEvent(onEvent);
  server.addHandler(&ws);
}

void notFound(AsyncWebServerRequest *request){
  request->send_P(404, "text/plain", "NOT FOUND");
}

void asyncWeb() {
  initWebSocket();
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(SPIFFS, "/index.html", "text/html"); });
  server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(SPIFFS, "/style.css", "text/css"); });
  server.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(SPIFFS, "/favicon.ico", "image/x-icon"); });
  server.on("/arz.svg", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(SPIFFS, "/arz.svg", "image/svg+xml"); });
  server.on("/settime", HTTP_GET, [](AsyncWebServerRequest *request)
            {
    String year = request->arg("year");
    String month = request->arg("month");
    String day = request->arg("day");
    String hour = request->arg("hour");
    String minute = request->arg("minute");

    DateTime dt(year.toInt(), month.toInt(), day.toInt(), hour.toInt(), minute.toInt(), 0);
    rtc.adjust(dt);

    request->redirect("/"); });
  server.onNotFound(notFound);
  // AsyncElegantOTA.begin(&server);    // Start AsyncElegantOTA
  AsyncElegantOTA.begin(&server, "arz", "yang"); // Start AsyncElegantOTA with authentication
  server.begin();
}