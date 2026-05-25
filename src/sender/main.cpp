/*
 * LoRa RA-02 Sender (ESP32-C3) with ACK-wait
 *
 * Transmits a command, waits up to 5 s for an ACK, then
 * immediately proceeds to the next cycle.
 *
 * Wiring (RA-02 -> ESP32-C3):
 *   NSS  -> GPIO10   RST  -> GPIO4    DIO0 -> GPIO2
 *   SCK  -> GPIO6    MOSI -> GPIO7    MISO -> GPIO5
 *   VCC  -> 3.3V     GND  -> GND
 */

#include <SPI.h>
#include <LoRa.h>

static constexpr int ss   = LORA_NSS;
static constexpr int rst  = LORA_RST;
static constexpr int dio0 = LORA_DIO0;
static constexpr long freq = LORA_FREQ;

static constexpr unsigned long ACK_TIMEOUT = 5000;

// Change this to send different commands
static const char CMD[] = "HELLO";

static uint32_t uid = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, ss);
  LoRa.setPins(ss, rst, dio0);

  if (!LoRa.begin(freq)) {
    Serial.println("LoRa init failed!");
    while (1) delay(100);
  }

  Serial.printf("LoRa Sender ready @ %d Hz\n", freq);
  LoRa.receive();
}

void loop() {
  uid++;

  // -- transmit --
  char txBuf[64];
  snprintf(txBuf, sizeof(txBuf), "#%lu:%s", uid, CMD);
  Serial.printf("TX -> %s\n", txBuf);

  LoRa.beginPacket();
  LoRa.print(txBuf);
  LoRa.endPacket();

  // -- listen for ACK --
  LoRa.receive();

  unsigned long start = millis();
  bool acked = false;

  while (millis() - start < ACK_TIMEOUT) {
    int pktSize = LoRa.parsePacket();
    if (pktSize == 0) continue;

    char rxBuf[64];
    int i = 0;
    while (LoRa.available() && i < (int)sizeof(rxBuf) - 1) {
      rxBuf[i++] = (char)LoRa.read();
    }
    rxBuf[i] = '\0';

    // check for ACK matching our UID
    char expected[32];
    snprintf(expected, sizeof(expected), "#%lu:ACK", uid);
    if (strncmp(rxBuf, expected, strlen(expected)) == 0) {
      Serial.printf("ACK <- %s\n", rxBuf);
      acked = true;
      break;
    }
  }

  if (!acked) {
    Serial.printf("#%lu timeout\n", uid);
  } else {
    // give receiver time to switch back to RX before next TX
    delay(250);
  }

  // back to receive and loop
  LoRa.receive();
}
