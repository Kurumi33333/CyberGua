# CyberGua

基于 LILYGO T-Display-S3 的嵌入式卦象终端，使用两枚按键完成起卦、三卦对照、详情和历史浏览。

## 功能

- 提供不同起卦方式，计算主卦、互卦、变卦及动爻。
- 在 320 × 170 TFT 屏幕显示并列卦象和逐页详情；使用 16 位 Sprite 缓冲绘制。
- 区分按键长按与短按，以页面状态机管理操作；使用 ESP32 NVS 保存近期结果。

## 界面预览

![CyberGua 固件三卦页与按键操作示意](docs/readme/triple-hexagram.svg)

根据[固件三卦页](src/ui_pages.cpp)绘制，非实机照片。

## 技术栈

ESP32-S3、C++、Arduino、PlatformIO、TFT_eSPI、U8g2、NVS。

## 快速开始

安装 PlatformIO Core，使用 LILYGO T-Display-S3 目标板。编译不需要连接硬件；烧录及串口监视需 USB 数据线。

```bash
pio run
pio run -t upload
pio device monitor
```

[构建配置](platformio.ini)指定板型和依赖，串口速率为 115200 波特。

| 按键 | 短按 | 长按 |
| --- | --- | --- |
| SIDE | 在标题页切换入口，在结果页返回 | 打开或退出设置 |
| BOOT | 在标题页起卦，在结果页进入详情或继续翻页 | 非设置页重新起卦 |

## 项目结构

- [卦象计算](src/gua_engine.cpp) · [页面状态机](src/app.cpp) · [历史存储](src/storage.cpp)
- 卦辞和爻辞改编自 ChenyuHeee/tao；来源与 MIT 许可见[第三方声明](docs/THIRD_PARTY_NOTICES.md)。
