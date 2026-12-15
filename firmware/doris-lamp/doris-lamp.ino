// =============================================================================
// DORIS LAMP — ĐÈN PIN THÁO RỜI ĐỘC LẬP (ATtiny85 @ 8MHz Internal)
// Tự bật sáng mạnh 100% khi rút khỏi trạm hoặc mất 5V từ USB-C (kể cả khi ESP32 treo)
// =============================================================================
#include <Arduino.h>

#define PIN_LED_PWM 0       // PB0 (Pin 5): PWM -> AO3400 -> 3xAMC7135 -> LED trắng ấm
#define PIN_LOW_BAT_LED 1   // PB1 (Pin 6): LED báo pin yếu
#define PIN_VBUS_SENSE 2    // PB2 (Pin 7): Phát hiện 5V USB-C qua cầu chia áp 10k + 10k
#define PIN_BUTTON 3        // PB3 (Pin 2): Nút nguồn thủ công (INPUT_PULLUP)

#define PWM_NIGHTLIGHT 35   // Sáng dịu khi cắm sạc trên trạm
#define PWM_MEDIUM 115      // Sáng vừa khi cầm tay
#define PWM_HIGH 255        // Sáng mạnh khi rút ra / mất điện

uint8_t manualMode = 1;     // 0 = Tắt, 1 = Sáng mạnh, 2 = Sáng vừa
bool nightLightOn = true;
bool prevDocked = true;
uint32_t vbusLostSinceMs = 0;
bool lastBtnRaw = HIGH;
bool btnStable = HIGH;
uint32_t btnDebounceMs = 0;

// Đo điện áp VCC (pin 18650) bằng tham chiếu nội 1.1V Bandgap của ATtiny85
uint16_t readVccMv() {
  ADMUX = _BV(MUX3) | _BV(MUX2);  // Vbg = 1.1V so với VCC
  delay(2);
  ADCSRA |= _BV(ADSC);
  while (bit_is_set(ADCSRA, ADSC)) {}
  uint16_t result = ADC;
  if (result == 0) return 4200;
  return static_cast<uint16_t>(1125300UL / result);
}

void setup() {
  pinMode(PIN_LED_PWM, OUTPUT);
  pinMode(PIN_LOW_BAT_LED, OUTPUT);
  pinMode(PIN_VBUS_SENSE, INPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  analogWrite(PIN_LED_PWM, PWM_NIGHTLIGHT);
}

void loop() {
  const uint32_t now_ms = millis();
  const bool rawVbus = (digitalRead(PIN_VBUS_SENSE) == HIGH);

  // Lọc dội mất 5V trong 100ms để tránh nhiễu tiếp điểm
  bool docked = prevDocked;
  if (rawVbus) {
    vbusLostSinceMs = 0;
    docked = true;
  } else {
    if (vbusLostSinceMs == 0) vbusLostSinceMs = now_ms;
    if (now_ms - vbusLostSinceMs >= 100UL) docked = false;
  }

  // Khi vừa rút đèn hoặc mất điện -> tự động bật sáng mạnh 100%
  if (prevDocked && !docked) {
    manualMode = 1;
  }
  prevDocked = docked;

  // Đọc nút bấm (debounce 40ms)
  const bool rawBtn = digitalRead(PIN_BUTTON);
  if (rawBtn != lastBtnRaw) {
    btnDebounceMs = now_ms;
    lastBtnRaw = rawBtn;
  }
  if ((now_ms - btnDebounceMs) > 40UL && rawBtn != btnStable) {
    btnStable = rawBtn;
    if (btnStable == LOW) {
      if (docked) {
        nightLightOn = !nightLightOn;
      } else {
        manualMode = (manualMode + 1) % 3;
      }
    }
  }

  // Bảo vệ pin Li-ion 18650
  const uint16_t vccMv = readVccMv();
  uint8_t targetPwm = 0;
  if (docked) {
    targetPwm = nightLightOn ? PWM_NIGHTLIGHT : 0;
    digitalWrite(PIN_LOW_BAT_LED, LOW);
  } else if (vccMv < 3000) {
    targetPwm = 0;  // Ngắt LED bảo vệ cell pin
    digitalWrite(PIN_LOW_BAT_LED, ((now_ms / 300UL) % 2) == 0);
  } else if (vccMv < 3200) {
    targetPwm = (manualMode == 0) ? 0 : PWM_NIGHTLIGHT;  // Giảm sáng tiết kiệm pin
    digitalWrite(PIN_LOW_BAT_LED, ((now_ms / 600UL) % 2) == 0);
  } else {
    digitalWrite(PIN_LOW_BAT_LED, LOW);
    if (manualMode == 1) targetPwm = PWM_HIGH;
    else if (manualMode == 2) targetPwm = PWM_MEDIUM;
  }

  analogWrite(PIN_LED_PWM, targetPwm);
  delay(20);
}
