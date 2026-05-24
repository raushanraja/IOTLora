/*
 * LoRa RA-02 Sender (ESP32-C3)
 *
 * Periodically sends packets with a rising counter.
 * Wiring (RA-02 → ESP32-C3):
 *   NSS  → GPIO8
 *   RST  → GPIO4
 *   DIO0 → GPIO2
 *   SCK  → GPIO6
 *   MOSI → GPIO7
 *   MISO → GPIO5
 *   VCC  → 3.3V
 *   GND  → GND
 */

#include <SPI.h>
#include <LoRa.h>

static constexpr int ss   = LORA_NSS;
static constexpr int rst  = LORA_RST;
static constexpr int dio0 = LORA_DIO0;
static constexpr long freq = LORA_FREQ;    // 868 MHz (EU) / 915E6 (US)

static uint32_t packetCount = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);  // wait for USB CDC enumeration

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, ss);
  LoRa.setPins(ss, rst, dio0);

  if (!LoRa.begin(freq)) {
    Serial.println("LoRa init failed!");
    while (1) delay(100);
  }

  Serial.printf("LoRa Sender ready @ %d Hz\n", freq);
}

void loop() {
  char buf[64];
  snprintf(buf, sizeof(buf), "Hello from sender #%lu", ++packetCount);

  Serial.printf("TX → %s\n", buf);

  LoRa.beginPacket();
  LoRa.print(buf);
  LoRa.endPacket();

  delay(5000);
}
