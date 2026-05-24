# Lora RA-02 Sender / Receiver

ESP32-C3 (DevKitM-1) LoRa sender and receiver using the RA-02 (SX1278) module at 433 MHz.

## Project structure

```
src/sender/main.cpp     -- transmits a packet every 5 seconds
src/receiver/main.cpp   -- listens for packets, shows RSSI/SNR on OLED
```

## Wiring

### Sender: RA-02 to ESP32-C3

| RA-02 | GPIO  |
|-------|-------|
| NSS   | GPIO10|
| RST   | GPIO4 |
| DIO0  | GPIO2 |
| SCK   | GPIO6 |
| MOSI  | GPIO7 |
| MISO  | GPIO5 |
| VCC   | 3.3V  |
| GND   | GND   |

### Receiver: RA-02 + OLED to ESP32-C3

| RA-02 | GPIO  | OLED  | GPIO |
|-------|-------|-------|------|
| NSS   | GPIO10|       |      |
| RST   | GPIO4 |       |      |
| DIO0  | GPIO2 |       |      |
| SCK   | GPIO6 |       |      |
| MOSI  | GPIO7 |       |      |
| MISO  | GPIO5 |       |      |
|       |       | SDA   | GPIO1|
|       |       | SCL   | GPIO3|
| VCC   | 3.3V  | VCC   | 3.3V |
| GND   | GND   | GND   | GND  |

## Build & flash

```bash
# build both
pio run -e sender
pio run -e receiver

# flash
pio run -e sender -t upload --upload-port /dev/ttyACM0
pio run -e receiver -t upload --upload-port /dev/ttyACM1

# monitor (USB CDC, 115200 baud)
pio device monitor --port /dev/ttyACM0 --baud 115200
```

## Dependencies

- [sandeepmistry/LoRa](https://github.com/sandeepmistry/arduino-LoRa) v0.8.0
- Adafruit SSD1306, Adafruit GFX (receiver only)
