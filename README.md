# CyberGua · 双键掌上卦象终端

一块 LILYGO T-Display-S3、两枚按键、一块 170 × 320 的彩屏。CyberGua 把起卦、看动爻、对照本卦与变卦做成可以拿在手里操作的嵌入式交互，而不是把整页文字缩小塞进屏幕。

![CyberGua 固件三卦页与按键操作示意](docs/readme/triple-hexagram.svg)

*根据 [固件三卦页](src/ui_pages.cpp) 绘制的操作示意，非实机照片。*

## 拿到设备怎么用

从标题页按 **BOOT** 起卦。出现摘要后继续短按，依次查看三卦对照、逐页详情和历史。**SIDE** 在首页切换视图；在详情中可返回上一级。长按 SIDE 打开或退出设置，非设置页长按 BOOT 可重新起卦。

| 屏幕上的变化 | 背后的实现 |
| --- | --- |
| 起卦动画结束后出现六爻与动爻 | [GuaEngine](src/gua_engine.cpp)计算本卦、互卦与变卦，界面读取同一份结构化结果 |
| 两个按键在不同页面各有用处 | [InputDriver](src/input.cpp)处理消抖及长短按，[页面状态机](src/app.cpp)决定翻页、返回还是重新起卦 |
| 翻页后看到完整的新画面 | [显示驱动](src/display.cpp)先绘制到 16 位 Sprite，再一次推送到 TFT |
| 重启后还能翻看近期记录 | [存储服务](src/storage.cpp)以环形槽位把历史摘要保存在设备 NVS 中 |

## 编译与烧录

使用 PlatformIO，目标板为 **LILYGO T-Display-S3（ESP32-S3）**。[构建配置](platformio.ini)包含 Arduino 框架、显示库和串口参数。

```bash
pio run                   # 只编译，无需连接设备
pio run -t upload         # USB 连接目标板后烧录
pio device monitor        # 打开 115200 波特率串口监视器
```

卦辞与爻辞数据改编自 ChenyuHeee/tao，来源及 MIT 许可见[第三方声明](docs/THIRD_PARTY_NOTICES.md)。
