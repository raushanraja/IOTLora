#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

namespace oled {

constexpr int kSda = 1;
constexpr int kScl = 3;
constexpr int kWidth = 128;
constexpr int kHeight = 64;
constexpr int kAddr = 0x3C;

using Display = Adafruit_SSD1306;

struct ReceiverPacketScreen {
  int rssi;
  float snr;
  uint32_t uid;
  const char* cmd;
  const char* result;
};

struct BridgeIdleScreen {
  unsigned long uptimeSeconds;
  int rssi;
  bool hasRssi;
  bool uartConnected;
  uint32_t lastUid;
  const char* lastCmd;
};

struct BridgeProcessingScreen {
  uint32_t uid;
  const char* cmd;
  const char* uartTx;
  const char* ackRx;
  int rssi;
  bool hasRssi;
};

struct SenderStatusScreen {
  uint32_t uid;
  const char* cmd;
  const char* state;
  const char* detail;
};

class Module {
 public:
  explicit Module(Display& display) : display_(display) {}

  bool begin(const __FlashStringHelper* name) {
    Wire.begin(kSda, kScl);
    if (!display_.begin(SSD1306_SWITCHCAPVCC, kAddr)) {
      available_ = false;
      return false;
    }

    available_ = true;
    clearCanvas();
    display_.setCursor(0, 0);
    display_.println(name);
    display_.println(F("Init..."));
    display_.display();
    return true;
  }

  void showFatal(const char* msg) {
    if (!available_) return;
    clearCanvas();
    display_.setCursor(0, 0);
    display_.println(F("FATAL"));
    display_.println(msg);
    display_.display();
  }

  void showReady(const char* title, const char* subtitle) {
    if (!available_) return;
    clearCanvas();
    titleLine(title);
    display_.setCursor(0, 24);
    display_.println(subtitle);
    display_.display();
  }

  void showReceiverPacket(const ReceiverPacketScreen& screen) {
    if (!available_) return;
    clearCanvas();
    infoLine(8, "RSSI: ", screen.rssi, " dBm");
    infoLine(24, "SNR:  ", screen.snr, 1, " dB");
    divider();
    packetLine(32, screen.uid, screen.cmd, screen.result);
    display_.display();
  }

  void showBridgeIdle(const BridgeIdleScreen& screen) {
    if (!available_) return;
    clearCanvas();

    display_.setCursor(0, 8);
    display_.print(F("[BRIDGE] "));

    char uptime[16];
    snprintf(
        uptime,
        sizeof(uptime),
        "%02lu:%02lu:%02lu",
        screen.uptimeSeconds / 3600,
        (screen.uptimeSeconds % 3600) / 60,
        screen.uptimeSeconds % 60);
    display_.println(uptime);

    display_.setCursor(0, 24);
    display_.print(F("LoRa: OK  RSSI:"));
    if (screen.hasRssi) {
      display_.println(screen.rssi);
    } else {
      display_.println(F("--"));
    }

    display_.setCursor(0, 36);
    display_.print(F("UART:  "));
    display_.println(screen.uartConnected ? F("CONNECTED") : F("NO REPLY"));

    display_.setCursor(0, 52);
    display_.print(F("Last: #"));
    display_.print(screen.lastUid);
    display_.print(F(" "));
    display_.print(screen.lastCmd ? screen.lastCmd : "-");
    display_.display();
  }

  void showBridgeProcessing(const BridgeProcessingScreen& screen) {
    if (!available_) return;
    clearCanvas();

    display_.setCursor(0, 8);
    display_.print(F("[BRIDGE] #"));
    display_.print(screen.uid);
    if (screen.cmd && screen.cmd[0] != '\0') {
      display_.print(F(" "));
      display_.print(screen.cmd);
    }

    display_.setCursor(0, 24);
    display_.print(F(">> TX UART: "));
    display_.print(screen.uartTx ? screen.uartTx : "-");

    display_.setCursor(0, 36);
    display_.print(F(">> RX ACK:  "));
    display_.print(screen.ackRx ? screen.ackRx : "-");

    display_.setCursor(0, 52);
    display_.print(F("RSSI: "));
    if (screen.hasRssi) {
      display_.print(screen.rssi);
      display_.print(F(" dBm"));
    } else {
      display_.print(F("--"));
    }

    display_.display();
  }

  void showSenderStatus(const SenderStatusScreen& screen) {
    if (!available_) return;
    clearCanvas();

    display_.setCursor(0, 8);
    display_.print(F("[SENDER] #"));
    display_.print(screen.uid);

    display_.setCursor(0, 24);
    display_.print(F("CMD: "));
    display_.print(screen.cmd ? screen.cmd : "-");

    display_.setCursor(0, 36);
    display_.print(F("STATE: "));
    display_.print(screen.state ? screen.state : "-");

    display_.setCursor(0, 52);
    display_.print(screen.detail ? screen.detail : "-");
    display_.display();
  }

 private:
  void clearCanvas() {
    display_.clearDisplay();
    display_.setTextSize(1);
    display_.setTextColor(SSD1306_WHITE);
    display_.setTextWrap(false);
  }

  void titleLine(const char* title) {
    display_.setCursor(0, 8);
    display_.println(title);
  }

  void divider() {
    display_.drawFastHLine(0, 28, kWidth, SSD1306_WHITE);
  }

  void packetLine(int y, uint32_t uid, const char* cmd, const char* result) {
    display_.setCursor(0, y);
    display_.setTextWrap(true);
    display_.print(F("#"));
    display_.print(uid);
    display_.print(F(":"));
    display_.print(cmd ? cmd : "-");
    display_.print(F(" -> "));
    display_.print(result ? result : "-");
  }

  void infoLine(int y, const char* label, int value, const char* unit) {
    display_.setCursor(0, y);
    display_.print(label);
    display_.print(value);
    display_.print(unit);
  }

  void infoLine(int y, const char* label, float value, int decimals, const char* unit) {
    display_.setCursor(0, y);
    display_.print(label);
    display_.print(value, decimals);
    display_.print(unit);
  }

  Display& display_;
  bool available_ = false;
};

}  // namespace oled
