# CyberGua Development Manual

版本：v0.1  
状态：需求冻结草案  
目标硬件：LILYGO T-Display-S3  
主控：ESP32-S3  
项目定位：赛博道教法器终端

## 1. 文档目的

本文档用于指导 CyberGua 的软件工程开发。主要读者是 AI 编程助手和项目开发者，同时兼顾产品展示与后续维护。

本文档不是普通 README，而是工程手册。它定义：

- 产品定位
- 硬件范围
- 技术栈
- 软件架构
- 模块划分
- 接口边界
- UI 设计
- 起卦算法
- 时间系统
- 数据表
- 字体策略
- 动画规范
- 测试方案
- 版本路线

## 2. 产品定义

CyberGua 是一款基于 ESP32-S3 与 LILYGO T-Display-S3 的日常起卦设备。

它不是简单随机卦象演示，而是一个可长期使用的独立硬件终端，核心特征为：

- 赛博道教法器感
- 黑底金红高对比视觉
- 干支矩阵背景
- 中心涟漪展开动画
- 小屏横向三栏卦象展示
- 支持时间起卦、铜钱起卦、蓍草法模拟
- 内置完整 64 卦卦名、卦辞、爻辞
- 支持历史记录和后续时间校准能力

## 3. 产品气质

正式描述：

> CyberGua 是一台赛博道教法器终端。它将传统干支、八卦、六爻和梅花易数符号系统电子化，以黑底、金红、符箓矩阵和小屏终端界面形成仪式感。

关键词：

- 道教法器感
- 符箓感
- 干支阵列
- 玄学终端
- 黑底
- 金色
- 赤红
- 青色高亮
- 中心涟漪
- 日常起卦

不采用：

- 普通 App 风
- 过度扁平化
- 廉价 RGB
- 卡片式移动应用布局

## 4. 硬件范围

### 4.1 当前硬件

| 项目 | 规格 |
|---|---|
| 主控 | ESP32-S3 |
| 开发板 | LILYGO T-Display-S3 |
| 屏幕 | 板载横屏，约 320 × 170 |
| 输入 | 两个可用板载按钮 |
| 复位键 | 仅用于硬件重启 |
| 供电 | 当前 USB-C，后续电池 |
| 外壳 | 已有外壳 |
| 蜂鸣器 | 后续必加，第一阶段预留接口 |
| 震动马达 | 不需要 |
| RGB | 不需要 |

### 4.2 适配范围

第一阶段只适配 LILYGO T-Display-S3，不做其他屏幕板兼容。

原因：

- 当前目标明确
- 小屏 UI 需要深度打磨
- 多硬件兼容会拖慢第一版落地
- 屏幕尺寸和按键数量会直接影响页面布局

## 5. 技术栈

| 层级 | 选择 |
|---|---|
| IDE | VS Code |
| 构建 | PlatformIO |
| 框架 | Arduino |
| 底层 API | 必要时调用 ESP-IDF |
| 显示库 | TFT_eSPI |
| UI | 直接绘制 |
| GUI 框架 | 不使用 LVGL |
| 防闪烁 | TFT_eSPI Sprite 双缓冲 |
| 存储 | Preferences / NVS |
| 时间 | 真实时间输入 + NVS 时间基准 + 编译时间兜底 |
| 联网 | Wi-Fi 凭据串口配置 + NTP 校时 |
| 字体 | 裁剪中文字库，优先清晰 |

## 6. 软件架构

### 6.1 架构原则

CyberGua 采用分层架构：

```text
Application Layer
    ↓
Page State / Input / Event Dispatch
    ↓
UI Rendering Layer
    ↓
Algorithm / Time / Storage Services
    ↓
Hardware Abstraction
```

核心要求：

- App 层管理流程
- UI 层只负责绘制
- 算法层只负责计算
- Time 层统一管理时间
- Storage 层统一管理 NVS
- Buzzer 层预留，不影响主流程

### 6.2 推荐目录

```text
CyberGua/
├─ platformio.ini
├─ AGENTS.md
├─ README.md
├─ docs/
│  ├─ DEVELOPMENT_MANUAL.md
│  ├─ CODING_RULES.md
│  ├─ UI_SPEC.md
│  ├─ ANIMATION_SPEC.md
│  ├─ ALGORITHM_SPEC.md
│  ├─ THIRD_PARTY_NOTICES.md
│  ├─ ROADMAP.md
│  └─ TEST_PLAN.md
├─ include/
│  ├─ config.h
│  ├─ pins.h
│  ├─ types.h
│  └─ tft_setup.h
├─ src/
│  ├─ main.cpp
│  ├─ app.cpp
│  ├─ app.h
│  ├─ input.cpp
│  ├─ input.h
│  ├─ display.cpp
│  ├─ display.h
│  ├─ ui_theme.cpp
│  ├─ ui_theme.h
│  ├─ ui_pages.cpp
│  ├─ ui_pages.h
│  ├─ gua_engine.cpp
│  ├─ gua_engine.h
│  ├─ gua_tables.cpp
│  ├─ gua_tables.h
│  ├─ ganzhi_clock.cpp
│  ├─ ganzhi_clock.h
│  ├─ time_service.cpp
│  ├─ time_service.h
│  ├─ storage.cpp
│  ├─ storage.h
│  ├─ buzzer.cpp
│  ├─ buzzer.h
│  └─ fonts/
└─ tools/
   └─ font_gen/
```

## 7. 核心模块

### 7.1 App 模块

职责：

- 系统初始化
- 页面状态机
- 输入事件调度
- 连接算法、UI、时间、存储模块
- 触发起卦
- 保存历史记录

建议接口：

```cpp
class CyberGuaApp {
public:
    void begin();
    void update();
private:
    void handleInput();
    void switchPage(PageId next);
    void castGua();
};
```

### 7.2 Input 模块

职责：

- 读取两个可用按钮
- 消抖
- 判断短按/长按
- 输出统一输入事件

输入事件：

```cpp
enum class InputEvent {
    None,
    ButtonTopShort,
    ButtonTopLong,
    ButtonBottomShort,
    ButtonBottomLong
};
```

建议映射：

| 操作 | 功能 |
|---|---|
| 右侧上键短按 | 切换入口 / 返回上一层 |
| 右侧下键短按 | 起卦 / 进入 / 下一详情 |
| 右侧上键长按 | 进入或退出设置页 |
| 右侧下键长按 | 重新起卦 |
| 复位键 | 仅硬件重启 |

### 7.3 Display 模块

职责：

- 初始化 TFT_eSPI
- 管理 Sprite
- 屏幕尺寸
- 固定亮度
- 后续亮度调节预留

第一版亮度固定。后续加入：

- 亮度设置
- 夜间模式
- 电池模式降亮度
- 无操作降亮度

### 7.4 UI 模块

职责：

- 绘制所有页面
- 绘制动画
- 管理颜色主题
- 管理字体
- 绘制干支矩阵背景
- 绘制中心标题框
- 绘制主卦/互卦/变卦三栏页

UI 不允许计算卦象。

动画细则见 `docs/ANIMATION_SPEC.md`。开场、页面切换、时间起卦打字机和三卦依次出现必须按动画 token 实现，不允许在页面代码里散落魔法数字。六爻逐条生成作为后续预留，不叠加到当前起卦页。

### 7.5 Gua Engine 模块

职责：

- 梅花易数时间起卦
- 三枚铜钱法
- 蓍草法模拟
- 主卦计算
- 互卦计算
- 变卦计算
- 动爻/变爻计算
- 卦辞/爻辞索引

### 7.6 Ganzhi Clock 模块

职责：

- 年干支
- 月干支
- 日干支
- 时干支
- 基本准确的干支时间
- 真太阳时接口预留
- 节气换月接口预留

### 7.7 Time Service 模块

职责：

- 获取当前时间
- 编译时间兜底
- 手动设定时间
- NVS 保存时间基准
- 后续 NTP 校时
- 时间状态标记

时间源优先级：

1. 手动设置的有效时间
2. NVS 保存的时间基准 + 本次运行毫秒偏移
3. 编译时间兜底

重要限制：

如果设备完全断电，且没有联网和 RTC，ESP32 无法知道断电期间经过了多久。因此 v1.0 前必须考虑 NTP 或 RTC。

当前阶段手动设时入口为串口命令：

```text
T=<unix_epoch>
TIME yyyy-mm-dd hh:mm:ss
WIFI=<ssid>,<password>
TZ=<hour>
NTP
```

例如：

```text
T=1783181400
TIME 2026-07-04 21:30:00
WIFI=your_ssid,your_password
TZ=8
NTP
```

命令成功后必须写入 NVS，并成为后续时间起卦使用的时间源。`T=` 使用 Unix epoch 转换为设备内部 `DateTime`。后续可在设置页复用同一 `TimeService::setManualTime()` 接口实现两键编辑。

`WIFI=` 保存凭据，不在日志输出密码。`TZ=` 保存整小时 UTC 偏移，默认 `UTC+8`。`NTP` 使用已保存 Wi-Fi 凭据联网校时，成功后写入 `TimeService::setNtpTime()` 和 NVS，时间状态为 `ValidNtp`；断网或失败时保留原有时间源。

### 7.8 Storage 模块

职责：

- 保存最近 10 次历史记录
- 保存起卦模式
- 保存时间基准
- 保存用户设置
- 后续保存亮度、电池策略等

历史记录字段：

```cpp
struct GuaHistoryItem {
    DateTime dateTime;
    CastMode mode;
    GanzhiDateTime ganzhi;
    uint8_t mainHexagramIndex;
    uint8_t huHexagramIndex;
    uint8_t changedHexagramIndex;
    uint8_t movingYao;
    bool hasChangingYao;
    TimeStatus timeStatus;
};
```

### 7.9 Buzzer 模块

职责：

- 后续蜂鸣器接口预留
- 第一版可空实现

不确定项：

- 有源蜂鸣器
- 无源蜂鸣器

统一接口：

```cpp
class BuzzerDriver {
public:
    void begin();
    void beep(uint16_t durationMs);
    void tone(uint16_t freqHz, uint16_t durationMs);
    void ritualStart();
    void ritualDone();
};
```

第一版实现：

```cpp
class NullBuzzerDriver;
```

## 8. 页面规划

页面列表：

| PageId | 页面 |
|---|---|
| Boot | 开机启动页 |
| HuangliTitle | 黄历标题页 |
| BaguaNatureTitle | 八卦自然标题页 |
| LiuYaoTitle | 六爻标题页 |
| Casting | 起卦动画页 |
| Summary | 起卦摘要页，当前作为备用页 |
| TripleGua | 主卦/互卦/变卦三栏页 |
| Detail | 卦辞/爻辞详情页 |
| History | 历史记录页 |
| Settings | 设置页 |

## 9. 第一版功能范围

第一版必须实现：

- 开机启动动画
- 开机启动页面
- 干支矩阵背景
- 黄历标题页
- 八卦自然标题页
- 六爻标题页
- 页面切换
- 按键起卦
- 起卦动画
- 起卦完成后直接进入主卦/互卦/变卦三栏页
- 起卦摘要页保留为备用/调试页，不作为默认落点
- 主卦/互卦/变卦三栏页
- 详情页
- 当前干支时间显示
- 卦名显示
- 是否有变爻显示
- 卦辞/爻辞
- 最近 10 次历史记录

## 10. 起卦模式

支持三种模式：

| 模式 | 名称 | 说明 |
|---|---|---|
| MeiHuaTime | 梅花易数时间起卦 | 默认模式 |
| CoinLiuYao | 三枚铜钱六爻 | 随机/按键扰动 |
| DigitalRitual | 18 步数字六爻 | 每次确认键即时取 2 或 3 |
| YarrowSim | 蓍草法模拟 | 后续完善 |

第一版默认使用梅花易数时间起卦。

标题入口与起卦模式映射：

| 标题入口 | 起卦模式 |
|---|---|
| 黄历 | MeiHuaTime |
| 八卦自然 | YarrowSim |
| 六爻 | DigitalRitual |

## 11. 卦辞爻辞范围

第一版内置：

- 完整 64 卦卦名
- 完整 64 卦卦辞
- 完整 384 条爻辞

第一版不加入：

- 白话解释
- AI 解卦正文
- 长篇现代分析

后续预留 AI 解卦接口，但第一版不做联网调用。

## 12. 字体策略

优先级：

1. 中文清晰
2. 楷体风格
3. 装饰感

建议：

- 标题：楷体风格
- 小字：清晰字体
- 干支矩阵：小号点阵或压缩字体
- 卦名：中号清晰楷体或仿宋风格
- 卦辞爻辞：优先可读，不强求装饰

采用裁剪字库，但不能裁得过死。第一版至少覆盖：

- 天干地支
- 八卦名称
- 八卦自然象
- 六十四卦名
- 64 卦卦辞
- 384 条爻辞
- 页面标题
- 设置文字
- 历史记录文字
- 起卦模式文字

## 13. 测试原则

测试分为：

- 编译测试
- 屏幕测试
- 按键测试
- 起卦算法测试
- 干支时间测试
- UI 页面测试
- 存储测试
- 长时间运行测试

每个版本必须有验收标准，详见 `docs/TEST_PLAN.md`。

动画验收必须同时参考 `docs/ANIMATION_SPEC.md`。

## 14. 后续扩展

必须预留：

- NTP 校时
- 真太阳时
- 节气换月
- RTC 模块
- 蜂鸣器
- 电池电量
- AI 解卦接口
- 历史记录详情
- 设置页
- 亮度调节
