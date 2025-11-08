#include "task_wifi.h"
#include <WiFi.h>

// Pick an AP subnet that won't clash with your home router.
// If you insist on 192.168.1.1, replace 10 with 1 below.
static const IPAddress AP_IP(192,168,1,1);
static const IPAddress AP_GW(192,168,1,1);
static const IPAddress AP_MASK(255,255,255,0);

void startAP()
{
    WiFi.mode(WIFI_AP);

    // 1) Configure AP interface IP BEFORE starting the AP
    if (!WiFi.softAPConfig(AP_IP, AP_GW, AP_MASK)) {
        Serial.println("⚠️ softAPConfig failed, using default 192.168.4.1");
    }

    // 2) Start AP
    WiFi.softAP(String(SSID_AP), String(PASS_AP));

    Serial.print("AP SSID: ");
    Serial.println(SSID_AP);
    Serial.print("AP IP:   ");
    Serial.println(WiFi.softAPIP());   // should print 192.168.10.1 (or your choice)
}

void startSTA()
{
    if (WIFI_SSID.isEmpty()) {
        return; // don't vTaskDelete(NULL); can kill loopTask
    }

    // Optional: keep both STA and AP alive
    // WiFi.mode(WIFI_AP_STA);  // <-- use this if you want AP + STA together
    // Otherwise just STA:
    WiFi.mode(WIFI_STA);

    if (WIFI_PASS.isEmpty()) WiFi.begin(WIFI_SSID.c_str());
    else                     WiFi.begin(WIFI_SSID.c_str(), WIFI_PASS.c_str());

    while (WiFi.status() != WL_CONNECTED) {
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
    xSemaphoreGive(xBinarySemaphoreInternet);
}

bool Wifi_reconnect()
{
    if (WiFi.status() == WL_CONNECTED) return true;
    startSTA();
    return false;
}
