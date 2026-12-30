# ESP32-C3 纯蓝牙广播

上电后持续发送 BeeLinker iBeacon，板载指示灯每两秒亮 100 毫秒。没有定时休眠、开关控制、NFC、Wi-Fi、网页或 OTA 功能。广播可响应主动扫描，不接受 BLE 连接。标称广播间隔 200 ms。

- 广播地址：90:7B:C6:28:1A:41
- UUID：fda50693-a4e2-4fb1-afcf-c6eb07647825
- Major / Minor：10051 / 20345
- iBeacon 校准字段：-75
- 实际广播发射功率：+9 dBm（与校准字段不同）
- 扫描响应：BeeLinker、服务 FFF0、服务数据 2578:27434F79DB01

本目录是独立工程。使用 ESP-IDF 6.1。如果 Windows 工具链无法处理中文路径，把 CMakeLists.txt、sdkconfig.defaults 和 main 复制到工作区 .codex 下的纯英文路径，然后运行 idf.py build。

重新烧录时，在本目录的“固件”子目录中运行以下命令，将 COM8 换成实际端口：

```powershell
python -m esptool --chip esp32c3 --port COM8 --baud 460800 --after hard-reset write-flash '@flash_args'
```

需要同时写入引导程序、分区表和应用。确认目标为 ESP32-C3、4 MB Flash。此版本采用单应用分区，请通过 USB 更新。

## 真机验证

2026-11-06：烧录到 COM8（ESP32-C3），引导程序、分区表和应用均通过写入校验。板上复位后，电脑蓝牙主动扫描确认收到上述广播地址、iBeacon 数据、名称、服务 UUID 和服务数据。

## 2026-11-19 更新与实机检查

当前 COM10 的 ESP32-C3已烧录本目录重新编译的固件，启动程序、分区表和应用写入校验均通过。启动时释放 GPIO8 的保持状态，LED 设置为亮100ms、灭1900ms。诊断版运行时回读显示两个相位间隔100ms和1900ms，用户确认蓝灯闪烁。

已完成空口验证并修正实际发射功率：原先强制设置为 +20 dBm，改为 +9 dBm。对照测试中，可连接广播在 +20 dBm 时未被电脑收到，+9 dBm 时捕获17次；复测 +20 dBm 再次未收到。恢复原有不可连接、可扫描广播类型后，+9 dBm 的正式版捕获15次，MAC、名称、完整 iBeacon 数据、FFF0服务与2578服务数据均匹配。手机扫描也确认可见。此结果不等于已确定高功率下异常的硬件原因。

最终仍仅保留蓝牙和LED闪烁；UUID、Major、Minor、包内 -75 校准值、扫描响应与200ms广播间隔保持原值。正式固件已移除临时诊断日志。



## 许可证

MITNC-1.0，详见 [LICENSE](LICENSE)。

广播中的固定 MAC、UUID 和设备数据沿用原工程配置，部署前请按需修改。
