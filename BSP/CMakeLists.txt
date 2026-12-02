# =========================================================
# BSP —— 板级支持包
#
# 回答"这块板子上哪个脚接什么、怎么读写"：
#   Inc/bsp_board.h   板级引脚表（全项目唯一硬编码引脚处）
#   Src/bsp_board.c
#
# 这一层回答"接在哪"；上层（DRV/APP）回答"怎么用"。
# 只依赖 CubeMX 生成的 HAL，不依赖 DRV/APP。
# =========================================================

# 源文件清单：不用 file(GLOB)，新增 .c 时手动加一行，
# 这样 build 目录里的旧文件不会悄悄混进来。
set(BSP_SOURCES
        Src/bsp_board.c
        Src/bsp_gpio.c
        Src/bsp_usart.c
        Src/bsp_i2c.c
        Src/bsp_adc.c
        Inc/bsp_adc.h
        Src/timer.c
        Inc/timer.h
)

# 头文件目录：其它层写 #include "bsp_board.h" 靠它找到
set(BSP_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

# OBJECT 库：目标文件直接并进最终可执行文件。
# 不要改成 STATIC —— 静态库里"没有被显式引用"的 .o 会被链接器丢弃，
# 而 BSP 里往往有只被中断向量表 / 弱函数回调间接调用的代码。
add_library(bsp OBJECT ${BSP_SOURCES})

# PUBLIC：BSP 自己用这些路径，同时传给链接了 bsp 的目标
target_include_directories(bsp PUBLIC ${BSP_INCLUDES})

# BSP 里 #include "stm32f1xx_hal.h"、用 GPIO_TypeDef 等 HAL 类型，
# 所以要依赖 CubeMX 导出的 INTERFACE 库（它带 HAL 的头文件路径和宏）
target_link_libraries(bsp PUBLIC stm32cubemx)
