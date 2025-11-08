#include <task_handler.h>
#include "door_button_task.h" 

// void handleWebSocketMessage(String message)
// {
//     Serial.println(message);
//     StaticJsonDocument<256> doc;

//     DeserializationError error = deserializeJson(doc, message);
//     if (error)
//     {
//         Serial.println("Lỗi parse JSON!");
//         return;
//     }
//     JsonObject value = doc["value"];
//     if (doc["page"] == "device")
//     {
//         if (!value.containsKey("gpio") || !value.containsKey("status")) 
//         {
//             Serial.println("JSON thiếu thông tin gpio hoặc status");
//             return;
//         }

//         int gpio = value["gpio"];
//         String status = value["status"].as<String>();

//         Serial.printf("Điều khiển GPIO %d → %s\n", gpio, status.c_str());
//         pinMode(gpio, OUTPUT);
//         if (status.equalsIgnoreCase("ON"))
//         {
//             digitalWrite(gpio, HIGH);
//             Serial.printf("GPIO %d ON\n", gpio);
//         }
//         else if (status.equalsIgnoreCase("OFF"))
//         {
//             digitalWrite(gpio, LOW);
//             Serial.printf("GPIO %d OFF\n", gpio);
//         }
//     }
//     else if (doc["page"] == "setting")
//     {
//         String WIFI_SSID = doc["value"]["ssid"].as<String>();
//         String WIFI_PASS = doc["value"]["password"].as<String>();
//         String CORE_IOT_TOKEN = doc["value"]["token"].as<String>();
//         String CORE_IOT_SERVER = doc["value"]["server"].as<String>();
//         String CORE_IOT_PORT = doc["value"]["port"].as<String>();

//         Serial.println("📥 Nhận cấu hình từ WebSocket:");
//         Serial.println("SSID: " + WIFI_SSID);
//         Serial.println("PASS: " + WIFI_PASS);
//         Serial.println("TOKEN: " + CORE_IOT_TOKEN);
//         Serial.println("SERVER: " + CORE_IOT_SERVER);
//         Serial.println("PORT: " + CORE_IOT_PORT);

//         // Gọi hàm lưu cấu hình
//         Save_info_File(WIFI_SSID, WIFI_PASS, CORE_IOT_TOKEN, CORE_IOT_SERVER, CORE_IOT_PORT);

//         // Phản hồi lại client (tùy chọn)
//         String msg = "{\"status\":\"ok\",\"page\":\"setting_saved\"}";
//         ws.textAll(msg);
//     }
// }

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

    if (doc["page"] == "door" && value["action"] == "open") {
        door_request_pulse();         // 1s pulse + beep
        return;
    }

    // ========= 1️⃣ Handle DOOR open request =========
    if (doc["page"] == "door")
    {
        String action = value["action"] | "";
        if (action == "open")
        {
            Serial.println("🚪 Door open requested via WebSocket");
            door_request_pulse();          // ✅ Trigger relay 46 ON→1s→OFF
        }
        return;
    }

    // ========= 2️⃣ Handle relay device (if still used) =========
    else if (doc["page"] == "device")
    {
        if (!value.containsKey("gpio") || !value.containsKey("status"))
        {
            Serial.println("⚠️ JSON missing gpio/status");
            return;
        }

        int gpio = value["gpio"];
        String status = value["status"].as<String>();

        Serial.printf("GPIO %d → %s\n", gpio, status.c_str());
        pinMode(gpio, OUTPUT);
        if (status.equalsIgnoreCase("ON"))  digitalWrite(gpio, HIGH);
        else                                digitalWrite(gpio, LOW);
    }

    // ========= 3️⃣ Handle configuration settings =========
    else if (doc["page"] == "setting")
    {
        String WIFI_SSID = value["ssid"].as<String>();
        String WIFI_PASS = value["password"].as<String>();
        String CORE_IOT_TOKEN = value["token"].as<String>();
        String CORE_IOT_SERVER = value["server"].as<String>();
        String CORE_IOT_PORT = value["port"].as<String>();

        Serial.println("📥 Received configuration from WebSocket:");
        Serial.println("SSID: " + WIFI_SSID);
        Serial.println("PASS: " + WIFI_PASS);
        Serial.println("TOKEN: " + CORE_IOT_TOKEN);
        Serial.println("SERVER: " + CORE_IOT_SERVER);
        Serial.println("PORT: " + CORE_IOT_PORT);

        Save_info_File(WIFI_SSID, WIFI_PASS, CORE_IOT_TOKEN, CORE_IOT_SERVER, CORE_IOT_PORT);

        ws.textAll("{\"status\":\"ok\",\"page\":\"setting_saved\"}");
    }
}