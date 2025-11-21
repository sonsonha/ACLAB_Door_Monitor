#include "task_webserver.h"
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>

// ====== Global objects ======
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

bool webserver_isrunning = false;
bool handler_registered = false;

// ===== Forward from task_handler.cpp =====
extern void handleWebSocketMessage(String message);

// ===== WebSocket event handler =====
static void onWsEvent(AsyncWebSocket * server,
                      AsyncWebSocketClient * client,
                      AwsEventType type,
                      void * arg,
                      uint8_t * data,
                      size_t len)
{
    switch (type)
    {
    case WS_EVT_CONNECT:
        Serial.printf("[WS] Client #%u connected\n", client->id());
        break;

    case WS_EVT_DISCONNECT:
        Serial.printf("[WS] Client #%u disconnected\n", client->id());
        break;

    case WS_EVT_DATA:
        {
            String msg;
            for (size_t i = 0; i < len; i++) msg += (char)data[i];
            handleWebSocketMessage(msg);
        }
        break;

    case WS_EVT_PONG:
    case WS_EVT_ERROR:
        break;
    }
}

// ===== Register HTTP + WS Handlers (only once) =====
static void register_handlers_once()
{
    if (handler_registered) return;
    handler_registered = true;

    // LittleFS hosting
    server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

    // Attach WebSocket
    ws.onEvent(onWsEvent);
    server.addHandler(&ws);

    Serial.println("[WebServer] Handlers registered.");
}

// ===== Start server =====
void Webserver_start()
{
    if (webserver_isrunning) return;   // already started

    // Allow starting when in STA connected OR when running softAP
    wifi_mode_t mode = WiFi.getMode();
    bool isAPMode = (mode == WIFI_AP) || (mode == WIFI_AP_STA);

    if (!(WiFi.status() == WL_CONNECTED || isAPMode))
    {
        Serial.println("[WebServer] Not starting: no STA connection and not in AP mode");
        return;
    }

    if (!LittleFS.begin(true)) {
        Serial.println("[LittleFS] Mount failed!");
    }

    register_handlers_once();

    server.begin();
    webserver_isrunning = true;
    Serial.println("[WebServer] Started.");
}

// ===== Stop server =====
void Webserver_stop()
{
    if (!webserver_isrunning) return;

    server.end();
    ws.closeAll();

    webserver_isrunning = false;
    Serial.println("[WebServer] Stopped.");
}

// ===== Reconnect logic =====
// ===== Reconnect logic =====
void Webserver_reconnect()
{
    // Start server if we're either STA-connected OR running as AP (AP or AP+STA)
    wifi_mode_t mode = WiFi.getMode();
    bool isAPMode = (mode == WIFI_AP) || (mode == WIFI_AP_STA);

    if (WiFi.status() == WL_CONNECTED || isAPMode)
    {
        if (!webserver_isrunning)
            Webserver_start();
    }
    else
    {
        if (webserver_isrunning)
            Webserver_stop();
    }
}

// ===== WebSocket send =====
void Webserver_sendata(const String &data)
{
    if (!webserver_isrunning) return;
    ws.textAll(data);
}

// cleanup stale WS clients (call from loop or monitor task)
void Webserver_cleanup()
{
    ws.cleanupClients();
}
