#include <task_handler.h>
#include "door_button_task.h"
#include "global.h"         // để dùng DOOR_PASSWORD
#include <ArduinoJson.h>
#include <AsyncTCP.h>      // nếu cần tùy build, không bắt buộc dùng trực tiếp
// extern AsyncWebSocket ws; // nếu ws là biến toàn cục, đảm bảo khai báo extern ở header tương ứng

// Rate-limit / brute-force protection (server-side simple)
static int auth_fail_count = 0;
static unsigned long auth_lock_until_ms = 0;
static const int AUTH_FAIL_LIMIT = 5;            // số lần sai trước khi khóa
static const unsigned long AUTH_LOCK_MS = 60UL * 1000UL; // khóa 60s

void handleWebSocketMessage(String message)
{
    Serial.println(message);
    StaticJsonDocument<256> doc;

    DeserializationError error = deserializeJson(doc, message);
    if (error)
    {
        Serial.println("❌ JSON parse error!");
        return;
    }

    JsonObject value = doc["value"];

    // --------- 0) AUTH (password-only) ----------
    if (doc["page"] == "auth")
    {
        // kiểm tra lockout
        unsigned long now = millis();
        if (auth_lock_until_ms != 0 && now < auth_lock_until_ms) {
            // vẫn đang khóa
            Serial.println("[Auth] Attempt while locked");
            ws.textAll("{\"page\":\"auth\",\"status\":\"error\",\"reason\":\"locked\"}");
            return;
        }

        // lấy mật khẩu từ payload (không in ra log)
        String pw = value["password"].as<String>();

        if (pw == String(DOOR_PASSWORD)) {
            // success
            Serial.println("[Auth] OK — queue door pulse");
            auth_fail_count = 0;
            auth_lock_until_ms = 0;

            // Gọi non-blocking request để task door xử lý (không block WS)
            door_request_pulse();

            ws.textAll("{\"page\":\"auth\",\"status\":\"ok\"}");
        } else {
            // fail
            auth_fail_count++;
            Serial.printf("[Auth] FAIL (count=%d)\n", auth_fail_count);

            if (auth_fail_count >= AUTH_FAIL_LIMIT) {
                auth_lock_until_ms = now + AUTH_LOCK_MS;
                Serial.printf("[Auth] Locking for %lu ms\n", AUTH_LOCK_MS);
                ws.textAll("{\"page\":\"auth\",\"status\":\"error\",\"reason\":\"locked_due_to_failed_attempts\"}");
            } else {
                ws.textAll("{\"page\":\"auth\",\"status\":\"error\",\"reason\":\"wrong_password\"}");
            }
        }
        return;
    }

    // ========= 1️⃣ Handle DOOR open request (legacy or direct 'door' messages) =========
    if (doc["page"] == "door")
    {
        String action = value["action"] | "";
        if (action == "open")
        {
            Serial.println("🚪 Door open requested via WebSocket");
            door_request_pulse();          // ✅ Trigger relay 46 ON→1s→OFF (non-blocking request)
        }
        return;
    }

}
