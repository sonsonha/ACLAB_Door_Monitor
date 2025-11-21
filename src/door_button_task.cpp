#include "door_button_task.h"

// ---- Pins (Waveshare ESP32-S3 Relay 6CH) ----
static constexpr int BTN1_GPIO = 39;   // KEY1
static constexpr int BTN2_GPIO = 40;   // KEY2
static constexpr int DOOR_GPIO = 46;   // Relay CH6 (door)
static constexpr int BUZZ_GPIO = 21;   // Passive buzzer

// Relay logic: Waveshare relays are active-HIGH by default.
static constexpr bool RELAY_ACTIVE_LOW = false;

// Timings
static constexpr uint32_t PULSE_MS    = 1000;  // door unlock pulse
static constexpr uint32_t DEBOUNCE_MS = 30;    // debounce
static constexpr uint32_t POLL_MS     = 8;     // poll period

// Buzzer (passive) via LEDC PWM
static constexpr int BUZZ_LEDC_CH = 0;
static constexpr int BUZZ_FREQ_HZ = 2000;      // 2 kHz pleasant beep
static constexpr int BUZZ_RES_BITS = 10;       // 10-bit (0..1023)

static volatile bool pulse_request_pending = false;
static volatile bool pulse_in_progress = false;

static inline void door_set(bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(DOOR_GPIO, on ? LOW : HIGH);
  } else {
    digitalWrite(DOOR_GPIO, on ? HIGH : LOW);
  }
}

void buzzer_beep(uint16_t ms) {
  // Start PWM
  ledcWriteTone(BUZZ_LEDC_CH, BUZZ_FREQ_HZ);
  // A medium duty (about 40%) sounds fine
  ledcWrite(BUZZ_LEDC_CH, (1 << BUZZ_RES_BITS) * 4 / 10);
  vTaskDelay(pdMS_TO_TICKS(ms));
  // Stop PWM
  ledcWrite(BUZZ_LEDC_CH, 0);
  ledcWriteTone(BUZZ_LEDC_CH, 0);
}

// static void pulseDoor() {
//   if (pulse_in_progress) return;
//   pulse_in_progress = true;

//   // turn ON relay + beep feedback
//   door_set(true);
//   buzzer_beep(120);

//   vTaskDelay(pdMS_TO_TICKS(PULSE_MS));

//   // turn OFF relay
//   door_set(false);

//   pulse_in_progress = false;
// }

static void pulseDoor() {
  if (pulse_in_progress) return;
  pulse_in_progress = true;

  // turn ON relay + beep feedback
  door_set(true);
  buzzer_beep(120);

  vTaskDelay(pdMS_TO_TICKS(PULSE_MS));

  // turn OFF relay
  door_set(false);

  pulse_in_progress = false;
}

void door_request_pulse() { 
  pulse_request_pending = true;
}

void door_button_task(void *pvParameters) {
  // Relay output
  pinMode(DOOR_GPIO, OUTPUT);
  door_set(false);  // ensure OFF

  // Buttons with internal pull-ups (expect press -> GND)
  pinMode(BTN1_GPIO, INPUT_PULLUP);
  pinMode(BTN2_GPIO, INPUT_PULLUP);

  // Buzzer LEDC setup
  ledcAttachPin(BUZZ_GPIO, BUZZ_LEDC_CH);
  ledcSetup(BUZZ_LEDC_CH, BUZZ_FREQ_HZ, BUZZ_RES_BITS);
  ledcWrite(BUZZ_LEDC_CH, 0);

  // Initial read + log to help diagnose wiring
  int raw1 = digitalRead(BTN1_GPIO);
  int raw2 = digitalRead(BTN2_GPIO);
  Serial.printf("[Buttons] Boot states 39=%s, 40=%s (expect HIGH when not pressed)\n",
                raw1 ? "HIGH" : "LOW", raw2 ? "HIGH" : "LOW");

  // Debounce trackers
  int last1 = raw1, last2 = raw2;
  int stable1 = raw1, stable2 = raw2;
  uint32_t t1 = millis(), t2 = millis();

  for (;;) {
    int r1 = digitalRead(BTN1_GPIO);
    int r2 = digitalRead(BTN2_GPIO);
    uint32_t now = millis();

    // BTN1 debounce
    if (r1 != last1) { last1 = r1; t1 = now; }
    else if ((now - t1) > DEBOUNCE_MS && r1 != stable1) {
      stable1 = r1;
      if (stable1 == LOW) {
        Serial.println("[Button] KEY1 pressed");
        pulse_request_pending = true;
      }
    }

    // BTN2 debounce
    if (r2 != last2) { last2 = r2; t2 = now; }
    else if ((now - t2) > DEBOUNCE_MS && r2 != stable2) {
      stable2 = r2;
      if (stable2 == LOW) {
        Serial.println("[Button] KEY2 pressed");
        pulse_request_pending = true;
      }
    }

    if (pulse_request_pending && !pulse_in_progress) {
      // reset flag trước khi thực thi để tránh double-read
      pulse_request_pending = false;
      pulseDoor(); // đây là gọi blocking nhưng ở trong task riêng => an toàn
    }

    vTaskDelay(pdMS_TO_TICKS(POLL_MS));
  }
}
