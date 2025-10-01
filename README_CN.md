# 使用 T-Impulse 智能手环实现的APRS LoRa 追踪器 [English Version](README.md)
## t-impulse-lora-aprs-firmware
兼容 github 上多个方案的 t-impulse lora aprs手环项目

## 这是什么？

这是为 Lilygo 公司的 **T-Impulse 智能手环**设计的**APRS LoRa 追踪器**软件。基于[SQ2CPA](https://github.com/SQ2CPA/t-impulse-aprs-firmware)的代码，增强了智能信标、节能深度睡眠模式和 APRS 统计数据持久化功能，提供更高效可靠的追踪体验。

## 支持的设备

- T-Impulse LoRa 智能手环 `S78G` `433 MHz` 振动版（K156）

非振动版可能只是没有振动功能。

目前，这是唯一同时支持 LoRa 模块和 GPS 模块的手环。但遗憾的是它没有 WiFi 或蓝牙功能。市场上还有其他手环和手表，但它们不同时具备 LoRa 和 GPS 模块。

## 安装

#### **请使用随附的 USB 电缆！您应该尽可能将其牢固地连接到手环上，以确保良好的连接。不要过多地左右移动它，否则会损坏 USB 连接器！**

1. 从本仓库的 releases 标签下载包含安装程序的最新存档（您可以在[这里](https://github.com/wangkf/t-impulse-lora-aprs-firmware/releases "这里")找到它）

2. 将手环插入 USB

3. 按住**BOOT**按钮，然后按一次**RESET**按钮，然后释放**BOOT**按钮

4. 运行`install.bat`来刷写固件

5. 打开配置器（您可以在[这里](configurator/ "这里")找到它）来配置您的手环

如果您的 PC 无法识别开发板，应该使用 Zadig 更改驱动程序：<https://github.com/Xinyuan-LilyGO/T-Impulse?tab=readme-ov-file#4-my-computer-cannot-recognize-the-port-of-the-board->

## 安装后如何使用手环

首次安装后，您将看到"PLEASE CONFIGURE"（请配置）屏幕。您必须使用配置器，可在[这里](configurator/ "这里")找到。

目前，您有 6 个主屏幕：

- APRS 信息与电池信息
- 配置
- 时间
- GPS 位置
- APRS 统计
- 接收的数据包

您可以通过短暂触摸按钮来切换屏幕。

如果您触摸按钮超过 3 秒，手环将进入深度睡眠模式。要开机，您需要按背面的**RESET**按钮。

您还可以通过触摸按钮约 1 秒来仅关闭屏幕。

## 功能特性

### 时区配置

追踪器现在支持配置UTC时区偏移。您可以通过配置器在-12到+12小时之间设置您的本地时区偏移量。这使设备能够在时间屏幕上显示准确的本地时间。

### 可配置的LoRa参数

LoRa通信参数现在可通过Web配置器完全配置，包括：
- 频率（MHz）
- 扩频因子（SF7至SF12）
- 带宽（7.8kHz至500kHz）
- 编码率（4/5至4/8）
- 发射功率（5dBm至22dBm）

这种灵活性使设备能够适应不同地区的需求，并根据特定用例优化通信性能。

### 智能信标

追踪器实现了智能信标算法，根据您的移动速度动态调整传输间隔：
- **静止（速度 < 1 节）：** 配置间隔的 3 倍（最大 900 秒）
- **慢速移动（速度 < 5 节）：** 配置间隔的 2 倍（最大 600 秒）
- **中等速度（速度 < 15 节）：** 配置间隔
- **高速（速度 < 30 节）：** 配置间隔的 0.75 倍（最小 30 秒）
- **超高速（速度 ≥ 30 节）：** 配置间隔的 0.5 倍（最小 30 秒）

这种优化确保您在快速移动时（例如在车辆中）获得更频繁的更新，而在静止或缓慢移动时节省电池电量。

### 电池监控

追踪器现在包含高级电池监控功能：
- APRS 屏幕上的实时电压显示
- 电池百分比计算
- 低电量警告与视觉指示
- 电池状态分类（高、中、低、危急）

### 节能（深度睡眠）

追踪器具有智能睡眠模式系统，可根据电池电量进行调整：
- **电池电量 ≥ 4.0V：** 默认睡眠模式
- **电池电量 < 4.0V：** 轻度睡眠模式（更快唤醒）
- **电池电量 < 3.7V：** 中度睡眠模式
- **电池电量 < 3.3V：** 深度睡眠模式（最大节能）

进入睡眠模式时，追踪器会在关闭前在屏幕上显示当前睡眠模式和电池电压。设备可以通过按 RESET 按钮唤醒。

### APRS 统计数据持久化

追踪器现在将 APRS 统计数据存储在 EEPROM 中，即使设备断电或重置也能保留数据。持久化数据包括：
- 发送的数据包数量
- 接收的数据包数量
- 最后接收的信号强度（RSSI）
- 最后接收的信噪比（SNR）
- 最后接收的数据包内容
- 最后接收的数据包的时间戳

统计数据在以下情况下会自动保存：
- 发送数据包时
- 接收数据包时
- 设备进入睡眠模式时

## 此项目中使用的资源

- <https://github.com/richonguzman/LoRa_APRS_Tracker>
- <https://github.com/Xinyuan-LilyGO/T-Impulse>
- <https://github.com/mikalhart/TinyGPS>
- <https://github.com/olikraus/u8g2>
- <https://github.com/sandeepmistry/arduino-LoRa>
- <https://github.com/SQ2CPA/t-impulse-aprs-firmware>

### 希望您喜欢这个项目，73！BI9ABS QTH OM44kf

## 开源许可证

本项目采用**GNU通用公共许可证第3版**（GNU GPL v3）进行许可。您可以在本仓库中包含的[LICENSE](LICENSE)文件中找到完整的许可证文本。

GPL v3是一种自由、copyleft（著佐权）的许可证，它确保用户有权分享和修改程序的所有版本，保证该软件对所有用户来说始终是自由软件。