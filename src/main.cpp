#include "global.h"
// #include "coreiot.h"
#include "task_check_info.h"
// #include "task_core_iot.h"
#include "task_webserver.h"
#include "door_button_task.h"

// ========== AP client monitor: auto-open on client connect ==========
#include <WiFi.h>

// static const unsigned long AUTO_OPEN_MIN_INTERVAL_MS = 10UL * 1000UL; // 10s giữa 2 lần auto-open
// static const uint32_t AP_MON_POLL_MS = 1000; // poll mỗi 1s

// static int apmon_lastStationCount = 0;
// static unsigned long apmon_lastAutoOpenMs = 0;

// void ap_client_monitor_task(void* pv) {
//   (void) pv;
//   apmon_lastStationCount = WiFi.softAPgetStationNum();
//   apmon_lastAutoOpenMs = 0;

//   for (;;) {
//     int n = WiFi.softAPgetStationNum(); // số client đang kết nối tới softAP
//     // phát hiện transition 0 -> >0
//     if (apmon_lastStationCount == 0 && n > 0) {
//       unsigned long now = millis();
//       if (now - apmon_lastAutoOpenMs >= AUTO_OPEN_MIN_INTERVAL_MS) {
//         Serial.printf("[AP_MON] Client connected (count=%d). Auto-opening door.\n", n);
//         apmon_lastAutoOpenMs = now;
//         // gọi non-blocking request để task door xử lý (không block WS)
//         door_request_pulse();
//       } else {
//         unsigned long remain = AUTO_OPEN_MIN_INTERVAL_MS - (now - apmon_lastAutoOpenMs);
//         Serial.printf("[AP_MON] Client connected but within cool-down (%lu ms left)\n", remain);
//       }
//     }
//     apmon_lastStationCount = n;
//     vTaskDelay(pdMS_TO_TICKS(AP_MON_POLL_MS));
//   }
// }

static const unsigned long AUTO_OPEN_MIN_INTERVAL_MS = 1000UL; // 1s cooldown giữa 2 lần auto-open
static const uint32_t AP_MON_POLL_MS = 800; // poll mỗi 800ms

static int apmon_lastStationCount = 0;
static unsigned long apmon_lastAutoOpenMs = 0;

void ap_client_monitor_task(void* pv) {
  (void) pv;
  apmon_lastStationCount = WiFi.softAPgetStationNum();
  apmon_lastAutoOpenMs = 0;

  for (;;) {
    int n = WiFi.softAPgetStationNum(); // số client đang connect tới softAP

    // nếu số client tăng (có kết nối mới) thì auto-open
    if (n > apmon_lastStationCount) {
      unsigned long now = millis();
      if (AUTO_OPEN_MIN_INTERVAL_MS == 0 || (now - apmon_lastAutoOpenMs >= AUTO_OPEN_MIN_INTERVAL_MS)) {
        Serial.printf("[AP_MON] New client(s) connected (before=%d, now=%d). Auto-opening door.\n", apmon_lastStationCount, n);
        apmon_lastAutoOpenMs = now;
        door_request_pulse(); // non-blocking, door task xử lý
      } else {
        unsigned long remain = AUTO_OPEN_MIN_INTERVAL_MS - (now - apmon_lastAutoOpenMs);
        Serial.printf("[AP_MON] New client but within cool-down (%lu ms left)\n", remain);
      }
    }

    apmon_lastStationCount = n;
    vTaskDelay(pdMS_TO_TICKS(AP_MON_POLL_MS));
  }
}

void monitor_task(void* pv) {
  const size_t MIN_HEAP = 30 * 1024; // threshold 30KB (tùy hardware)
  for (;;) {
    size_t h = ESP.getFreeHeap();
    Serial.printf("[Monitor] FreeHeap=%u\n", (unsigned)h);
    if (h < MIN_HEAP) {
      Serial.println("[Monitor] Low heap, restarting...");
      vTaskDelay(pdMS_TO_TICKS(200));
      ESP.restart();
    }
    vTaskDelay(pdMS_TO_TICKS(60 * 1000)); // check mỗi 60s
  }
}

void setup() {
  Serial.begin(115200);
  delay(20);
  check_info_File(0);

  xTaskCreate(door_button_task, "Door Button Task", 4096, NULL, 2, NULL); 
  xTaskCreate(monitor_task, "Monitor", 3072, NULL, 1, NULL);
  xTaskCreate(ap_client_monitor_task, "APMonitor", 2048, NULL, 1, NULL);
  Webserver_reconnect();
}

void loop() {
  if (check_info_File(1))
  {
    if (!Wifi_reconnect())
    {
      Webserver_stop();
    }
    else
    {
      // CORE_IOT_reconnect();
    }
  }
  Webserver_reconnect();
}