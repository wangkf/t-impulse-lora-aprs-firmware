# T-Impulse LoRa APRS Tracker [中文版本 (Chinese Version)](README_CN.md)
## t-impulse-lora-aprs-firmware
A T-Impulse LoRa APRS wristband project compatible with multiple solutions on GitHub.

## What is this?

This is **APRS LoRa Tracker** software designed for Lilygo's **T-Impulse smart wristband**. Based on code from [SQ2CPA](https://github.com/SQ2CPA/t-impulse-aprs-firmware), it enhances smart beaconing, energy-saving deep sleep mode, and APRS statistics persistence for a more efficient and reliable tracking experience.

## Supported Devices

- T-Impulse LoRa smart wristband `S78G` `433 MHz` vibration version (K156)

Non-vibration versions may simply lack the vibration feature.

Currently, this is the only wristband that supports both LoRa and GPS modules. However, it lacks WiFi or Bluetooth functionality. There are other wristbands and watches on the market, but they don't have both LoRa and GPS modules.

## Installation

#### **PLEASE USE THE PROVIDED USB CABLE! You should connect it to the wristband as firmly as possible to ensure a good connection. Don't move it too much from side to side, as this could damage the USB connector!**

1. Download the latest archive containing the installer from the releases tab of this repository (you can find it [here](https://github.com/wangkf/t-impulse-lora-aprs-firmware/releases "here"))

2. Plug the wristband into USB

3. Hold down the **BOOT** button, then press the **RESET** button once, then release the **BOOT** button

4. Run `install.bat` to flash the firmware

5. Open the configurator (you can find it [here](configurator/ "here")) to configure your wristband

If your PC cannot recognize the development board, you should use Zadig to change the driver: <https://github.com/Xinyuan-LilyGO/T-Impulse?tab=readme-ov-file#4-my-computer-cannot-recognize-the-port-of-the-board->

## How to Use the Wristband After Installation

After the first installation, you will see the "PLEASE CONFIGURE" screen. You must use the configurator, which can be found [here](configurator/ "here").

Currently, you have 6 main screens:

- APRS information with battery information
- Configuration
- Time
- GPS location
- APRS statistics
- Received packets

You can switch between screens by briefly touching the button.

If you touch the button for more than 3 seconds, the wristband will enter deep sleep mode. To turn it on, you need to press the **RESET** button on the back.

You can also turn off just the screen by touching the button for about 1 second.

## Features

### Time Zone Configuration

The tracker now supports configuring UTC time zone offsets. You can set your local time zone offset between -12 and +12 hours through the configurator. This allows the device to display accurate local time on the time screen.

### Configurable LoRa Parameters

LoRa communication parameters are now fully configurable through the web configurator, including:
- Frequency (MHz)
- Spreading Factor (SF7 to SF12)
- Bandwidth (7.8kHz to 500kHz)
- Coding Rate (4/5 to 4/8)
- Transmission Power (5dBm to 22dBm)

This flexibility allows the device to adapt to the needs of different regions and optimize communication performance based on specific use cases.

### Smart Beaconing

The tracker implements a smart beaconing algorithm that dynamically adjusts the transmission interval based on your movement speed:
- **Stationary (speed < 1 knot):** 3 times the configured interval (maximum 900 seconds)
- **Slow movement (speed < 5 knots):** 2 times the configured interval (maximum 600 seconds)
- **Medium speed (speed < 15 knots):** Configured interval
- **High speed (speed < 30 knots):** 0.75 times the configured interval (minimum 30 seconds)
- **Very high speed (speed ≥ 30 knots):** 0.5 times the configured interval (minimum 30 seconds)

This optimization ensures you get more frequent updates when moving quickly (e.g., in a vehicle) while saving battery power when stationary or moving slowly.

### Battery Monitoring

The tracker now includes advanced battery monitoring features:
- Real-time voltage display on the APRS screen
- Battery percentage calculation
- Low battery warnings with visual indicators
- Battery status classification (high, medium, low, critical)

### Energy Saving (Deep Sleep)

The tracker features an intelligent sleep mode system that adjusts based on battery level:
- **Battery level ≥ 4.0V:** Default sleep mode
- **Battery level < 4.0V:** Light sleep mode (faster wake-up)
- **Battery level < 3.7V:** Medium sleep mode
- **Battery level < 3.3V:** Deep sleep mode (maximum energy saving)

When entering sleep mode, the tracker displays the current sleep mode and battery voltage on the screen before turning off. The device can be woken up by pressing the RESET button.

### APRS Statistics Persistence

The tracker now stores APRS statistics in EEPROM, preserving data even when the device is powered off or reset. Persisted data includes:
- Number of packets sent
- Number of packets received
- Last received signal strength (RSSI)
- Last received signal-to-noise ratio (SNR)
- Last received packet content
- Timestamp of the last received packet

Statistics are automatically saved when:
- Sending a packet
- Receiving a packet
- The device enters sleep mode

## Resources Used in This Project

- <https://github.com/richonguzman/LoRa_APRS_Tracker>
- <https://github.com/Xinyuan-LilyGO/T-Impulse>
- <https://github.com/mikalhart/TinyGPS>
- <https://github.com/olikraus/u8g2>
- <https://github.com/sandeepmistry/arduino-LoRa>
- <https://github.com/SQ2CPA/t-impulse-aprs-firmware>

### Hope you like this project, 73! BI9ABS QTH OM44kf

## Open Source License

This project is licensed under the **GNU General Public License v3.0** (GPL v3). You can find the full license text in the [LICENSE](LICENSE) file included with this repository.

The GPL v3 is a free, copyleft license that guarantees users the freedom to share and change all versions of the program, ensuring it remains free software for all its users.