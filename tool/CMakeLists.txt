# 源文件清单（不用 file(GLOB)，新增文件时手动加一行）
set(TOOL_SOURCES
        Src/tool_convert.c
)

# 头文件目录：其它层 #include "bsp_led.h" 靠它找到文件
set(TOOL_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

# OBJECT 库：目标文件直接并进可执行文件，
# 避免 STATIC 库"未被引用的 .o 被链接器丢弃"导致的 undefined reference。
add_library(tool OBJECT ${TOOL_SOURCES})

# PUBLIC：BSP 自己用这些路径，同时传给链接了 bsp 的目标
target_include_directories(tool PUBLIC ${TOOL_INCLUDES})

# BSP 里要 #include "main.h"、用 HAL 类型，所以依赖 CubeMX 的 INTERFACE 库
target_link_libraries(tool PUBLIC
        stm32cubemx
        bsp
)

