# CyberGua Coding Rules

本文件定义 CyberGua 项目的硬性开发规则、禁止事项和模块边界。AI 编程助手或人工开发者修改代码前必须阅读。

## 1. 总原则

CyberGua 是嵌入式产品，不是一次性脚本。代码必须长期可维护、可扩展、可测试。

优先级：

1. 算法正确
2. 模块边界清晰
3. 页面流程稳定
4. UI 可读
5. 动画效果
6. 代码简短

不要为了短期看起来“能跑”而破坏架构。

## 2. 禁止事项

### 2.1 禁止把所有逻辑塞进 main.cpp

`main.cpp` 只允许负责：

- 初始化 App
- 调用主循环
- 必要的全局入口

不允许在 `main.cpp` 中直接写：

- 起卦算法
- 页面绘制细节
- 数据表
- 时间换算
- 字体管理
- 历史记录逻辑

### 2.2 禁止 UI 层直接计算卦象

UI 层只能接收已计算好的结果，例如：

- `GuaResult`
- `GanzhiDateTime`
- `PageState`

UI 层不允许直接计算：

- 上卦
- 下卦
- 动爻
- 互卦
- 变卦
- 干支
- 卦辞索引

### 2.3 禁止算法层操作屏幕

算法层不得包含：

- `TFT_eSPI`
- `Sprite`
- `drawString`
- 颜色常量
- 坐标
- 字体对象

算法层只返回结构化结果。

### 2.4 禁止硬编码页面流程

不允许用大量 `if/else` 散落控制页面跳转。必须通过页面状态机统一管理。

推荐：

```cpp
enum class PageId {
    Boot,
    HuangliTitle,
    BaguaNatureTitle,
    LiuYaoTitle,
    Casting,
    Summary,
    TripleGua,
    Detail,
    History,
    Settings
};
```

### 2.5 禁止各模块私自调用随机数

随机源必须统一封装，例如：

```cpp
class RandomSource {
public:
    void mix(uint32_t entropy);
    uint32_t nextU32();
    int range(int minInclusive, int maxExclusive);
};
```

三枚铜钱法、蓍草法模拟都必须通过该模块生成随机值。

### 2.6 禁止未记录的数据表

所有数据表必须明确：

- 数据用途
- 索引规则
- 数据来源或录入规则
- 是否按周易通行卦序
- 是否按 8×8 上下卦矩阵

### 2.7 禁止跳过 Sprite 双缓冲进行大面积动画刷新

页面动画、干支矩阵、起卦动画必须优先使用 Sprite 双缓冲。

允许直接绘制的情况：

- 小区域状态文字刷新
- 调试页面
- 非动画静态页

### 2.8 禁止字体、数据表、页面逻辑混在一起

字体资产、卦象数据、页面绘制必须分离。

错误示例：

- 在 UI 文件中直接写 64 卦卦辞
- 在算法文件中包含中文字库
- 在数据表中调用屏幕绘制

### 2.9 禁止假装时间准确

如果时间源只是编译时间，UI 必须能标记“时间未校准”或“临时时间”。

不允许把编译时间伪装成真实当前时间。

### 2.10 禁止复位键参与应用交互

复位键只用于硬件重启。应用交互只使用两个可用板载按钮。

## 3. 推荐目录结构

```text
CyberGua/
├─ platformio.ini
├─ AGENTS.md
├─ README.md
├─ docs/
│  ├─ DEVELOPMENT_MANUAL.md
│  ├─ CODING_RULES.md
│  ├─ UI_SPEC.md
│  ├─ ALGORITHM_SPEC.md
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

## 4. 模块边界

### 4.1 App 层

负责：

- 初始化模块
- 主循环调度
- 页面状态机
- 输入事件分发
- 页面跳转

不负责：

- 具体绘制
- 起卦计算细节
- 数据表维护

### 4.2 Algorithm 层

负责：

- 梅花易数时间起卦
- 三枚铜钱法
- 蓍草法模拟
- 主卦/互卦/变卦计算
- 动爻/变爻计算
- 卦名、卦辞、爻辞索引

不负责：

- 屏幕显示
- 按键读取
- NVS 存储

### 4.3 UI 层

负责：

- 页面绘制
- 动画
- 颜色
- 字体
- 坐标布局
- Sprite 双缓冲

不负责：

- 算法计算
- 时间换算
- 存储读写

### 4.4 Time 层

负责：

- 当前时间源管理
- 编译时间兜底
- 手动设时
- NVS 时间基准
- 后续 NTP
- 后续真太阳时接口
- 后续节气换月接口

### 4.5 Storage 层

负责：

- 最近 10 次历史记录
- 用户设置
- 时间基准
- 起卦模式
- 亮度设置预留

## 5. 命名规范

### 5.1 文件命名

使用小写加下划线：

```text
gua_engine.cpp
ganzhi_clock.cpp
ui_pages.cpp
```

### 5.2 类型命名

类型使用 PascalCase：

```cpp
GuaResult
YaoType
PageId
TimeSourceStatus
```

### 5.3 函数命名

函数使用 lowerCamelCase：

```cpp
calculateHuGua()
drawTripleGuaPage()
loadHistory()
```

### 5.4 常量命名

常量使用全大写或 `constexpr` 风格：

```cpp
static constexpr int SCREEN_WIDTH = 320;
static constexpr int SCREEN_HEIGHT = 170;
```

## 6. 调试输出规则

调试输出必须可读，建议统一前缀：

```text
[APP]
[INPUT]
[TIME]
[GUA]
[UI]
[STORE]
```

起卦后必须输出：

- 起卦模式
- 当前时间
- 干支时间
- 原始输入值
- 上卦/下卦
- 主卦
- 互卦
- 变卦
- 动爻
- 是否有变爻
