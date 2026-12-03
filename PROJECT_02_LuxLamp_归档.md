# 项目 2 · LuxLamp（光控 PWM 调光台灯）— 结项归档

> 结项日期：2026-12-03　｜　版本：`v1.0.0`（commit `3fffd96`）
> 工程目录：`D:\APP\Ai\workspace\stm32\LuxLamp_F103`
> 上游文档：`..\PROJECT_02_KICKOFF.md`（引脚与阶段）、`PROJECT_PLAN.md`（过程记录，含附录 A）
> 实物照片：`docs/` 下 8 张（见 §九）

---

## 一、目标与结果

**目标**：在 HAL 上练 **TIM PWM** 和 **EXTI 外部中断**（GPIO/USART/I2C/SPI/TIM/ADC 已在标准库阶段学过），
顺手做一盏能自己看环境亮度的台灯。

**结果**：功能全部落地，7 项验收过 6 项半。

- 三个模式：**AUTO**（按环境光开环调亮度，暗则亮、亮则暗）、**MANUAL**（电位器 0~100% 连续调光）、**OFF**；
- 两个按键：**PB0** 短按切模式 / 长按 ≥800 ms 一键关灯；**PB1** 短按开关蜂鸣器提示音；
- 亮度变化**带平滑过渡**（`target`/`current` 双值），切模式、拧旋钮都不突跳；
- OLED 大字**轮播**三行（照度 / 占空比 / 模式），串口同步输出；
- **闭环补偿明确不做**：属于控制算法，超出"练外设"的范围，见 §三 与 §八.10。

---

## 二、最终架构

沿用项目 1 的四层，依赖方向严格向下：

```
main.c（接线层）
  └─ APP/   业务：app_dimmer（三模式状态机）· app_sensor_manager（采样调度）· app_ldr / app_potentiometer（纯换算）
             · single_instance（单例）· app_hal_callback（中断回调）· log（printf 重定向）
       └─ DRV/   器件：drv_oled · drv_led（OnOff + Pwm）· drv_button（EXTI 消抖）· drv_buzzer（非阻塞）
            └─ BSP/   板级：bsp_board（引脚表）· bsp_gpio · bsp_usart · bsp_i2c · bsp_adc · timer（BSP_Time）
                 └─ HAL / CubeMX 生成代码（Core/）
```

规模：BSP 6 个源文件、DRV 4 个、APP 7 个；三层均为 CMake **OBJECT** 库（STATIC 会丢只被中断向量表引用的函数）。

**两条数据流**：

1. **采样 → 调光**：`TIM2` 定时 100 ms → `HAL_ADC_Start_DMA` 双通道 → 8 点滑动平均 →
   `app_dimmer` 状态机算 `pwm` → `DRV_LedPwm_GradualChange(target)` → 每轮 `Update` 走一步 →
   `__HAL_TIM_SET_COMPARE(CCR)`。
2. **按键 → 状态机**：PB0/PB1 下降沿 → `EXTI0/1_IRQHandler` → `HAL_GPIO_EXTI_Callback`
   （只调 `DRV_Button_Trigger`：记时间戳 + 置 JUST_PRESS）→ 主循环轮询电平做 30 ms 消抖、
   800 ms 长按判定 → `app_dimmer` 收到 SHORT / LONG 事件。

---

## 三、关键技术决策（可直接搬到后续项目）

| 决策 | 选择 | 理由 |
|---|---|---|
| PWM 频率 | 1 kHz（PSC 71 / ARR 999） | 人眼无闪烁；占空比正好是千分比 |
| 占空比表示 | 0~100 整数（`CCR = Period × pct / 100`） | 与显示、旋钮映射一致，避免浮点 |
| 启动方式 | `HAL_TIM_PWM_Start` 只在进入模式时调一次 | 循环里反复 Start/Stop 会打断输出、多一层状态 |
| 亮度过渡 | `target`/`current` 双值 + `GradualChange` | 切模式、拧旋钮不突跳；`GetPwm()` 返回 `current`，屏上显示真实占空比 |
| 按键消抖 | EXTI 只"撞一下" + 主循环 30 ms 电平确认 | ISR 里不能延时；松手也判得出来 |
| 长按判定 | ≥800 ms，**按住期间到点立即上报一次**，松手时丢弃 | 符合"按住就关灯"的直觉，且不会重复触发 |
| BSP 职责 | **不初始化，只绑定**（`BSP_GpioPin_Init` 3 参） | 初始化的唯一来源是 CubeMX 的 `MX_xxx_Init()` |
| I2C 传输 | **阻塞 + 分页刷新，不用 DMA** | SSD1306 一屏 92 ms，DMA 不省总线时间；F1 的 I2C+DMA 有 STOP 丢失 → `BUSY` 粘死风险 |
| OLED 页号 | **统一 0 起算**（`Printf` 与 `DrawFrameRow` 同义） | 曾经一处减 1 一处不减 → "写第 2 页、刷第 1 页"的隐身 bug |
| 周期任务 | `BSP_Time_PeriodControl()` 非阻塞 | 主循环轮询 tick 差值，不用中断、不用 `HAL_Delay` |
| 自动闭环 | **不做** | 属控制算法，不是外设练习目标；开环已能让"遮光变亮"成立 |

---

## 四、验收结果

| # | 验收项 | 结果 |
|---|---|---|
| 1 | 上电 LED 亮，亮度可调 | ✅ 上电 MANUAL，转旋钮连续变化 |
| 2 | 遮住光敏 LED 自动变亮；照手电变暗 | ✅ 开环映射实测成立 |
| 3 | OLED 显示照度 / 占空比 / 模式 | ✅ 大字轮播，每 200 ms 一行 |
| 4 | 串口每秒一帧，与 OLED 一致 | 🟡 逐行输出（≈600 ms 三行），未做整帧；按"不做"清单降级 |
| 5 | 按键不抖、不连击 | ✅ 30 ms 消抖；长按只触发一次 |
| 6 | 模式切换有蜂鸣器反馈 | ✅ 响 300 ms；PB1 可静音 |
| 7 | 连续 30 分钟不死机、不闪屏 | ✅ 实测 30 min 无异常 |

---

## 五、遗留问题（交接给后续项目判断）

1. **平滑速率靠主循环频率，不靠时间**：`DRV_LedPwm_Update()` 每被调用一次走一步 `dt`，
   结构体里的 `BSP_Time timer`（10 ms）建了但没用在 Update 里。主循环几百 µs 一圈时过渡比设计快。
   要精确：`if (BSP_Time_PeriodControl(&this->timer))` 再动。
2. **小清理**：`GradualChange` 里的 `static uint8_t n` 是常量，`static` 无意义；
   `clamp_int()` 是全局符号，应加 `static`。
3. **开机头 100 ms 是暗的**：`APP_Dimmer_Init` 里 `Start` 时 CCR 还是 0，要等第一次 `ManualMode` 才同步旋钮值。
4. **串口不打整帧**：若以后要上位机画曲线，需要 1 Hz 一次输出三行而不是轮播。
5. **宏名与 include 未清**：保护宏仍叫 `ENVMETER_F103_*`；`drv_led.h` / `drv_button.h` 仍用相对路径 include。
6. **闲置代码**：`app_potentiometer.c` 的 `AdcToDuty/Percent/Millivolt` 无人调用（`app_dimmer` 用 `raw*100/4095`）。

---

## 六、可复用资产（做下一个项目直接拿）

| 文件 | 能力 |
|---|---|
| `BSP/Inc/bsp_board.h` | 全项目唯一引脚表；枚举 + 指定初始化；`Board_Port/PinOf/Name`；改脚只改这一处 |
| `BSP/Src/bsp_gpio.c` | `BSP_GpioPin` 薄封装（只绑定不初始化） |
| `BSP/Src/bsp_usart.c` | DMA + 512 B 环形缓冲 + `BSP_Usart_Printf`（栈上 128 B 缓冲） |
| `BSP/Src/bsp_i2c.c` | 阻塞封装 + `BSP_I2c_Reset()`（DeInit+Init 兜底粘死） |
| `BSP/Src/bsp_adc.c` | 扫描 + 单次 + DMA 双通道 |
| `BSP/Src/timer.c` | `BSP_Time` + `BSP_Time_PeriodControl()` 非阻塞周期任务 |
| `DRV/Src/drv_oled.c` | SSD1306：显存 `arm[8][129]`、按页刷新、5×7 与 12×16 字体、`Printf` / `PrintfBig` |
| `DRV/Src/drv_led.c` | `DRV_LedOnOff` 与 `DRV_LedPwm`（启停幂等 + 平滑过渡） |
| `DRV/Src/drv_button.c` | EXTI 触发 + 主循环消抖 + 短按/长按（即时上报） |
| `DRV/Src/drv_buzzer.c` | 非阻塞 `BeepForMs` + 主循环到期关断 |
| `APP/Src/app_sensor_manager.c` | DMA 采样调度 + 8 点滑动平均 |
| `APP/Src/app_ldr.c` / `app_potentiometer.c` | ADC 码 → 物理量纯换算（表驱动插值，无 libm） |
| `APP/Src/single_instance.c` | 单例获取（初始化失败不置位，可重试） |
| `APP/Src/app_hal_callback.c` | 中断回调集中地（EXTI / UART / DMA 完成） |

---

## 七、工程规范（已固化，后续照做）

- CubeMX **`CoupleFile = true`**：外设初始化在各自 `Core/Src/{gpio,usart,i2c,adc,tim,dma}.c`，`main.c` 只管调用顺序。
- 业务代码一律写进 `USER CODE` 区；重新生成前先提交一次。
- 三层 CMake **OBJECT** 库；头文件 `PUBLIC` 传递 include 目录。
- `bsp_board.h` 是唯一允许出现 `GPIOA/GPIO_PIN_x` 字面量的地方（`bsp_board.c` 里的表除外）。
- 提交前跑 `arm-none-eabi-gcc -fsyntax-only -Wall -Wextra`（沙箱里 cmake 会假死，只能做语法级检查）。
- 提交消息带序号：`1.` `2.` … `7.`，便于回看阶段。

---

## 八、环境与踩坑（血泪，别重复踩）

### 8.1 PWM 点不亮：漏了 `HAL_TIM_PWM_Start`
`MX_TIM2_Init` + `HAL_TIM_PWM_ConfigChannel` 只是**配置**，通道使能位 `CCxE` 要等 `HAL_TIM_PWM_Start` 才置位。
没调 Start 时改 CCR 毫无效果（现象：灯不亮 / 亮度不变）。
另：`while(1)` 里重复写 `__HAL_TIM_SET_COMPARE` 会覆盖前面的值，调参时只留一处。

### 8.2 OLED 点不亮：单例在 `USER CODE 1` 里就初始化了
`DRV_Oled_GetInstance()` 放在 `USER CODE 1`（`MX_xxx_Init()` 之前）→ `hi2c1` 全 0，`HAL_I2C_IsDeviceReady` 直接返错；
即便通过，`DRV_Oled_Init` 里的 `HAL_Delay(100)` 也因 SysTick 未启动而死等。
**取实例必须放 `USER CODE 2`。**

### 8.3 OLED 行刷新差一页 + 越界
`DRV_Oled_DrawFrameRow` 里多了一行 `row--`，而 `DRV_Oled_Printf` 的页号是 0 起算 → 写第 2 页、刷第 1 页；
`if (row > OLED_PAGE_SIZE) row = OLED_PAGE_SIZE;` 传 8 会访问 `arm[8]` 越界。
修法：页号统一 0 起算，`if (row >= OLED_PAGE_SIZE) return HAL_ERROR;`。

### 8.4 调试器里 `HAL_GetTick()` 一直是 42
先分清是**内核 halt**（SysTick 不走，watch 恒为断点值）还是真卡。真卡查：`SysTick->CTRL` bit0/1/2、
`SysTick->LOAD`（71999 才对，7999 说明还在 HSI）、`SysTick->VAL` 是否变化、`__get_IPSR()`、`SCB->ICSR`。

### 8.5 按键长按别等松手
长按事件如果在 `JUST_RELEASED` 分支才上报，按住 5 秒也不会关灯。应在 PRESSED 分支到点立即上报一次，
松手时把 LONG 丢掉。

### 8.6 `log.c` 的 `__io_putchar` 曾用阻塞 `HAL_UART_Transmit`
和 `bsp_usart` 的 DMA 环形缓冲共用 USART1，`printf` 与 `BSP_Usart_Printf` 混用会抢总线。
现统一走 `BSP_Usart_SendData`（非阻塞，缓冲满会静默丢字符）。

### 8.7 蜂鸣器到期判断要用有符号比较
`beep_timer < HAL_GetTick()` 是无符号比较，tick 49 天回绕时蜂鸣器会一直响。
改成 `(int32_t)(tick - beep_timer) > 0`。

### 8.8 `memset` 少乘 `sizeof`
`memset(arr, 0, N)` 用到 `uint16_t` 数组上只清了一半字节，要写 `sizeof(arr)`。

### 8.9 沙箱里 cmake 会假死
进程活着但 CPU 恒 0，原因是沙箱禁止子进程管道输出（EPERM），CMake 探测编译器时死等。
编译一律在 CLion 里做；命令行只做 `-fsyntax-only`。

### 8.10 闭环试过一次，放弃了
按 `误差 = 目标 − 实测` 每周期走固定步长的思路写过一版，实测在 0/100 两端"卡住"（中间量用 `uint8_t`
导致 `0-4` 回绕成 252 又被夹回，是一种典型写法）。**决定不做**：闭环属控制算法，超出本项目范围；
AUTO 保留开环映射，实测遮光变亮、强光变暗，验收项 2 已成立。

---

## 九、实物照片

`docs/` 下 8 张，按文件名排序（微信导出原图，未压缩）：

| # | 文件 |
|---|---|
| 1 | `docs/微信图片_20261202234950_15_96.jpg` |
| 2 | `docs/微信图片_20261202234951_16_96.jpg` |
| 3 | `docs/微信图片_20261202234952_17_96.jpg` |
| 4 | `docs/微信图片_20261202234953_18_96.jpg` |
| 5 | `docs/微信图片_20261202234954_19_96.jpg` |
| 6 | `docs/微信图片_20261202234955_20_96.jpg` |
| 7 | `docs/微信图片_20261202234955_21_96.jpg` |
| 8 | `docs/微信图片_20261202234957_22_96.jpg` |

---

## 十、Git 历史

| commit | 内容 |
|---|---|
| `4b7068a` | init：CubeMX 工程 + `.gitignore` + 项目规划 |
| `9100d16` | 规划：补 ADC 采样时间速查（附录 A） |
| `198ff87` / `47125c3` | BSP 层与 `bsp_board` 引脚表 |
| `53ecf1d` | 搬项目 1 的 BSP/DRV，改造成 LuxLamp 用 |
| `0a24908` | 三层接线：PWM 启停、EXTI 按键、ADC DMA、三模式状态机、显示轮播 |
| `1ddf084` | 修 OLED 行刷新（页号 0 起算）、memset、蜂鸣器回绕、长按即时触发、log 走 DMA |
| `3fffd96` | 亮度平滑过渡、OLED 大字、放弃 AUTO 闭环 → **`v1.0.0`** |
