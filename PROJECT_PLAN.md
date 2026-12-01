# LuxLamp · 光控 PWM 调光台灯 — 项目规划

> 建立日期：2026-11-30　｜　最后更新：2026-12-01
> 上游文档：`..\PROJECT_02_KICKOFF.md`（引脚与阶段已定）、`..\PROJECT_01_EnvMeter_归档.md`（架构与踩坑）
> 工程目录：`D:\APP\Ai\workspace\stm32\LuxLamp_F103`
> 本文件是**滚动更新的活文档**：每完成一项就改状态，每踩一个坑就追加到 §六。

---

## 零、接手必读 · 现状快照

环境事实（改代码前先认这些）：

- CubeMX **6.15.0**，固件包 **STM32Cube FW_F1 V1.8.7**，工具链 **CMake**，芯片 **STM32F103C8T6**。
- **`CoupleFile = false`**：CubeMX 不生成 `gpio.c / usart.c / adc.c / tim.c`，
  所有 `MX_xxx_Init()` 都在 `Core/Src/main.c`，引脚复用配置在 `Core/Src/stm32f1xx_hal_msp.c`。
  看配置去这两个文件，不要去找不存在的 `tim.c`。
- `NoMain = false`（正常），`.ioc` 已入库，业务代码一律写 `USER CODE` 区。
- 编译走 **CLion**；沙箱里 `cmake --build` 会假死（归档 §8.1）。

已完成 / 未完成：

| 项 | 状态 | 说明 |
|---|---|---|
| 时钟 72 MHz（HSE 8M × PLL9） | ✅ | 已生成并运行正常 |
| SWD 调试口、NVIC Group 4 | ✅ | `NVIC.PriorityGroup=NVIC_PRIORITYGROUP_4` |
| `System Wake-Up` 关闭（PA0 不被 WKUP 占） | ✅ | `.ioc` 中 PA0 是 `S_TIM2_CH1_ETR` |
| USART1 115200 + DMA1_Ch4 | ✅ 配置 / 🟡 代码已搬 | `BSP/Src/bsp_usart.c`：DMA 发送 + 512 B 环形缓冲；**未接 main** |
| I2C1 100 kHz + DMA1_Ch6（TX） | ✅ 配置 / 🟡 代码已搬 | `BSP/Src/bsp_i2c.c` 是**阻塞**封装，`DRV/Src/drv_oled.c` 已搬。DMA 路径故意不用（§五 决策） |
| ADC1 IN1/IN2 扫描 + 单次 + DMA1_Ch1 | ✅ 配置 | 两路采样时间已统一 55.5 cycles（待办 1 已解决）；驱动未接 main |
| TIM2_CH1 PWM（PA0，1 kHz） | ✅ **已验证** | PSC=71、ARR=999、Pulse=0；改占空比肉眼可见变亮变暗 |
| PA4 蜂鸣器脚（初始高 = 不响） | ✅ 配置 / 🟡 代码已搬 | `DRV/Src/drv_buzzer.c`；未接 main |
| PB0/PB1 EXTI0/1（上拉 + 下降沿） | ✅ 配置 | `stm32f1xx_it.c` 已有 `EXTI0/EXTI1_IRQHandler`；**回调仍未写**（APP 层未建） |
| `BSP/` | ✅ 4 个源文件 | `bsp_board` / `bsp_gpio` / `bsp_usart` / `bsp_i2c`，`CMakeLists.txt` 已挂 `add_subdirectory(BSP)` |
| `DRV/` | ✅ 3 个源文件 | `drv_oled` / `drv_buzzer` / `drv_led`，`CMakeLists.txt` 已挂 `add_subdirectory(DRV)` |
| `APP/` | ⬜ 未建 | `app_sensor.c` / `hal_callback.c` / `app_dimmer.c` 全待建 |
| **`main.c` 接线** | ⬜ **一行没接** | `USER CODE 2` 与 `while(1)` 均为空，烧进去等价于 CubeMX 裸工程 |
| 编译验证 | 🟡 语法级通过 | 6 个新 `.c` 均过 `arm-none-eabi-gcc -fsyntax-only -Wall -Wextra`；**CMake 全量构建待 CLion 验证** |
| 应用层（闭环/显示/上报） | ⬜ 未开始 | — |
| git 仓库 | ✅ | 最近提交 `47125c3`；**当前有一批未提交改动**（见下） |

> **未提交改动（截至 2026-12-01）**：`BSP/{bsp_gpio,bsp_usart,bsp_i2c}`、`DRV/*` 全部、
> `BSP/CMakeLists.txt`、`DRV/CMakeLists.txt`、根 `CMakeLists.txt`、`LuxLamp_F103.ioc`、`Core/Src/main.c`。

> 当前 `main.c` 的 `USER CODE 2` 和 `while(1)` 都是空的：验证 PWM 的临时代码已清掉，
> 是干净的起点，不欠任何临时补丁。

---

## 一、目标与验收标准

**一句话**：光敏测环境照度 → 自动调 LED 亮度，让桌面照度维持在设定值；也能手动调、也能关。

**学习目标（比功能重要）**：吃透 **TIM PWM** 和 **EXTI 外部中断**。
项目 1 已练过 ADC/I2C/UART/DMA，这里不堆器件，只加这两个外设。

验收标准（沿用 KICKOFF §六）：

| # | 验收项 | 判定 |
|---|---|---|
| 1 | 上电 LED 亮，占空比可调 | 手动模式按 +/− 肉眼可见变亮变暗 |
| 2 | 遮住光敏 LED 自动变亮；手电照自动变暗 | 自动模式闭环生效 |
| 3 | OLED 显示照度 / 占空比 / 模式 | 三行数字实时刷新 |
| 4 | 串口每秒一帧，与 OLED 一致 | 串口助手 |
| 5 | 按键不抖、不连击 | 按一次只跳一档 |
| 6 | 模式切换有蜂鸣器反馈 | 响一声 |
| 7 | 连续 30 分钟不死机、不闪屏 | 挂机 |

---

## 二、硬件与引脚（以此为准）

| 功能 | 引脚 | 外设 | 备注 |
|---|---|---|---|
| LED PWM | **PA0** | TIM2_CH1 | `AF_PP`；PSC=71, ARR=999 → 1 kHz；占空比 0~1000 千分比 |
| 光敏 AO | **PA1** | ADC1_IN1 | rank 1 |
| 电位器 | **PA2** | ADC1_IN2 | rank 2，手动亮度旋钮（可选） |
| 按键 1（模式） | **PB0** | EXTI0 | 内部上拉，按下接 GND，下降沿 |
| 按键 2（亮度 +/−） | **PB1** | EXTI1 | 同上 |
| 蜂鸣器 | **PA4** | GPIO 输出 | 低电平触发，初始 High |
| OLED | **PB6 / PB7** | I2C1 | 地址 0x78 |
| 串口 | **PA9 / PA10** | USART1 | 115200 8N1 → CH340 |
| 调试 | PA13 / PA14 | SWD | — |

**LED 接法（已验证）**：`PA0 → 220Ω → LED 阳极 → LED 阴极 → GND`，**必须红/黄 LED**。
白光 Vf 3.0~3.2 V，3.3 V 供电没有余量，几乎不亮。

---

## 三、目标目录结构（BSP 骨架已落地）

依赖单向：`APP → DRV → BSP → HAL`，`Core/` 不动。

```
LuxLamp_F103/
├─ Core/          CubeMX 生成，不手改
├─ BSP/           板级：引脚怎么接      bsp_board.c  bsp_gpio.c  bsp_usart.c
├─ DRV/           器件：协议怎么走      drv_pwm_led.c  drv_key.c  drv_oled.c  drv_buzzer.c
├─ APP/           应用：业务怎么串      app_sensor.c  app_dimmer.c  app_ui.c  app_log.c
│                                       single_instance.c  hal_callback.c
└─ 文档  PROJECT_PLAN.md  README.md  BUILD_NOTES.md
```

三层都用 **CMake `OBJECT` 库**（不是 `STATIC`），否则只被中断向量表引用的函数会被链接器丢掉。

从项目 1 直接搬：`bsp_gpio.c/.h`、`bsp_usart.c/.h`、`drv_oled.c/.h`、`drv_buzzer.c/.h`、
`app_sensor.c`、`single_instance.c`、`hal_callback.c`（加 EXTI 回调）。
改造：`drv_led.c` → `drv_pwm_led.c`（On/Off 换成 0~1000 占空比）。
新建：`drv_key.c`（20 ms 消抖状态机）、`app_dimmer.c`（纯逻辑闭环，不依赖 HAL）。

**板级引脚表已建**：`BSP/Inc/bsp_board.h` + `BSP/Src/bsp_board.c`（项目 1 缺的那块，这次补上）。
它只做"描述"，不做初始化：
- 全项目只有 `bsp_board.c` 的表里允许出现 `GPIOA` / `GPIO_PIN_x` 字面量；
  DRV/APP 一律用 `Board_Port(BOARD_SIG_xxx)` / `Board_PinOf(...)` 取脚。
- 初始化仍由 CubeMX 生成在 `main.c` / `stm32f1xx_hal_msp.c`，**改引脚时这两处必须同步改**。
- 加一个信号 = `Board_Signal` 枚举加一行 + `g_board_pins[]` 加一行（`[BOARD_SIG_xxx] =` 下标对齐）。
- `Board_SelfCheck()` 在 `main()` 里调一次即可查出"两只信号抢同一只脚"或漏填表项。

---

## 四、阶段路线

原则：**总线级一次定死，业务级分阶段加**。每个阶段做完先自测，再进下一阶段。

### 阶段 0 · 底座 ✅
CubeMX：HSE 8M、PLL9/72 MHz、APB1 `/2`、ADC `/6`、SWD、NVIC Group 4、USART1、关 WKUP。
**判据**：能下载、能跑、`SystemClock_Config()` 不卡 `Error_Handler()`。→ 已达成。

### 阶段 1 · OLED 显示 ✅ 配置 / 🟡 驱动已搬 / ⬜ 未接 main
CubeMX 已配好 I2C1 100 kHz。
`DRV/Src/drv_oled.c`（12 KB）与 `BSP/Src/bsp_i2c.c` 已搬入并过语法检查。
待做：在 `USER CODE 2` 里 `drv_oled` 初始化 + 打一行字，加进 `main.c`。
**判据**：OLED 显示 "LuxLamp OK"，不闪、不复位。
⚠️ 已决定 **I2C 走阻塞 + 分页刷新，不用 DMA**（§五）；CubeMX 里留下的 `DMA1_Ch6` 不用管。
若出现定格，先查 `hi2c1.ErrorCode`，再按归档 §8.3 的
`HAL_I2C_DeInit()` + `MX_I2C1_Init()` 兜底；**根因大概率还是杜邦线**。

### 阶段 2 · 采样 ✅ 配置 / ⬜ 驱动（APP 层未建）
CubeMX 已配 ADC1 IN1/IN2、扫描、单次、DMA1_Ch1 HALFWORD NORMAL、NVIC 已开；
两路采样时间都已统一为 `55CYCLES_5`（`main.c:196`、`main.c:207`）。
待做：建 `APP/`，搬 `app_sensor.c`，100 ms 一轮，8 点滑动平均。
**判据**：串口打印原始 ADC 值，遮光/照手电数值明显变化。

### 阶段 3 · 新外设（本项目重点）
- **3.1 TIM2 PWM** ✅ 硬件已验证：`HAL_TIM_PWM_Start()` 只调一次，之后只 `__HAL_TIM_SET_COMPARE()`。
  ⚠️ 已搬的 `DRV/Src/drv_led.c` 还是**开关式**（内部 `BSP_GpioPin_WritePin`），不能调光。
  待做：改成 PWM 版（如 `drv_led.h` 增 `Led_SetDuty(0~1000)`，内部持 `TIM_HandleTypeDef*` +
  `channel`），或者另建 `drv_pwm_led`。
- **3.2 EXTI 按键** ⬜ 配置已完成，代码待写。
  `hal_callback.c` 里重写弱函数 `HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)`，**只置标志**；
  主循环用 `HAL_GetTick()` 判电平稳定 20 ms 才认（KICKOFF 坑 3）。
  **判据**：按一次 PB0，串口只打印一行 "key1"；长按不连发。
  ⚠️ ISR 里严禁 `HAL_Delay` / `printf`（归档 §8.2）。
- **3.3 蜂鸣器** 🟡 已搬：`DRV/Src/drv_buzzer.c` + `drv_led.c` 都依赖 `BSP_GpioPin`；未接 main。

### 阶段 4 · 应用层
1. **4.1 手动调光**：`drv_key` 输出"短按/长按"事件 → 占空比 ±50（5%），夹在 0~1000。
2. **4.2 模式机**：`AUTO → MANUAL → OFF` 三态，PB0 切换，切换时蜂鸣器响一声。
3. **4.3 自动闭环**：`app_dimmer.c` 纯逻辑，输入 `(目标照度, 实测照度, 当前占空比)`，
   输出新占空比。**先做比例控制**：`duty += Kp * (target - measured)`，
   限幅 `0~1000`、单步限幅（如 ±30/轮）、死区（±20 ADC 码）防止抖振。
   **判据**：遮光 1~2 s 内 LED 变亮并稳定；手电照后变暗并稳定，不振荡。
4. **4.4 显示与上报**：OLED 三行（照度 / 占空比 / 模式），串口 1 Hz 一帧。
   浮点打印一律定点整数（nano.specs 不支持 `%f`，归档 §三）。

### 阶段 5 · 验收与复盘
按 §一 的 7 项逐条过；挂机 30 分钟；补 `README.md` / `BUILD_NOTES.md`；打 tag。

---

## 五、关键技术决策

| 决策 | 选择 | 理由 |
|---|---|---|
| PWM 频率 | 1 kHz（PSC 71 / ARR 999） | 人眼无闪烁；千分比占空比直观 |
| 占空比表示 | 0~1000 整数 | 避免浮点；`CCR/1000` 直接可读 |
| 启动方式 | `HAL_TIM_PWM_Start` 一次 | 反复 Stop/Start 会打断输出，且多一次状态机 |
| 按键消抖 | ISR 置标志 + 主循环 20 ms 电平确认 | ISR 里不能延时，归档已有教训 |
| 调光闭环 | 比例控制 + 死区 + 单步限幅 | 纯整数、无 libm、易在 PC 上单测 |
| 代码分层 | APP/DRV/BSP，OBJECT 库 | 换板只改 BSP；`STATIC` 会丢中断里的函数 |
| BSP 初始化职责 | **BSP 不初始化，只绑定**（`BSP_GpioPin_Init` 3 参） | 初始化的唯一来源是 CubeMX 生成的 `MX_xxx_Init()`；重复配置容易和生成代码打架 |
| I2C 传输方式 | **阻塞 + 分页刷新，不用 DMA** | SSD1306 一屏 92 ms，DMA 不省总线时间；F1 的 I2C+DMA 还有 STOP 丢失 → `BUSY` 粘死风险 |

---

## 六、待办与已知坑

**待办**

1. ✅ **ADC 两通道采样时间不一致** —— 2026-12-01 已解决：`.ioc` 把 Rank2 改成 `55CYCLES_5` 并重新生成，
   `main.c` 两路都已是 55.5 cycles。依据见 **附录 A**。
2. ⬜ EXTI 优先级目前是 3（KICKOFF 写的是 8 左右）。3 可用，但要知道它比 DMA 通道（0）低、
   比 SysTick（15）高；ISR 必须极短。
3. ✅ **I2C1 的 DMA 已决定不用** —— 见 §五 决策表。`Dma.I2C1_TX` 留在 `.ioc` 里不删，
   但代码走阻塞路径，`bsp_i2c.h` 里 `BSP_I2C_BUF_SIZE` / `BSP_I2C_DMA_CHUCK` 两个宏目前是死代码。
4. 🟡 建 `BSP/DRV/APP` 目录与 `CMakeLists.txt`：
   `BSP/`（4 文件）与 `DRV/`（3 文件）已完成并挂进根 CMakeLists；**`APP/` 未建**。
5. ⬜ **`main.c` 尚未接线**：`USER CODE 2` / `while(1)` 都为空，当前固件 == CubeMX 裸工程。
   阶段 1 的第一件实事就是在 `USER CODE 2` 里起 OLED。
6. ⬜ **`drv_led.c` 要改成 PWM 版**，现在只能开/关（见 §四 3.1）。
7. ⬜ **清理遗留**：几个头文件保护宏还叫 `ENVMETER_F103_*`（`bsp_gpio.h:5`、`drv_led.h:5`）；
   `drv_led.h:7` 用相对路径 `#include "../../BSP/Inc/bsp_gpio.h"`，应改回 `"bsp_gpio.h"` 靠 include path。
8. ⬜ CMake 全量构建尚未在 CLion 里验证过（沙箱里跑不了）；**接线前先 Reset Cache and Reload**。

**坑（本项目的）**

- PA0 是 WKUP：CubeMX 里勾了 `System Wake-Up` 就配不了 TIM2_CH1，会显示粉红色冲突。
  本项目已关闭，**以后重新生成别勾回去**。
- 改占空比只改 `CCR`，不要改 `ARR`；`AutoReloadPreload` 已 Enable，改 ARR 也要等一个更新事件。
- 白光 LED 点不亮，用红/黄。
- 蜂鸣器低电平触发，PA4 初始必须 High，否则上电就响。

---

## 七、Git 规范

- 首提交：`init: CubeMX 生成工程 + .gitignore + 项目规划`
- 之后用序号前缀：`1. 阶段1 OLED驱动` → `2. 阶段2 ADC采样` → …
- 里程碑打 tag：`v0.1.0`（显示通）、`v0.2.0`（手动调光）、`v0.3.0`（闭环+验收）。
- `.ioc` **必须入库**；`build/`、`*.hex/*.elf/*.map`、`.mxproject`、`.idea/` 已忽略。
- 每次重新生成 CubeMX 前先提交一次，否则生成差异和手改代码混在一起没法看。

---

## 附录 A · ADC 采样时间怎么选（速查）

前提：本项目 ADC 时钟 = `PCLK2 / 6` = 72 / 6 = **12 MHz**（`main.c` 里 `RCC_ADCPCLK2_DIV6`）。

原理一句话：采样时间里，ADC 内部采样电容 C_ADC 要充电到输入电压。
**源阻抗越大，充电越慢，需要越长的采样时间**；时间不够就"追不上"，读出来的值偏低，而且随温度漂。

### A.1 数据手册原表（f_ADC = 14 MHz）

| 采样时间（cycles） | 允许最大源阻抗 `R_AIN max` |
|---|---|
| 1.5 | 0.4 kΩ |
| 7.5 | 1.2 kΩ |
| 13.5 | 2.2 kΩ |
| 28.5 | 4.5 kΩ |
| 41.5 | 6.4 kΩ |
| 55.5 | 8.4 kΩ |
| 71.5 | 10.7 kΩ |
| 239.5 | 36 kΩ |

规律：7.5 cycles 之后基本是线性的，约 **0.15 kΩ / cycle**。

### A.2 换算到本项目的 12 MHz

允许阻抗正比于"采样时间（秒）"= cycles / f_ADC，所以 14 MHz 的表值 × 14/12 ≈ ×1.17：

| 采样时间 | 12 MHz 下允许源阻抗 | 单次转换耗时¹ |
|---|---|---|
| 1.5 cycles | 0.47 kΩ | 1.2 µs |
| 7.5 cycles | 1.4 kΩ | 1.7 µs |
| 13.5 cycles | 2.6 kΩ | 2.2 µs |
| 28.5 cycles | 5.2 kΩ | 3.4 µs |
| 41.5 cycles | 7.5 kΩ | 4.5 µs |
| 55.5 cycles | 9.8 kΩ | 5.7 µs |
| 71.5 cycles | 12.5 kΩ | 7.0 µs |
| 239.5 cycles | 42 kΩ | 21.0 µs |

¹ 转换时间 = (采样 cycles + 12.5 个固定周期) / 12 MHz。

### A.3 常见电路的实际源阻抗

**关键：看的是戴维南等效源阻抗，不是电阻的标称值。**

- 分压电路（R1 接上、R2 接下，抽头进 ADC）：`R_src = R1 ∥ R2`
- 电位器（两端接 3.3 V / GND，抽头进 ADC）：`R_src` 随旋钮位置变，
  **最大在正中间 = R/4**，旋到两端趋近于 0

| 电路 | 标称 | 最大 `R_src` | 建议采样时间 |
|---|---|---|---|
| 电位器 1 kΩ | 1 kΩ | 250 Ω | 1.5 cycles |
| 电位器 5 kΩ（本项目 B5K） | 5 kΩ | 1.25 kΩ | 7.5 ~ 13.5 cycles |
| 电位器 10 kΩ | 10 kΩ | 2.5 kΩ | 28.5（13.5 刚好卡线） |
| 电位器 50 kΩ | 50 kΩ | 12.5 kΩ | 239.5（71.5 卡线） |
| 光敏分压 10k + 10k | — | 5 kΩ | 55.5（28.5 勉强） |
| 光敏模块 AO 直出 | — | 3 ~ 5 kΩ | 55.5 |

最后两行就是"为什么光敏要 55.5、电位器 13.5 就够"的答案。

### A.4 源阻抗超了怎么办

1. **加长采样时间**——最省事，代价是转换变慢。本项目 100 ms 一轮，随便加。
2. **引脚对地并 0.1 µF（或 10 nF）**——给采样电容一个就近的"蓄水池"，能显著放宽要求；
   会让信号变化变慢，但本项目的量都是慢变量，无所谓。
3. **加运放跟随器**——真正的高阻信号源才需要，套件里没有，不折腾。

### A.5 本项目的结论

两路都设 **55.5 cycles**：光敏是必需，电位器是顺带统一。
代价：两路一轮 11.3 µs，对 100 ms 的采样周期完全无影响。
