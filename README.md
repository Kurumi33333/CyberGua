# CyberGua

运行在 LILYGO T-Display-S3 上的双键卦象终端。固件负责起卦、三卦对照、详情渲染和历史保存。

![CyberGua 固件三卦页与按键操作示意](docs/readme/triple-hexagram.svg)

*根据[固件三卦页](src/ui_pages.cpp)绘制的界面示意，非实机照片。*

## 编译与烧录

安装 PlatformIO Core。目标板为 **LILYGO T-Display-S3（ESP32-S3）**，使用 Arduino 框架和横屏 320 × 170 TFT。在仓库根目录执行：

```bash
pio run -e cybergua
pio run -e cybergua -t upload
pio device monitor --baud 115200
```

第一条命令可在没有设备时执行。烧录时用 USB 数据线连接设备；如连接了多个串口，可先用 `pio device list` 查找设备，再在上传命令末尾添加 `--upload-port <串口>`。[板型、依赖和串口配置](platformio.ini)

## 操作

| 按键 | 短按 | 长按 |
| --- | --- | --- |
| SIDE | 在标题页切换入口，在结果页返回 | 打开或退出设置 |
| BOOT | 在标题页起卦，在结果页查看详情或翻页 | 非设置页重新起卦 |

## 固件模块

- [卦象引擎](src/gua_engine.cpp)：计算主卦、互卦、变卦及动爻。
- [页面状态机](src/app.cpp)：处理长短按和结果页导航；[显示驱动](src/display.cpp)通过 16 位 Sprite 缓冲更新 TFT。
- [历史存储](src/storage.cpp)：使用 ESP32 NVS 环形保存最多 10 条摘要，重启后仍可读取。

卦辞与爻辞改编自 ChenyuHeee/tao，来源和 MIT 许可见[第三方声明](docs/THIRD_PARTY_NOTICES.md)。
