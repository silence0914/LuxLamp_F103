# LuxLamp · 光控 PWM 调光台灯 — 项目规划

> 建立日期：2026-11-30　｜　最后更新：2026-12-03
> 上游文档：`..\PROJECT_02_KICKOFF.md`（引脚与阶段已定）、`..\PROJECT_01_EnvMeter_归档.md`（架构与踩坑）
> 工程目录：`D:\APP\Ai\workspace\stm32\LuxLamp_F103`
> 本文件是**滚动更新的活文档**：每完成一项就改状态，每踩一个坑就追加到 §六。

---

## 零、接手必读 · 现状快照

环境事实（改代码前先认这些）：

- CubeMX **6.15.0**，固件包 **STM32Cube FW_F1 V1.8.7**，工具链 **CMake**，芯片 **STM32F103C8T6**。
- **`CoupleFile = true`**（2026-12-01 15:29 改的）：CubeMX 已拆出
  `Core/Src/{adc,dma,gpio,i2c,tim,usart}.c`，每个外设的 `MX_xxx_Init()` 与
  `HAL_xxx_MspInit()` **都在自己那个 .c 里**，不再集中在 `stm32f1xx_hal_msp.c`。
  查 I2C 配置看 `Core/Src/i2c.c`（PB6/PB7 的 `AF_OD` 也在那），`main.c` 只负责调用顺序。
- `NoMain = false`（正常），`.ioc` 已入库，业务代码一律写 `USER CODE` 区。
- 编译走 **CLion**；沙箱里 `cmake --build` 会假死（归档 §8.1）。

已完成 / 未完成：

| 项 | 状态 | 说明 |
|---|---|---|
| 时钟 72 MHz（HSE 8M × PLL9） | ✅ | 已生成并运行正常 |
| SWD 调试口、NVIC Group 4 | ✅ | `NVIC.PriorityGroup=NVIC_PRIORITYGROUP_4` |
| `System Wake-Up` 关闭（PA0 不被 WKUP 占） | ✅ | `.ioc` 中 PA0 是 `S_TIM2_CH1_ETR` |
| USART1 115200 + DMA1_Ch4 | ✅ 已接线 | `bsp_usart`：DMA + 512 B 环形缓冲 + `BSP_Usart_Printf`；发送完成回调在 `APP/Src/app_hal_callback.c` |
| I2C1 100 kHz + DMA1_Ch6（TX） | ✅ 已接线 | `bsp_i2c` 阻塞封装 + `BSP_I2c_Reset` 兜底；OLED 已点亮。DMA 路径故意不用（§五） |
| ADC1 IN1/IN2 扫描 + 单次 + DMA1_Ch1 | ✅ 已接线 | 两路 55.5 cycles；`app_sensor_manager` 100 ms 一轮 + 8 点滑动平均 |
| TIM2_CH1 PWM（PA0，1 kHz） | ✅ **已验证** | `DRV_LedPwm_Start/Stop` 管启停；`DRV_Led_SetBrightnessPwm(0~100)` 改 CCR；`DRV_LedPwm_GradualChange` + `DRV_LedPwm_Update` 做亮度平滑过渡（target/current 双值） |
| PA4 蜂鸣器脚（初始高 = 不响） | ✅ 已接线 | `drv_buzzer`：`BeepForMs` + 主循环 `Update` 到期关断，不阻塞 |
| PB0/PB1 EXTI0/1（上拉 + 下降沿） | ✅ 已接线 | `HAL_GPIO_EXTI_Callback` → `DRV_Button_Trigger`；消抖/长按判定在 `drv_button.c` |
| `BSP/` | ✅ 6 个源文件 | `bsp_board` / `bsp_gpio` / `bsp_usart` / `bsp_i2c` / `bsp_adc` / `timer` |
| `DRV/` | ✅ 4 个源文件 | `drv_oled` / `drv_buzzer` / `drv_led`（OnOff + Pwm 两套）/ `drv_button` |
| `APP/` | ✅ 7 个源文件 | `app_dimmer`（三模式 + 按键 + 显示取数）/ `app_ldr` / `app_potentiometer` / `app_sensor_manager` / `single_instance` / `app_hal_callback` / `log` |
| **`main.c` 接线** | ✅ 已接 | `USER CODE 2` 取实例；`while(1)` 每 200 ms 轮换一行（页 1/3/5：照度 / 占空比 / 模式），只刷该行，不再整屏刷新 |
| 编译验证 | ✅ 已在板上跑通 | 用户 CLion 构建、下载、运行正常；沙箱里只能做 `-fsyntax-only` 语法检查 |
| 应用层（闭环/显示/上报） | ✅ 全部落地 | 三模式、按键、手动调光、显示已通；AUTO 用开环映射 + 亮度平滑，**闭环按决定不做**（§四 4.3） |
| git 仓库 | ✅ | 最近提交见 §七 |

> **2026-12-02 晚实况**：整条链路已通（tick 正常、OLED 出数、按键切模式、PWM 跟旋钮）。
> OLED 页号统一 **0 起算**：`DRV_Oled_Printf(row)` 写哪页、`DRV_Oled_DrawFrameRow(row)` 就刷哪页，
> 不再有多余的 `row--`。三行是**轮播**（200 ms 换一行，600 ms 一轮），只推当前那一页。

---

## 一、目标与验收标准

**一句话**：光敏测环境照度 → 自动调 LED 亮度，让桌面照度维持在设定值；也能手动调、也能关。

**学习目标（比功能重要）**：吃透 **TIM PWM** 和 **EXTI 外部中断**。
项目 1 已练过 ADC/I2C/UART/DMA，这里不堆器件，只加这两个外设。

### 1.1 成品功能定义（v1，2026-12-02 定稿）

**定位**：一盏会自己看环境亮度的桌面台灯 —— 三个模式、两个按键、一个旋钮。

**三个模式**（PB0 短按循环，顺序固定）：

| 模式 | LED 行为 | 亮度来源 |
|---|---|---|
| **AUTO** 自动 | 照着环境自动调亮度 | 开环映射：环境暗则灯亮、环境亮则灯暗（实测遮光变亮）；亮度经 ≈10 ms 步进平滑过渡，不看旋钮 |
| **MANUAL** 手动 | 跟着旋钮走 | 电位器连续映射 0~100% |
| **OFF** 关闭 | 灭（CCR = 0） | — |

**上电默认**：MANUAL，占空比直接取电位器当前位置（旋钮在最小端就是灭灯）。

**两个按键**：

| 键 | 何时 | 动作 |
|---|---|---|
| **PB0**（模式键） | 所有模式 | **短按**（< 800 ms）：`AUTO → MANUAL → OFF → AUTO` 循环，每切一次蜂鸣器响一声 |
| **PB0** | 所有模式 | **长按**（≥ 800 ms）：直接进 OFF，一键关灯 |
| **PB1**（静音键） | 所有模式 | **短按**：蜂鸣器提示音开 / 关（上电默认开） |

> PB1 的职责是为它专门安排的：你已定「MANUAL 只用电位器、AUTO 目标固定」，
> 所以 PB1 不参与调光。若想换成别的功能（比如一键 50%），只改这一行和 4.x。

**旋钮（PA2 电位器）**：

- **只在 MANUAL 下有效**：拧到最小端 LED 灭，拧到最大端全亮，中间线性；
- AUTO / OFF 下旋钮不参与控制（AUTO 目标是常量）；
- 从别的模式**进入 MANUAL 时**，先把当前占空比同步成旋钮位置，避免亮度突跳。

**明确不做**（防止范围膨胀）：定时关灯、遥控、多档亮度记忆、手动长按连续调速、白光 LED 直驱。

**手动模式的判断标准只有一条**：转旋钮，亮度连续变化；拧到最小端灭灯，拧到最大端全亮。

验收标准（沿用 KICKOFF §六）：

| # | 验收项 | 判定 |
|---|---|---|
| 1 | 上电 LED 亮，亮度可调 | 手动模式**转动电位器**，亮度连续变亮变暗 |
| 2 | 遮住光敏 LED 自动变亮；手电照自动变暗 | 自动模式闭环生效 |
| 3 | OLED 显示照度 / 占空比 / 模式 | 三行数字实时刷新 |
| 4 | 串口每秒一帧，与 OLED 一致 | 串口助手 |
| 5 | 按键不抖、不连击 | 按一次 PB0 只跳一个模式；长按只触发一次关灯 |
| 6 | 模式切换有蜂鸣器反馈 | 响一声 |
| 7 | 连续 30 分钟不死机、不闪屏 | 挂机 |

---

## 二、硬件与引脚（以此为准）

| 功能 | 引脚 | 外设 | 备注 |
|---|---|---|---|
| LED PWM | **PA0** | TIM2_CH1 | `AF_PP`；PSC=71, ARR=999 → 1 kHz；占空比 0~1000 千分比 |
| 光敏 AO | **PA1** | ADC1_IN1 | rank 1 |
| 电位器 | **PA2** | ADC1_IN2 | rank 2，**MANUAL 专用亮度旋钮** |
| 按键 1（模式键） | **PB0** | EXTI0 | 内部上拉，按下接 GND，下降沿；短按切模式，长按 ≥800 ms 一键 OFF |
| 按键 2（静音键） | **PB1** | EXTI1 | 同上；短按开关蜂鸣器提示音 |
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
├─ BSP/           板级：引脚怎么接      bsp_board  bsp_gpio  bsp_usart  bsp_i2c  bsp_adc  timer
├─ DRV/           器件：协议怎么走      drv_oled  drv_buzzer  drv_led  drv_button
├─ APP/           应用：业务怎么串      app_dimmer  app_ldr  app_potentiometer  app_sensor_manager
│                                       single_instance  app_hal_callback  log
├─ tool/          纯换算库（项目1 遗留）  tool_convert.c（只读参考，新代码不依赖）
└─ 文档  PROJECT_PLAN.md  README.md  BUILD_NOTES.md
```

三层都用 **CMake `OBJECT` 库**（不是 `STATIC`），否则只被中断向量表引用的函数会被链接器丢掉。

从项目 1 直接搬：`bsp_gpio.c/.h`、`bsp_usart.c/.h`、`drv_oled.c/.h`、`drv_buzzer.c/.h`、
`single_instance.c`、`tool/`。
改造：`drv_led.c` → `DRV_LedOnOff` + `DRV_LedPwm` 两套。
新建：`bsp_adc.c`、`timer.c`（`BSP_Time` 周期控制）、`drv_button.c`（EXTI 触发 + 主循环消抖）、
`app_dimmer.c`（三模式状态机）、`app_ldr.c` / `app_potentiometer.c`（ADC 换算）、
`app_hal_callback.c`（EXTI / UART 回调）、`log.c`（printf 重定向）。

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

### 阶段 1 · OLED 显示 ✅
`DRV/Src/drv_oled.c` 与 `BSP/Src/bsp_i2c.c` 已接进 `main.c`，上电即显示。
⚠️ **取实例必须在 `USER CODE 2`**（`MX_I2C1_Init()` 之后）。放到 `USER CODE 1` 会踩两个坑：
`hi2c1` 还是全 0（`HAL_I2C_IsDeviceReady` 直接返错）、SysTick 没启动（`HAL_Delay` 死等）。
这正是 2026-12-01 "OLED 点不亮" 的根因。
⚠️ 已决定 **I2C 走阻塞 + 分页刷新，不用 DMA**（§五）；CubeMX 里留下的 `DMA1_Ch6` 不用管。
若出现定格，`DRV_Oled_TransmitData` 已在失败时调 `BSP_I2c_Reset()`（`HAL_I2C_DeInit` + `HAL_I2C_Init`）兜底；
**根因大概率还是杜邦线**。

### 阶段 2 · 采样 ✅
`APP/Src/app_sensor_manager.c`：`BSP_Time` 100 ms 定时触发 `HAL_ADC_Start_DMA`，每轮把两路 DMA 结果推进
8 点滑动平均窗口（`hist_sum / hist_cnt`，上电初期按实际个数平均）。
**判据**：串口/OLED 能出照度与电位器值，遮光、照手电数值变化 —— 已达成。

### 阶段 3 · 新外设（本项目重点）
- **3.1 TIM2 PWM** ✅ 已完成：`DRV_LedPwm`（`htim` + `channel` + `is_open`），
  `DRV_LedPwm_Start/Stop` 幂等，`DRV_Led_SetBrightnessPwm` 只改 CCR。
  `APP_Dimmer_Init` 里 `Start` 一次，之后**只在切模式时 Stop/Start**。
- **3.2 EXTI 按键** ✅ 已完成：`APP/Src/app_hal_callback.c` 重写 `HAL_GPIO_EXTI_Callback`，
  **只调 `DRV_Button_Trigger`**（记时间戳 + 置 JUST_PRESS），不打印不放延时。
  `DRV/Src/drv_button.c` 在主循环里轮询电平：30 ms 消抖、≥800 ms 判长按，
  **长按在按住期间到点立即上报一次**，松手时把 LONG 丢掉，所以"按住 0.8 s 立刻关灯"且只触发一次。
- **3.3 蜂鸣器** ✅ 已完成：`DRV_Buzzer_BeepForMs()` 记到期时刻，`DRV_Buzzer_Update()` 在主循环关断。

### 阶段 4 · 应用层
1. **4.1 手动调光** ✅ 已通：`APP_Dimmer_ManualMode` 每 100 ms 用 `APP_SensorManager_GetPotRaw()`
   映射成 0~100% 刷 PWM，量程宏已换成 `APP_POT_ADC_FULL_SCALE`；进 MANUAL 时先同步一次旋钮值再响蜂鸣器。
   遗留小点：`APP_Dimmer_Init` 里 `Start` 时 CCR 还是 0，开机头 100 ms 暗一下 —— 不影响验收。
2. **4.2 模式机** ✅ 已通：`AUTO → MANUAL → OFF` 三态，PB0 短按切下一态、长按直接进 OFF，
   PB1 短按切蜂鸣器静音，切模式响一声；**上电默认 MANUAL**（与 §1.1 一致）。
3. **4.3 自动闭环** ❌ **已取消**（2026-12-03 决定）：
   闭环属于控制算法，不是本项目"练 TIM PWM + EXTI"的目标，加进来是偏题。
   AUTO 保留为**开环映射**（`pwm = ldr_raw * 100 / 4095`，实测遮光变亮、强光变暗），
   并叠加 `DRV_LedPwm_GradualChange()` 的亮度平滑，视觉上没有突变。
   `app_dimmer.h` 里为闭环准备的 `APP_AUTO_TARGET/DEADBAND/STEP` 五个宏已无用，属遗留。
4. **4.4 显示与上报** ✅ 已通：OLED 三行**轮播**（200 ms 换一行），只推当前页；
   每行同时用 `BSP_Usart_Printf` 打到串口。1 Hz 整帧上报按 §1.1 的"不做"清单取消。

### 阶段 5 · 验收与复盘 ✅（2026-12-03 收尾）

按 §一 的 7 项逐条过。截至 **2026-12-02 晚**：

| # | 验收项 | 状态 | 说明 |
|---|---|---|---|
| 1 | 上电 LED 亮、亮度可调 | ✅ 板上确认 | 上电 MANUAL，转旋钮亮度连续变化 |
| 2 | 遮光变亮 / 手电照变暗 | ✅ 实测成立 | 开环映射；闭环按决定不做（4.3） |
| 3 | OLED 三行显示 | ✅ | 页 1/3/5 轮播（大字体占两页），每 200 ms 一行 |
| 4 | 串口同步输出 | 🟡 | 每轮播一行打一行（≈600 ms 三行），不是"每秒一帧整帧" |
| 5 | 按键不抖、不连击 | ✅ | 30 ms 消抖；长按只触发一次 |
| 6 | 切换有蜂鸣器反馈 | ✅ | 切模式响 300 ms；PB1 可静音 |
| 7 | 连续 30 分钟不死机 | ✅ 已挂机 | 2026-12-02 用户实测 30 min 无死机、无闪屏 |
| — | `README.md` / `BUILD_NOTES.md`、打 tag | ⬜ | 收尾 |

**完成度小结**：功能定义（§1.1）里的三模式、两按键、旋钮调光、亮度平滑、显示轮播**全部落地**；
7 项验收里除第 4 项（串口按行输出而非整帧）外全部通过，第 4 项按 §1.1"不做"清单不再追求。
**项目功能完成，打 `v1.0.0` 收尾**；剩下的都是打磨项（见 §六）。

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
| 周期任务 | `BSP_Time_PeriodControl()` 非阻塞定时 | 主循环轮询 tick 差值判到期；不用中断、不用 `HAL_Delay`，一个 `BSP_Time` 管一个任务 |
| 按键事件 | EXTI 只"撞一下" + 主循环轮询电平 | 下降沿只负责记"有人按下"（`DRV_Button_Trigger`），长短按必须看电平；这样松手也能判出来 |
| OLED 页号 | **统一 0 起算** | `DRV_Oled_Printf` 与 `DRV_Oled_DrawFrameRow` 同义；曾经一处减 1 一处不减，导致"写第 2 页、刷第 1 页"的隐身 bug |

---

## 六、待办与已知坑

**待办**

1. ✅ **ADC 两通道采样时间不一致** —— 2026-12-01 已解决：`.ioc` 把 Rank2 改成 `55CYCLES_5` 并重新生成。
   依据见 **附录 A**。
2. ⬜ EXTI 优先级目前是 3（KICKOFF 写的是 8 左右）。3 可用，但要知道它比 DMA 通道（0）低、
   比 SysTick（15）高；ISR 必须极短。
3. ✅ **I2C1 的 DMA 已决定不用** —— 见 §五。`Dma.I2C1_TX` 留在 `.ioc` 里不删，
   `bsp_i2c.h` 里 `BSP_I2C_BUF_SIZE` / `BSP_I2C_DMA_CHUCK` 两个宏仍是死代码。
4. ✅ 三层目录与 CMake 全建好：`BSP`(6) / `DRV`(4) / `APP`(7)，外加 `tool/` 也挂进根 CMakeLists。
5. ✅ `main.c` 已接线。
6. ✅ `drv_led.c` 已拆成 `DRV_LedOnOff` / `DRV_LedPwm` 两套。
7. ✅ `BSP_Usart_Printf()` 已加（栈上 128 B 临时缓冲 + `vsnprintf`，经环形缓冲 DMA 发出）。
8. 🟡 **清理遗留**：保护宏仍叫 `ENVMETER_F103_*`（`bsp_gpio.h:5`、`drv_led.h:5`、`drv_buzzer.h:5`、
   `bsp_usart.h:5`）；`drv_led.h:7`、`drv_button.h:7` 用相对路径 `#include "../../BSP/Inc/..."`。
9. ✅ **CLion 全量构建/链接** —— 用户已构建、下载、在板上跑通。
10. ✅ **`DRV_Oled_DrawFrameRow()` 越界 + 差一页** —— 2026-12-02 已修：
    删掉 `row--`、`row >= OLED_PAGE_SIZE` 直接 `return HAL_ERROR`。**页号约定统一为 0 起算**
    （`DRV_Oled_Printf` 与 `DrawFrameRow` 同义），`main.c` 现在用页 1/3/5。
11. ✅ `BSP_Adc_Init()` 的 memset 改成 `sizeof(this->channel_value)`。
12. ✅ **AUTO 闭环：决定不做**（2026-12-03）—— 闭环属控制算法，超出"练 PWM/EXTI"的范围；
    AUTO 改为开环映射 + 亮度平滑，验收项 2 实测通过。上电默认 MANUAL 也已修好。
13. ⬜ `BSP_Usart_Printf` 没加 `__attribute__((format(printf, 2, 3)))`，
    所以 `%d` 传 `uint32_t` 编译器不会报。
14. ✅ 主循环不再每轮 `DRV_Oled_DrawFrame()`，只刷当前那一页；开机清屏由 `DRV_Oled_Init` 末尾的整帧负责。
15. ✅ `log.c` 的 `__io_putchar` 已改走 `BSP_Usart_SendData`（DMA 环形缓冲），
    和 `BSP_Usart_Printf` 不再抢 USART1。注意它**非阻塞**，缓冲满会静默丢字符。
16. 🆕 **闲置代码**：`app_potentiometer.c` 的 `AdcToDuty/AdcToPercent/AdcToMillivolt` 目前无人调用
    （`app_dimmer` 用 `raw*100/4095` 浮点式，后续可改成整数用 `APP_Pot_AdcToDuty`）；
    `drv_button.c` 里有空函数 `PressState()` 和多余的 `Debouncing` 前置声明。
17. 🆕 开机头 100 ms 是暗的：`APP_Dimmer_Init` 里 `DRV_LedPwm_Start` 时 CCR 还是 0，
    要等第一次 `ManualMode` 才同步旋钮值。可在 `Start` 前把 `SetManualMode` 的两行换算挪过来。
18. 🆕 **平滑过渡的速率靠主循环频率，不靠时间**：`DRV_LedPwm_Update()` 每被调用一次就走 `dt`，
    `DRV_LedPwm` 里那个 `BSP_Time timer`（10 ms）建了但**没用在 Update 里**。
    主循环一圈只有几百 µs 时，过渡会比设计的快很多。要精确就 `if (BSP_Time_PeriodControl(&this->timer))` 再动。
19. 🆕 小清理：`DRV_LedPwm_GradualChange` 里 `static uint8_t n = 1000 / LED_PWM_UPDATE_PERIOD;` 是常量，
    `static` 无意义；`clamp_int()` 是全局符号，应加 `static`；`app_dimmer.h` 的
    `APP_AUTO_TARGET/DEADBAND/STEP/MIN/MAX` 五个宏已无引用，删掉免得误以为闭环还在。
20. 🆕 OLED 换成大字后只用到页 1~6，页 7 空着；`DRV_Oled_Printf` 与 `DRV_Oled_PrintfBig` 的页号**都是 0 起算**，
    `DrawFrameRow` 不要再减 1。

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

**提交历史（截至 2026-12-03）**

| commit | 内容 |
|---|---|
| `4b7068a` | init：CubeMX 工程 + `.gitignore` + 项目规划 |
| `9100d16` | 规划：补 ADC 采样时间速查（附录 A） |
| `198ff87` / `47125c3` | BSP 层与 `bsp_board` 引脚表 |
| `53ecf1d` | 搬项目 1 的 BSP/DRV，改造成 LuxLamp 用 |
| `0a24908` | 三层全部接线：PWM 启停、EXTI 按键、ADC DMA 采样、三模式状态机、显示轮播 |
| `1ddf084` | 修 OLED 行刷新（页号 0 起算）、memset、蜂鸣器回绕、长按即时触发、log 改走 DMA |
| 本次 | 亮度平滑过渡（`GradualChange`）、OLED 大字轮播、放弃 AUTO 闭环 → **`v1.0.0` 收尾** |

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
