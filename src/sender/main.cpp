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

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "oled.h"

static constexpr int ss   = LORA_NSS;
static constexpr int rst  = LORA_RST;
static constexpr int dio0 = LORA_DIO0;
static constexpr long freq = LORA_FREQ;

static constexpr unsigned long ACK_TIMEOUT = 5000;
static const char CMD[] = "HELLO";

static Adafruit_SSD1306 display(oled::kWidth, oled::kHeight, &Wire, -1);
static oled::Module oledUi(display);
static uint32_t uid = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  // OLED init
  if (!oledUi.begin(F("LoRa Sender"))) {
    Serial.println("OLED init failed!");
  } else {
    delay(1500);
  }

  // SPI + LoRa init
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, ss);
  LoRa.setPins(ss, rst, dio0);

  if (!LoRa.begin(freq)) {
    Serial.println("LoRa init failed!");
    oledUi.showFatal("LoRa FAILED!");
    while (1) delay(100);
  }

  LoRa.setSignalBandwidth(125);
  LoRa.setSpreadingFactor(7);
  LoRa.setCodingRate4(5);
  LoRa.setTxPower(17);
  LoRa.setPreambleLength(8);

  Serial.printf("LoRa Sender ready @ %.0f Hz\n", (double)freq);
  oledUi.showReady("LoRa Sender", "Ready @ 433 MHz");
}

void loop() {
  uid++;

  // -- transmit --
  char txBuf[64];
  snprintf(txBuf, sizeof(txBuf), "#%lu:%s", uid, CMD);
  Serial.printf("TX -> %s\n", txBuf);

  oled::SenderStatusScreen txScreen = {uid, CMD, "TX", "Waiting for ACK"};
  oledUi.showSenderStatus(txScreen);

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

    char expected[32];
    snprintf(expected, sizeof(expected), "#%lu:ACK", uid);
    if (strncmp(rxBuf, expected, strlen(expected)) == 0) {
      Serial.printf("ACK <- %s\n", rxBuf);
      oled::SenderStatusScreen ackScreen = {uid, CMD, "ACK", rxBuf};
      oledUi.showSenderStatus(ackScreen);
      acked = true;
      break;
    }
  }

  if (!acked) {
    Serial.printf("#%lu timeout\n", uid);
    oled::SenderStatusScreen timeoutScreen = {uid, CMD, "TIMEOUT", "No ACK received"};
    oledUi.showSenderStatus(timeoutScreen);
  } else {
    delay(250);
  }

  LoRa.receive();
}
