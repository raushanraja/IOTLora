/*
 * LoRa RA-02 Receiver (ESP32-C3) with OLED Display
 *
 * Listens for incoming LoRa packets, prints to serial and displays on OLED.
 *
 * Wiring (RA-02 → ESP32-C3):
 *   NSS  → GPIO10   RST  → GPIO4    DIO0 → GPIO2
 *   SCK  → GPIO6    MOSI → GPIO7    MISO → GPIO5
 *   VCC  → 3.3V     GND  → GND
 *
 * Wiring (OLED SSD1306 128x64 I2C → ESP32-C3):
 *   SDA  → GPIO1    SCL  → GPIO3
 *   VCC  → 3.3V     GND  → GND
 */

#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static constexpr int ss   = LORA_NSS;
static constexpr int rst  = LORA_RST;
static constexpr int dio0 = LORA_DIO0;
static constexpr long freq = LORA_FREQ;

// ── I2C OLED (SSD1306) ──
static constexpr int OLED_SDA    = 1;
static constexpr int OLED_SCL    = 3;
static constexpr int OLED_WIDTH  = 128;
static constexpr int OLED_HEIGHT = 64;
static constexpr int OLED_ADDR   = 0x3C;

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

void setup() {
  // Turn off onboard NeoPixel (GPIO8) and hold reset so it stays off
  neopixelWrite(RGB_BUILTIN, 0, 0, 0);
  pinMode(PIN_NEOPIXEL, OUTPUT);
  digitalWrite(PIN_NEOPIXEL, HIGH);  // WS2812 idle = LED off

  Serial.begin(115200);
  // Wait up to 3 s for USB CDC enumeration, so first messages aren't lost
  for (unsigned long start = millis(); !Serial && millis() - start < 3000; ) {
    delay(10);
  }
  Serial.println("LoRa Receiver");

  // ── OLED init ──
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed!");
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("LoRa Receiver"));
    display.println(F("Waiting..."));
    display.display();
    delay(1500);
  }

  // ── LoRa init ──
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, ss);
  LoRa.setPins(ss, rst, dio0);

  if (!LoRa.begin(freq)) {
    Serial.println("LoRa init failed!");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("LoRa FAILED!");
    display.display();
    while (1) delay(100);
  }

  Serial.printf("LoRa Receiver ready @ %d Hz\n", freq);

  // Show ready on OLED
  display.clearDisplay();
  display.setCursor(0, 8);
  display.println(F("LoRa Receiver"));
  display.println(F("Ready @ 433 MHz"));
  display.display();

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

  int rssi = LoRa.packetRssi();
  float snr = LoRa.packetSnr();

  Serial.printf("RX  [rssi=%d dBm  snr=%.1f dB] <- %s\n", rssi, snr, buf);

  // ── Update OLED ──
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 8);  // start one line down to avoid top clipping

  display.print(F("RSSI: "));
  display.print(rssi);
  display.println(F(" dBm"));

  display.print(F("SNR:  "));
  display.print(snr, 1);
  display.println(F(" dB"));

  // horizontal line
  display.drawFastHLine(0, 28, OLED_WIDTH, SSD1306_WHITE);

  display.setCursor(0, 32);
  display.setTextWrap(true);
  display.println(buf);

  display.display();
}
