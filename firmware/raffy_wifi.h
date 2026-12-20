#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include "web_interface.h"

// Include this file after the existing handleCommand() definition.
static WebServer raffyWeb(80);
static bool raffyWebReady = false;

static void raffySendWebStats() {
  char json[128];
  snprintf(json, sizeof(json), "{\"hunger\":%d,\"happiness\":%d,\"energy\":%d,\"state\":\"%s\"}", hunger, happiness, energy, getStateName());
  raffyWeb.sendHeader("Cache-Control", "no-store");
  raffyWeb.send(200, "application/json", json);
}

static void setupRaffyWeb(const char* password) {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP("Raffy", password)) {
    Serial.println("Raffy Wi-Fi failed");
    return;
  }
  raffyWeb.on("/", HTTP_GET, [](){ raffyWeb.send_P(200, "text/html; charset=utf-8", RAFFY_WEB_PAGE); });
  raffyWeb.on("/api/stats", HTTP_GET, raffySendWebStats);
  raffyWeb.on("/api/feed", HTTP_POST, [](){ handleCommand('f'); raffySendWebStats(); });
  raffyWeb.on("/api/play", HTTP_POST, [](){ handleCommand('p'); raffySendWebStats(); });
  raffyWeb.on("/api/sleep", HTTP_POST, [](){ handleCommand('s'); raffySendWebStats(); });
  raffyWeb.on("/api/wake", HTTP_POST, [](){ handleCommand('w'); raffySendWebStats(); });
  raffyWeb.begin();
  raffyWebReady = true;
  Serial.print("Raffy website: http://");
  Serial.println(WiFi.softAPIP());
}

static void handleRaffyWeb() {
  if (raffyWebReady) raffyWeb.handleClient();
}
