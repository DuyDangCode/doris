// =============================================================================
// TEST NHANH ESP32-C3 SUPERMINI (KHÔNG CẦN NỐI DÂY, KHÔNG CẦN THƯ VIỆN NGOÀI)
// - Nháy LED xanh có sẵn trên bo mạch (GPIO8, Active LOW) mỗi 0.5 giây
// - Nhấn giữ nút BOOT (GPIO9) trên bo mạch để bật sáng LED liên tục
// - In thông tin Chip + MAC Wi-Fi + nhịp tim lên Serial Monitor (115200 baud)
// =============================================================================
#include <Arduino.h>
#include <WiFi.h>

#define LED_BUILTIN_C3 8   // LED xanh trên ESP32-C3 SuperMini (LOW = sáng, HIGH = tắt)
#define BTN_BOOT_C3    9   // Nút BOOT có sẵn trên bo mạch

uint32_t lastBlinkMs = 0;
bool ledOn = false;
uint32_t tickCount = 0;

void setup() {
  pinMode(LED_BUILTIN_C3, OUTPUT);
  digitalWrite(LED_BUILTIN_C3, HIGH);  // Tắt LED lúc khởi động
  pinMode(BTN_BOOT_C3, INPUT_PULLUP);

  Serial.begin(115200);
  delay(1500);  // Chờ USB CDC ổn định (không dùng while(!Serial) để LED vẫn nháy khi cắm sạc)

  WiFi.mode(WIFI_STA);
  Serial.println("\n=== ESP32-C3 SUPERMINI TEST OK ===");
  Serial.print("Chip Model: ");
  Serial.println(ESP.getChipModel());
  Serial.print("WiFi MAC:   ");
  Serial.println(WiFi.macAddress());
  Serial.println("Nhan giu nut BOOT (GPIO9) de test nut bam...");
}

void loop() {
  const uint32_t now = millis();

  // Nếu đang nhấn giữ nút BOOT (GPIO9) -> bật sáng LED liên tục
  if (digitalRead(BTN_BOOT_C3) == LOW) {
    digitalWrite(LED_BUILTIN_C3, LOW);
    Serial.println("[BOOT] Dang nhan nut -> LED SANG");
    delay(200);
    return;
  }

  // Nháy LED mỗi 500ms
  if (now - lastBlinkMs >= 500) {
    lastBlinkMs = now;
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN_C3, ledOn ? LOW : HIGH);
    Serial.printf("Tick #%lu | LED: %s\n", static_cast<unsigned long>(++tickCount),
                  ledOn ? "SANG" : "TAT");
  }
}
