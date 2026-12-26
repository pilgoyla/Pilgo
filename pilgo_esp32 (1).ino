/*
 * PİLGO – ESP32 (Twin AIoT) VERİCİ yazılımı
 * ------------------------------------------------------------
 * Kart yalnızca verici: bilgisayara USB seri üzerinden olay gönderir,
 * geri bildirim (LED / buzzer) yoktur. Puan hesabını panel yapar.
 *
 *  - IR kumanda tuşu   -> {"t":"key","k":"5"}
 *  - Pil sensörü       -> {"t":"drop"}
 *
 * Gerekli kütüphane: "IRremote" (Armin Joachimsmeyer) v4.x
 * !!! PİNLERİ KENDİ KARTINIZA GÖRE DEĞİŞTİRİN !!!
 */
#include <Arduino.h>
#include <IRremote.hpp>

// ---------- PİN AYARLARI ----------
#define IR_RX_PIN         14    // IR alıcı (OUT/Signal)
#define DROP_PIN          27    // Pil kutusu sensörü (dijital çıkış)
#define DROP_ACTIVE_LEVEL LOW   // Sensör engel görünce verdiği seviye
#define DROP_DEBOUNCE_MS  1500  // Aynı pili iki kez saymamak için bekleme

// ---------- KUMANDA TUŞ HARİTASI ----------
// Bilinmeyen tuşlar {"t":"raw","cmd":N} olarak gönderilir; panelin Cihaz günlüğünde
// görünür. O sayıyı aşağıya ekleyerek kendi kumandanızı tanıtın.
struct KeyMap { uint8_t cmd; const char* k; };
const KeyMap KEYS[] = {
  {0x16, "0"}, {0x0C, "1"}, {0x18, "2"}, {0x5E, "3"}, {0x08, "4"},
  {0x1C, "5"}, {0x5A, "6"}, {0x42, "7"}, {0x52, "8"}, {0x4A, "9"},
  {0x45, "C"},   // CH-   -> Sil / oturumu kapat
  {0x09, "C"},   // EQ    -> Sil
  {0x43, "OK"},  // PLAY  -> Onay
  {0x46, "OK"}   // CH    -> Onay
};

bool lastDropActive = false;
uint32_t lastDropMs = 0;

void sendKey(uint8_t cmd) {
  for (auto &m : KEYS) {
    if (m.cmd == cmd) {
      Serial.print("{\"t\":\"key\",\"k\":\""); Serial.print(m.k); Serial.println("\"}");
      return;
    }
  }
  Serial.print("{\"t\":\"raw\",\"cmd\":"); Serial.print(cmd); Serial.println("}");
}

void setup() {
  Serial.begin(115200);
  pinMode(DROP_PIN, INPUT_PULLUP);
  IrReceiver.begin(IR_RX_PIN, DISABLE_LED_FEEDBACK);
  delay(300);
  Serial.println("{\"t\":\"hello\",\"fw\":\"pilgo-esp32-tx-1.1\"}");
}

void loop() {
  // 1) IR kumanda
  if (IrReceiver.decode()) {
    auto &d = IrReceiver.decodedIRData;
    if (d.protocol != UNKNOWN && !(d.flags & IRDATA_FLAGS_IS_REPEAT)) sendKey((uint8_t)d.command);
    IrReceiver.resume();
  }

  // 2) Pil sensörü ("boş -> engelli" geçişinde bir kez tetikle)
  bool active = (digitalRead(DROP_PIN) == DROP_ACTIVE_LEVEL);
  if (active && !lastDropActive && millis() - lastDropMs > DROP_DEBOUNCE_MS) {
    lastDropMs = millis();
    Serial.println("{\"t\":\"drop\"}");
  }
  lastDropActive = active;
}
