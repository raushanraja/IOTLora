/*
 * LoRa RA-02 Receiver (ESP32-C3)
 *
 * Listens for incoming LoRa packets and prints them to serial.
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
static constexpr long freq = LORA_FREQ;

void setup() {
  while (!Serial){
      ; // wait for serial port to connect. Needed for native USB
      Serial.begin(115200);
      delay(1000);
  }
  Serial.println("LoRa Receiver");
  delay(2000);  // wait for USB CDC enumeration

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, ss);
  LoRa.setPins(ss, rst, dio0);

  if (!LoRa.begin(freq)) {
    Serial.println("LoRa init failed!");
    while (1) delay(100);
  }

  Serial.printf("LoRa Receiver ready @ %d Hz\n", freq);

  LoRa.receive();  // enter continuous receive mode
}

void loop() {
  int pktSize = LoRa.parsePacket();
  if (pktSize == 0) return;

  char buf[128];
  int i = 0;
  while (LoRa.available() && i < (int)sizeof(buf) - 1) {
    buf[i++] = (char)LoRa.read();
  }
  buf[i] = '\0';

  Serial.printf("RX  [rssi=%d dBm  snr=%.1f dB] ← %s\n",
                LoRa.packetRssi(), LoRa.packetSnr(), buf);
}
