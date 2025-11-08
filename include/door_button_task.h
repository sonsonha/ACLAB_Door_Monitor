#pragma once
#include <Arduino.h>

// Call this once from setup via xTaskCreate
void door_button_task(void *pvParameters);

// Optional: call from WebSocket handler to trigger pulse from UI
void door_request_pulse();

// Optional: small confirmation beep you can call elsewhere
void buzzer_beep(uint16_t ms = 120);
