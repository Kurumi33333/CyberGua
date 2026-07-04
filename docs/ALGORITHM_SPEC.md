# CyberGua Algorithm Specification

本文档定义 CyberGua 的起卦算法、干支时间、主卦/互卦/变卦计算、数据结构和后续扩展接口。

## 1. 算法目标

CyberGua 第一版必须保证算法结构正确，而不是只做视觉随机效果。

默认模式为：

```text
梅花易数时间起卦
```

同时预留：

```text
三枚铜钱六爻
蓍草法模拟
```

所有起卦模式必须输出统一结构 `GuaResult`，供 UI 层统一展示。

## 2. 基础概念

### 2.1 八卦

八卦包括：

| 编号 | 卦 | 自然象 |
|---|---|---|
| 1 | 乾 | 天 |
| 2 | 兑 | 泽 |
| 3 | 离 | 火 |
| 4 | 震 | 雷 |
| 5 | 巽 | 风 |
| 6 | 坎 | 水 |
| 7 | 艮 | 山 |
| 8 | 坤 | 地 |

说明：梅花易数时间起卦中常用先天八卦数：

```text
乾一
兑二
离三
震四
巽五
坎六
艮七
坤八
```

代码必须明确“显示编号”和“计算编号”的关系，避免混用。

### 2.2 六爻方向

六爻从下往上：

| 位置 | 名称 |
|---|---|
| 1 | 初爻 |
| 2 | 二爻 |
| 3 | 三爻 |
| 4 | 四爻 |
| 5 | 五爻 |
| 6 | 上爻 |

数组建议：

```cpp
yaos[0] = 初爻
yaos[5] = 上爻
```

UI 绘制时需要反向从上到下绘制。

## 3. 统一数据结构

### 3.1 起卦模式

```cpp
enum class CastMode : uint8_t {
    MeiHuaTime,
    CoinLiuYao,
    YarrowSim
};
```

### 3.2 爻类型

```cpp
enum class YaoType : uint8_t {
    ShaoYin,   // 少阴：阴爻，不变
    ShaoYang,  // 少阳：阳爻，不变
    LaoYin,    // 老阴：阴爻，变阳
    LaoYang    // 老阳：阳爻，变阴
};
```

辅助判断：

```cpp
bool isYang(YaoType yao);
bool isChanging(YaoType yao);
YaoType changedYao(YaoType yao);
```

### 3.3 八卦

```cpp
struct Trigram {
    uint8_t meiHuaNumber;      // 1~8
    const char* name;          // 乾、兑、离、震、巽、坎、艮、坤
    const char* nature;        // 天、泽、火、雷、风、水、山、地
    uint8_t lineBits;          // 三爻 bit 表示
};
```

### 3.4 六十四卦

```cpp
struct HexagramInfo {
    uint8_t kingWenIndex;      // 周易通行序，1~64
    uint8_t upperTrigram;      // 上卦
    uint8_t lowerTrigram;      // 下卦
    const char* name;          // 卦名
    const char* judgment;      // 卦辞
    const char* lines[6];      // 爻辞，0=初爻，5=上爻
};
```

### 3.5 起卦结果

```cpp
struct GuaResult {
    CastMode mode;
    uint32_t timestamp;

    YaoType originalYaos[6];
    YaoType changedYaos[6];

    uint8_t upperTrigram;
    uint8_t lowerTrigram;

    uint8_t mainHexagramIndex;
    uint8_t huHexagramIndex;
    uint8_t changedHexagramIndex;

    uint8_t movingYao;         // 1~6，0 表示无
    bool hasChangingYao;

    uint32_t seed;
};
```

## 4. 梅花易数时间起卦

### 4.1 默认模式

第一版默认采用梅花易数时间起卦。

公式：

```text
上卦 = (年数 + 月数 + 日数) mod 8
下卦 = (年数 + 月数 + 日数 + 时数) mod 8
动爻 = (年数 + 月数 + 日数 + 时数) mod 6
```

规则：

```text
mod 8 结果为 0 时，按 8 处理
mod 6 结果为 0 时，按 6 处理
```

### 4.2 年数、月数、日数、时数

第一版建议：

- 年数：地支序数，子=1，丑=2，……，亥=12
- 月数：农历或月建数，第一阶段可先使用公历月，后续按节气换月修正
- 日数：当前日
- 时数：地支时辰序数，子=1，丑=2，……，亥=12

必须预留：

- 节气换月
- 真太阳时
- 经纬度
- 时区

### 4.3 动爻生成变卦

动爻从 1 到 6。

变卦规则：

- 动爻为阳，则变阴
- 动爻为阴，则变阳
- 其余爻不变

梅花易数时间起卦通常只有一个动爻。

## 5. 三枚铜钱六爻

### 5.1 目标

三枚铜钱法用于生成六个爻，每爻可能是：

- 少阴
- 少阳
- 老阴
- 老阳

### 5.2 单爻生成

每爻模拟三枚铜钱：

```text
正面 = 3
反面 = 2
三枚相加：
6 = 老阴
7 = 少阳
8 = 少阴
9 = 老阳
```

映射：

| 点数 | 爻 |
|---|---|
| 6 | 老阴 |
| 7 | 少阳 |
| 8 | 少阴 |
| 9 | 老阳 |

生成顺序：

```text
从初爻到上爻
```

### 5.3 随机源

不得直接调用 `random()`。必须使用 `RandomSource`。

随机源混合：

- esp_random()
- millis()
- micros()
- 用户按键按下时间扰动

## 6. 蓍草法模拟

### 6.1 第一版定位

第一版可先保留接口，后续完善具体模拟流程。

接口必须存在：

```cpp
GuaResult castByYarrowSim(const RandomSource& random);
```

### 6.2 后续要求

蓍草法模拟应尽量还原传统概率分布，而不是简单平均随机。

## 7. 主卦计算

主卦由原始六爻组成。

下卦：

```text
初爻、二爻、三爻
```

上卦：

```text
四爻、五爻、上爻
```

注意：

- 计算层使用从下到上的数组
- UI 层绘制时从上到下显示

## 8. 互卦计算

互卦取主卦中间四爻：

```text
互卦下卦 = 二爻、三爻、四爻
互卦上卦 = 三爻、四爻、五爻
```

数组表示：

```cpp
huLower = yaos[1], yaos[2], yaos[3]
huUpper = yaos[2], yaos[3], yaos[4]
```

## 9. 变卦计算

变卦由动爻变化后得到。

对于梅花易数时间起卦：

- 通常只有一个动爻

对于三枚铜钱六爻：

- 可能有多个变爻
- 所有老阴、老阳均需变化

## 10. 变爻显示

变爻显示策略：

- 用小圆点标记
- 使用红色或金色强调
- 详情页显示每一爻类型

UI 不负责判断哪个是变爻，只读取 `GuaResult`。

## 11. 六十四卦数据

第一版必须完整内置：

- 64 卦卦名
- 64 卦卦辞
- 384 条爻辞

不加入：

- 白话解释
- AI 解读正文

### 11.1 双索引策略

必须同时支持：

1. 周易通行卦序
2. 上下卦 8×8 矩阵索引

原因：

- 周易序用于资料显示
- 8×8 矩阵用于计算查表

## 12. 干支时间

### 12.1 第一阶段目标

第一阶段要求基本准确：

- 年干支
- 月干支
- 日干支
- 时干支

### 12.2 后续必须预留

必须预留接口：

- 真太阳时
- 节气换月
- 经纬度
- 时区
- NTP
- RTC

### 12.3 真太阳时接口

第一版不必实现，但必须保留接口。

建议：

```cpp
struct LocationConfig {
    float longitude;
    float latitude;
    int timezoneOffsetMinutes;
};

DateTime applyTrueSolarTime(DateTime localTime, const LocationConfig& location);
```

### 12.4 节气换月接口

第一版可用简化月数，但必须保留：

```cpp
int calculateMonthBySolarTerm(const DateTime& time);
```

## 13. 时间源规则

时间源优先级：

1. 手动设置时间
2. NVS 保存时间基准 + millis 推进
3. 编译时间兜底

必须标记时间状态：

```cpp
enum class TimeStatus {
    ValidManual,
    ValidNvsBase,
    FallbackCompileTime,
    Invalid
};
```

如果使用编译时间兜底，UI 需要显示时间未校准提示。

## 14. AI 解卦接口

第一版不做 AI 解卦，但保留接口：

```cpp
struct AiInterpretationRequest {
    GuaResult result;
    GanzhiDateTime ganzhi;
};

struct AiInterpretationResponse {
    const char* summary;
    const char* advice;
};
```

当前实现为空或占位。

## 15. 验收标准

算法层最低验收：

- 能生成主卦
- 能生成互卦
- 能生成变卦
- 能正确处理动爻
- 能区分少阴、少阳、老阴、老阳
- 能查到 64 卦卦名
- 能查到卦辞
- 能查到爻辞
- 能输出干支时间
- 能输出调试日志
